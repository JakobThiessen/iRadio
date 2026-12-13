"""Run inside FreeCAD to derive manufacturing drawings from the existing enclosure."""

import json
import math
import csv
import textwrap
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

import FreeCAD as App
import Part


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "3d model" / "Fertigungszeichnungen_FRS8_BR"
SOURCE_NAME = "iRadio_MDF12_FRS8_4Ohm_Bassreflex"
SLOPE = 10.0 / 170.0
ANGLE = math.atan(SLOPE)


def panel_specs():
    return [
        ("01", "MDF_Left", "Seitenwand links", (-75, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0)),
        ("02", "MDF_Right", "Seitenwand rechts", (75, 150, 0), (0, -1, 0), (0, 0, 1), (-1, 0, 0)),
        ("03", "MDF_Bottom", "Boden", (-63, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1)),
        ("04", "MDF_Top", "Deckel ohne Tasterbohrungen", (-63, 150, 170), (1, 0, 0), (0, -1, 0), (0, 0, -1)),
        ("05", "MDF_Front", "Front / FRS8 4 Ohm / Bassreflex", (-63, 12 * SLOPE, 12), (1, 0, 0), (0, math.sin(ANGLE), math.cos(ANGLE)), (0, math.cos(ANGLE), -math.sin(ANGLE))),
        ("06", "MDF_Rear", "Rueckwand", (-62.5, 150, 12.5), (1, 0, 0), (0, 0, 1), (0, -1, 0)),
        ("07", "Rear_Stop_Frame", "Rueckwand-Anschlagrahmen", (-63, 136, 12), (1, 0, 0), (0, 0, 1), (0, -1, 0)),
    ]


def local_shape(shape, origin, axis_u, axis_v, axis_w):
    matrix = App.Matrix()
    for row, axis in enumerate((axis_u, axis_v, axis_w), start=1):
        for column, value in enumerate(axis, start=1):
            setattr(matrix, f"A{row}{column}", value)
        setattr(matrix, f"A{row}4", -sum(value * offset for value, offset in zip(axis, origin)))
    transformed = shape.copy()
    transformed.transformShape(matrix, False, True)
    return transformed


def section_edges(shape, depth):
    plane = Part.makePlane(500, 500, App.Vector(-100, -100, depth), App.Vector(0, 0, 1))
    return shape.section(plane).Edges


def inspect_panels():
    document = App.getDocument(SOURCE_NAME)
    if document is None:
        document = App.openDocument(str(ROOT / "3d model" / f"{SOURCE_NAME}.FCStd"))
    panels = []
    for number, name, title, origin, axis_u, axis_v, axis_w in panel_specs():
        original = document.getObject(name).Shape
        shape = local_shape(original, origin, axis_u, axis_v, axis_w)
        bounds = shape.BoundBox
        assert shape.isValid() and len(shape.Solids) == 1, name
        assert abs(bounds.ZMin) < 0.001 and abs(bounds.ZMax - 12) < 0.001, (name, bounds)
        assert abs(original.Volume - shape.Volume) < 0.001, name
        assert section_edges(shape, 0.01) and section_edges(shape, 11.99), name
        panels.append({
            "number": number, "name": name, "title": title,
            "origin_world": origin, "axis_u": axis_u, "axis_v": axis_v,
            "axis_w": axis_w, "shape": shape,
            "width": bounds.XMax, "height": bounds.YMax,
            "bounds": [bounds.XMin, bounds.YMin, bounds.ZMin, bounds.XMax, bounds.YMax, bounds.ZMax],
            "volume_mm3": shape.Volume,
        })
    return panels


def inspect():
    return [{key: value for key, value in panel.items() if key != "shape"} for panel in inspect_panels()]


def number(value):
    return f"{value:.2f}".replace("-0.00", "0.00")


def edge_points(edge):
    if type(edge.Curve).__name__ == "Line":
        return [edge.valueAt(edge.FirstParameter), edge.valueAt(edge.LastParameter)]
    return edge.discretize(Deflection=0.01)


def flat_faces(shape):
    faces = []
    for face in shape.Faces:
        if type(face.Surface).__name__ != "Plane":
            continue
        if abs(face.normalAt(0, 0).z) < 0.999999:
            continue
        faces.append(face)
    return faces


def hole_table(shape):
    holes = {}
    for face in shape.Faces:
        surface = face.Surface
        if type(surface).__name__ != "Cylinder" or abs(surface.Axis.z) < 0.999999:
            continue
        center = (round(surface.Center.x, 5), round(surface.Center.y, 5))
        segment = (round(2 * surface.Radius, 5), round(face.BoundBox.ZMin, 5), round(face.BoundBox.ZMax, 5))
        holes.setdefault(center, set()).add(segment)
    return [(center, sorted(segments)) for center, segments in sorted(holes.items(), key=lambda item: (item[0][1], item[0][0]))]


def plane_vertices(face):
    vertices = []
    for vertex in face.OuterWire.OrderedVertexes:
        point = vertex.Point
        vertices.append((point.x, point.y))
    return vertices


class Drawing:
    def __init__(self, title, subtitle, sheet_id):
        self.root = ET.Element("svg", {
            "xmlns": "http://www.w3.org/2000/svg", "width": "420mm", "height": "297mm",
            "viewBox": "0 0 420 297",
        })
        self.rect(0, 0, 420, 297, fill="white", stroke="none")
        self.rect(8, 8, 404, 281, fill="none", stroke="#263238", **{"stroke-width": "0.25"})
        self.text(14, 19, title, 5.1, maximum=390, weight="600")
        self.text(14, 27, subtitle, 3, maximum=390)
        self.line(8, 32, 412, 32)
        self.line(8, 279, 412, 279)
        self.text(14, 285, "iRadio | MDF nominal 12 mm | mm | A3 | 24.10.2026 | ENTWURF / PRUEFMASSE", 2.6)
        self.text(406, 285, sheet_id, 2.8, anchor="end")
        self.sheet_id = sheet_id

    def text(self, xpos, ypos, value, size=3, maximum=None, anchor="start", weight="400", color="#182327"):
        from PySide import QtGui
        value = str(value)
        font = QtGui.QFont("Segoe UI")
        font.setPixelSize(1000)
        font.setBold(weight == "600")
        unit_width = QtGui.QFontMetricsF(font).horizontalAdvance(value) / 1000
        if maximum and unit_width * size > maximum:
            size = maximum / max(unit_width, 0.001)
        assert size >= 2.1, (self.sheet_id, value, size)
        actual_width = unit_width * size
        left = xpos - (actual_width if anchor == "end" else actual_width / 2 if anchor == "middle" else 0)
        assert left >= 8 and left + actual_width <= 412.1 and 10 <= ypos <= 289, (value, left, actual_width, ypos)
        node = ET.SubElement(self.root, "text", {
            "x": str(xpos), "y": str(ypos), "font-family": "Segoe UI", "font-size": str(size),
            "font-weight": weight, "text-anchor": anchor, "fill": color,
        })
        node.text = value

    def line(self, start_x, start_y, end_x, end_y, color="#263238", width=0.2, dash=None):
        attributes = {"x1": str(start_x), "y1": str(start_y), "x2": str(end_x), "y2": str(end_y), "stroke": color, "stroke-width": str(width)}
        if dash:
            attributes["stroke-dasharray"] = dash
        ET.SubElement(self.root, "line", attributes)

    def rect(self, xpos, ypos, width, height, **attributes):
        ET.SubElement(self.root, "rect", {"x": str(xpos), "y": str(ypos), "width": str(width), "height": str(height), **attributes})

    def polyline(self, points, color="#111111", width=0.25, dash=None):
        if len(points) < 2:
            return
        assert all(8 <= point[0] <= 412 and 33 <= point[1] <= 278 for point in points), self.sheet_id
        attributes = {"points": " ".join(f"{horizontal:.5f},{vertical:.5f}" for horizontal, vertical in points), "fill": "none", "stroke": color, "stroke-width": str(width)}
        if dash:
            attributes["stroke-dasharray"] = dash
        ET.SubElement(self.root, "polyline", attributes)

    def horizontal_dimension(self, left, right, baseline, ypos, label):
        self.line(left, baseline, left, ypos + 2, width=0.13)
        self.line(right, baseline, right, ypos + 2, width=0.13)
        self.line(left, ypos, right, ypos, width=0.13)
        for xpos in [left, right]:
            self.line(xpos - 1, ypos + 1, xpos + 1, ypos - 1)
        self.text((left + right) / 2, ypos - 1.5, label, 2.7, anchor="middle")

    def vertical_dimension(self, xpos, top, bottom, extension_x, label):
        self.line(extension_x, top, xpos - 2, top, width=0.13)
        self.line(extension_x, bottom, xpos - 2, bottom, width=0.13)
        self.line(xpos, top, xpos, bottom, width=0.13)
        for ypos in [top, bottom]:
            self.line(xpos - 1, ypos + 1, xpos + 1, ypos - 1)
        label_x, label_y = xpos - 2, (top + bottom) / 2
        self.text(label_x, label_y, label, 2.7, anchor="middle")
        self.root[-1].set("transform", f"rotate(-90 {label_x} {label_y})")

    def paragraph(self, xpos, ypos, text, characters=100, size=3, spacing=5):
        for sentence in textwrap.wrap(text, width=characters):
            self.text(xpos, ypos, sentence, size)
            ypos += spacing
        return ypos

    def save(self, path):
        ET.ElementTree(self.root).write(str(path), encoding="utf-8", xml_declaration=True)


NOTES = {
    "MDF_Left": ["A = linke Aussenseite; U laeuft von vorne nach hinten, V von unten nach oben.", "B = Innenseite, horizontal gespiegelt. 3 Nuten: Breite 3.20, Tiefe 3.00 ab B.", "Obere/untere Aussenkante R8 erst nach dem Verleimen am Gehaeuse herstellen.", "Vorderkante: 10 mm Ruecksprung auf 170 mm Hoehe; Winkel 3.36646 Grad."],
    "MDF_Right": ["A = rechte Aussenseite; U laeuft von hinten nach vorne, V von unten nach oben.", "B = Innenseite, horizontal gespiegelt. 3 Nuten: Breite 3.20, Tiefe 3.00 ab B.", "Obere/untere Aussenkante R8 erst nach dem Verleimen am Gehaeuse herstellen.", "Vorderkante: 10 mm Ruecksprung auf 170 mm Hoehe; Winkel 3.36646 Grad."],
    "MDF_Bottom": ["A = Unterseite; U links nach rechts (Welt-X), V vorne nach hinten.", "Vorderkante schraeg: V bei A=0.000; bei B=0.70588; Dicke 12.00.", "Seitliche Kantennuten: W=4.40 bis 7.60; 3.00 tief ab U=0 bzw. U=126.", "Seitennuten V=40 bis 120; vordere Flaechennut 3.00 tief ab B."],
    "MDF_Top": ["A = Oberseite; U links nach rechts (Welt-X), V hinten nach vorne.", "Vorderkante schraeg: V bei A=140.000; bei B=140.70588; Dicke 12.00.", "Seitliche Kantennuten: W=4.40 bis 7.60; 3.00 tief ab U=0 bzw. U=126.", "Seitennuten V=30 bis 110. KEINE Tasterbohrungen; Schalter sind noch unbestimmt."],
    "MDF_Front": ["A = sichtbare Front; V entlang der schraegen Platte, NICHT vertikale Gehaeusehoehe.", "SPERRE: Lautsprecherloch CAD D77 / Visaton D73. Echtes Chassis vor Fraesen pruefen!", "Flanschkontur +0.20 seitlich; Tasche 1.50 tief (Blech 1.00 + Dichtung komprimiert 0.50).", "BR-Bohrung D29.20 normal zur Front; Einsatz AD29/ID25/L84; Ringspalt abdichten."],
    "MDF_Rear": ["A = Aussenseite hinten; U entlang Welt-X, V nach oben; B horizontal gespiegelt.", "9 x D3.40 durch; dazu A-seitig Zylindersenkungen D6.00, 3.00 tief.", "D12.50 = Kabeldurchfuehrung; luftdicht verschliessen, KEIN Bassreflexloch.", "Einbaumass 125 x 145 ergibt 0.50 umlaufendes Spiel. Dichtung/Schrauben pruefen."],
    "Rear_Stop_Frame": ["A = Dichtungsauflage zur Rueckwand (Welt-Y=136); B zur Gehaeusemitte.", "Aussen 126 x 146; Ausschnitt 106 x 126; ringsum 10.00 Stegbreite.", "4 x D3.40 durch; A-seitig D5.20 bis Tiefe 8.05 fuer eingeklebte M3-Einsaetze.", "Rahmen vorne/hinten bei Welt-Y=124/136; EPDM eingebaut 2 mm bis Rueckwand Y=138."],
}


def panel_sheet(panel):
    drawing = Drawing(f"{panel['number']} | {panel['title']}", "Ansichten 1:1 | A und B | Konturen aus CAD; grau gestrichelt = Geometrie anderer Tiefen", panel["number"] + "-A")
    width, height = panel["width"], panel["height"]
    baseline = 222
    for xpos, flipped, face_depth, label in [(22, False, 0, "A | Aussen / Bezug"), (222, True, 12, "B | Innen / GESPIEGELT")]:
        drawing.text(xpos, 41, label, 3.4)
        def projected(point):
            return (xpos + (width - point.x if flipped else point.x), baseline - point.y)
        for edge in panel["shape"].Edges:
            drawing.polyline([projected(point) for point in edge_points(edge)], "#9b9b9b", 0.12, "1.2 0.7")
        for face in flat_faces(panel["shape"]):
            if abs(face.CenterOfMass.z - face_depth) < 0.0001:
                for edge in face.Edges:
                    drawing.polyline([projected(point) for point in edge_points(edge)], "#111111", 0.3)
        for (center_u, center_v), segments in hole_table(panel["shape"]):
            center_x = xpos + (width - center_u if flipped else center_u)
            center_y = baseline - center_v
            drawing.line(center_x - 2, center_y, center_x + 2, center_y, "#317483", 0.13)
            drawing.line(center_x, center_y - 2, center_x, center_y + 2, "#317483", 0.13)
        drawing.horizontal_dimension(xpos, xpos + width, baseline, 231, number(width) + " Huellmass")
        drawing.vertical_dimension(xpos - 5, baseline - height, baseline, xpos, number(height))
        drawing.text(xpos, 240, "U=0 links; V=0 unten" if not flipped else "U_B=Breite-U_A; V_B=V_A", 2.8)
    for index, note in enumerate(NOTES[panel["name"]]):
        drawing.text(14, 251 + index * 5.6, note, 3, maximum=392, color="#8f2d18" if "SPERRE" in note else "#182327")
    return drawing


def section_profile(panel, fixed_axis, fixed_value):
    corners = ([App.Vector(fixed_value, -100, -100), App.Vector(fixed_value, 400, -100), App.Vector(fixed_value, 400, 100), App.Vector(fixed_value, -100, 100)] if fixed_axis == "U" else [App.Vector(-100, fixed_value, -100), App.Vector(400, fixed_value, -100), App.Vector(400, fixed_value, 100), App.Vector(-100, fixed_value, 100)])
    wire = Part.makePolygon(corners + [corners[0]])
    return panel["shape"].section(Part.Face(wire)).Edges


def detail_sheet(panel):
    drawing = Drawing(f"{panel['number']} | Bearbeitungsmasse und Schnitte", panel["title"] + " | Alle Tabellen in Bezug A | W=0 an A; W=12 an B", panel["number"] + "-B")
    drawing.text(14, 42, "Bohrungen: U / V / Durchmesser / W-Bereich", 3.5, weight="600")
    ypos = 49
    holes = hole_table(panel["shape"])
    if not holes:
        drawing.text(14, ypos, "Keine Bohrungen normal zur Plattenflaeche.", 3)
        ypos += 6
    for index, ((center_u, center_v), segments) in enumerate(holes, start=1):
        segments_text = "; ".join(f"D{number(diameter)} W{number(start)}..{number(end)}" for diameter, start, end in segments)
        drawing.text(14, ypos, f"H{index:02}: U{number(center_u)}  V{number(center_v)}  {segments_text}", 2.9, maximum=215)
        ypos += 5.7
    ypos += 7
    drawing.text(14, ypos, "Taschen-/Nutboeden: exakte Eckpunkte U,V; Ebene W", 3.3, maximum=215, weight="600")
    ypos += 6
    pocket_count = 0
    for face in flat_faces(panel["shape"]):
        depth = face.CenterOfMass.z
        if not 0.0001 < depth < 11.9999:
            continue
        if any(type(edge.Curve).__name__ == "Circle" for edge in face.Edges):
            continue
        points = plane_vertices(face)
        if len(points) > 8:
            drawing.text(14, ypos, f"W={number(depth)}: freie Kontur aus DXF; keine Rechtecktasche.", 2.8, maximum=215)
            ypos += 5.5
        else:
            label = " / ".join(f"({number(horizontal)},{number(vertical)})" for horizontal, vertical in points)
            drawing.text(14, ypos, f"W={number(depth)}: {label}", 2.8, maximum=215)
            ypos += 5.5
        pocket_count += 1
    if not pocket_count:
        drawing.text(14, ypos, "Keine weiteren ebenen Nutboeden; Bohrstufen siehe oben.", 2.8, maximum=215)
        ypos += 5.5
    ypos += 6
    drawing.paragraph(14, ypos, "Achtung: W ist die Koordinate ab A, nicht automatisch die Zustelltiefe. Ab B gilt Tiefe=12-W. Kantennuten brauchen eine seitliche Aufspannung; Konturen NICHT pauschal von oben ausraeumen.", 104, 2.8, 5)
    section_u = panel["width"] / 2
    section_v = 80 if panel["name"] in ["MDF_Bottom", "MDF_Top"] else panel["height"] / 2
    drawing.text(248, 42, "S1: U=" + number(section_u) + " | W/V | 1:1", 3.2)
    for edge in section_profile(panel, "U", section_u):
        drawing.polyline([(270 + point.z, 222 - point.y) for point in edge_points(edge)])
    drawing.horizontal_dimension(270, 282, 222, 230, "12.00")
    drawing.text(291, 71, "A: W=0", 3)
    drawing.text(291, 77, "B: W=12", 3)
    drawing.text(291, 92, "V nach oben", 3)
    drawing.text(291, 101, "Schraege 3.36646 Grad", 3, maximum=108)
    drawing.text(291, 107, "nur an den Frontanschluessen.", 2.7, maximum=108)
    drawing.text(291, 121, "Front: V_A 0..146.25238", 2.7, maximum=108)
    drawing.text(291, 127, "V_B 0.70588..146.95826", 2.7, maximum=108)
    drawing.text(291, 140, "Schnitte zeigen den CAD-Zustand,", 2.7, maximum=108)
    drawing.text(291, 146, "nicht die Fraeserfahrbahn.", 2.7, maximum=108)
    drawing.text(241, 244, f"S2: V={number(section_v)} | U/W | 1:1", 3)
    for edge in section_profile(panel, "V", section_v):
        drawing.polyline([(242 + point.x, 264 - point.z) for point in edge_points(edge)])
    drawing.text(14, 258, "Masstoleranzen: Vorschlag Kontur +/-0.20; Lage +/-0.10; Tiefe +/-0.10 mm.", 2.8, maximum=215)
    drawing.text(14, 264, "Passungen erst nach MDF-/Werkzeugmessung und Probefraesung freigeben.", 2.8, maximum=215)
    drawing.text(14, 271, "Freiformkonturen: DXF/CSV; bei Polylinien Sehnenabweichung max. 0.01 mm.", 2.8, maximum=215)
    return drawing


def overview_sheet(panels):
    drawing = Drawing("iRadio | Fertigungsunterlagen MDF / FRS8 4 Ohm / BR", "Gehaeuse 150 B x 170 H x 150 T unten / 140 T oben | Platte nominal 12 mm", "00")
    drawing.text(14, 43, "Zuschnitt | je 1 Stueck | Huellmasse vor Profilierung", 4, weight="600")
    ypos = 53
    for panel in panels:
        dimensions = f"{number(panel['width'])} x {number(panel['height'])} x 12.00"
        rough = f"{math.ceil(panel['width']) + 4} x {math.ceil(panel['height']) + 4} x 12"
        drawing.text(14, ypos, panel["number"] + "  " + panel["title"], 3.1, maximum=142)
        drawing.text(163, ypos, dimensions, 3.1)
        drawing.text(268, ypos, "Rohling-Vorschlag: " + rough, 3)
        ypos += 8
    drawing.text(14, 117, "Anschlussgeometrie", 3.8, weight="600")
    drawing.text(14, 125, "Seiten ueber volle Hoehe; Boden/Deckel/Front zwischen den Seiten. Rueckwand abnehmbar.", 3.1)
    drawing.text(14, 133, "Frontneigung: atan(10/170)=3.36646 Grad. Front unten/oben schraeg anschliessen, kein 90-Grad-Stoss.", 3.1)
    drawing.text(14, 141, "Rueckwand-Anschlagrahmen separat verleimen; Dichtung 3 mm roh / ca.2 mm eingebaut.", 3.1)
    drawing.text(14, 154, "Freigabegrenzen vor dem Fraesen", 3.8, weight="600", color="#8f2d18")
    warnings = [
        "Front nicht endgueltig fraesen: CAD-Ausschnitt D77 widerspricht Herstellerangabe D73. Am echten FRS8 pruefen.",
        "Flanschform, Lochbild 60 x 60 und Einfraestiefe ebenfalls am gelieferten Chassis und an der Dichtung kontrollieren.",
        "Taster sind nur ein Layoutvorschlag. Deckel bleibt ungebohrt bis Schalter, Einbauhoehe und Abdichtung feststehen.",
        "Maschine, Werkzeuge und MDF-Istmass unbekannt: keine Werkzeugwege, kein G-Code, keine fertige CAM-Freigabe.",
        "Scharfe Nutenden im CAD: nachstechen oder Federn passend kuerzen/abrunden. Keine automatischen Dogbones.",
        "BR-Einsatz ID25/AD29/L84, Laenge inklusive Front. Abstimmung ca.85 Hz, Prototyp messen; nur FRS8 4 Ohm.",
    ]
    for index, warning in enumerate(warnings):
        drawing.text(14, 164 + index * 8, warning, 3, maximum=390)
    drawing.text(14, 224, "Ausgabe und Massstab", 3.8, weight="600")
    drawing.text(14, 233, "Ansichten/Schnitte 1:1 auf A3. PDF bei 100% / tatsaechlicher Groesse drucken, NICHT an Seite anpassen.", 3)
    drawing.text(14, 241, "DXF: mm, Z=0, je Bauteil A/B; B bereits U-gespiegelt. Layer getrennt in CAM auswerten, nicht gemeinsam fraesen.", 3)
    drawing.text(14, 249, "DXF enthaelt Flaechen-/Taschenkonturen und einen W=6-Konturschnitt, keine Werkzeugradiuskorrektur.", 3)
    drawing.horizontal_dimension(18, 118, 259, 269, "Kontrollstrecke 100.00 mm")
    drawing.text(145, 269, "Masse haben Vorrang vor Abgreifen aus dem Ausdruck.", 3)
    return drawing


def joinery_sheet():
    drawing = Drawing("08 | Verbindung, Bearbeitungsfolge und Datenaustausch", "Zusaetzliche Teile | keine Aenderung am vorhandenen CAD-Modell", "08")
    entries = [
        ("Lose Federn aus Birkensperrholz", [
            "4 x Seiten/Boden/Deckel: CAD ca.79.0 x 5.8 x 2.9 mm; Nuten 80.0 x 3.2, je 3.0 tief.",
            "2 x Front/Seiten: Huellmass 5.80 x 100.34345 x 2.90 (Front-U/V/W); Stirnenden geneigt. Siehe Blatt 10.",
            "2 x Front/Boden/Deckel: Huellmass 80.00 x 5.98061 x 2.90 (Front-U/V/W); Laengskanten geneigt. Siehe Blatt 10.",
            "Federn trocken einpassen, Leimraum lassen; Nutenden bei Rundfraeser nacharbeiten oder Federenden anpassen.",
        ]),
        ("Empfohlene Reihenfolge", [
            "1. MDF-Dicke messen, FRS8/Schalter pruefen; Nut/Feder und Senkungen an Reststuecken testen.",
            "2. Rohlinge mit Zugabe zuschneiden. Bezug A und U/V-Nullpunkt dauerhaft auf jedem Teil markieren.",
            "3. Flaechennuten/Taschen/Bohrungen von A bzw. B bearbeiten. B-DXF ist bereits gespiegelt.",
            "4. Kantennuten seitlich bearbeiten. Schraegkanten mit geeigneter Aufspannung/Saege herstellen.",
            "5. Trocken montieren, Passungen pruefen; Gehaeuse verleimen, danach die vier langen Aussenkanten R8 runden.",
            "6. Anschlagrahmen einkleben; Einsaetze, EPDM, Rohr und Lautsprecherdichtung montieren; alles luftdicht ausfuehren.",
        ]),
        ("DXF-Layer und Koordinaten", [
            "SURFACE: Kontur an A/B. FLOOR_D...: zugaenglicher Taschenboden, Tiefe ab dieser Seite. EDGE_W...: Kantennut.",
            "MID_W6: Konturschnitt durch Plattenmitte; dient besonders zum Erkennen von Kantennuten, nicht als Durchfraesung.",
            "Alle Layer gemeinsam sind KEINE Pocket-Operation. Aussen-/Innenkontur und Zustellung im CAM bewusst waehlen.",
            "A: U,V wie Zeichnung; B: U_B=Bauteilbreite-U_A, V_B=V_A. W zeigt im Material von A nach B.",
            "CSV enthaelt geordnete Konturpunkte je Face/Wire/Edge in mm. Polylinien mit max.0.01 mm Sehnenabweichung.",
        ]),
        ("Grenzen der Unterlagen", [
            "Modellmasse sind Sollwerte, keine Messung der vorhandenen Hardware. Bassreflexabstimmung ist nicht verifiziert.",
            "Original-Platinenmodell mit vorhandenen Geometriefehlern bleibt unveraendert; Holzbauteile wurden separat geprueft.",
            "Zeichnungen werden reproduzierbar mit tools/create_panel_drawings.py in FreeCAD erzeugt, nicht parametrisch nachgefuehrt.",
        ]),
    ]
    ypos = 43
    for heading, sentences in entries:
        drawing.text(14, ypos, heading, 3.8, weight="600")
        ypos += 9
        for sentence in sentences:
            drawing.text(14, ypos, sentence, 3, maximum=390)
            ypos += 7
        ypos += 6
    return drawing


def export_pdf(svg_paths, output_path):
    from PySide import QtCore, QtGui, QtSvg
    writer = QtGui.QPdfWriter(str(output_path))
    writer.setResolution(254)
    writer.setPageSize(QtGui.QPageSize(QtCore.QSizeF(420, 297), QtGui.QPageSize.Unit.Millimeter))
    writer.setPageMargins(QtCore.QMarginsF(0, 0, 0, 0))
    writer.setTitle("iRadio FRS8 4 Ohm Bassreflex - Fertigungszeichnungen")
    painter = QtGui.QPainter(writer)
    assert painter.isActive()
    try:
        for index, svg_path in enumerate(svg_paths):
            renderer = QtSvg.QSvgRenderer(str(svg_path))
            assert renderer.isValid(), svg_path
            if index:
                assert writer.newPage()
            renderer.render(painter, QtCore.QRectF(0, 0, writer.width(), writer.height()))
    finally:
        painter.end()


def export_preview(svg_path, output_path):
    from PySide import QtCore, QtGui, QtSvg
    image = QtGui.QImage(1680, 1188, QtGui.QImage.Format.Format_RGB32)
    image.fill(QtGui.QColor("white"))
    painter = QtGui.QPainter(image)
    painter.setRenderHint(QtGui.QPainter.RenderHint.Antialiasing)
    renderer = QtSvg.QSvgRenderer(str(svg_path))
    assert renderer.isValid()
    renderer.render(painter, QtCore.QRectF(0, 0, 1680, 1188))
    painter.end()
    assert image.save(str(output_path))


def assembly_sheet():
    drawing = Drawing("09 | Montageuebersicht Holzgehaeuse", "Ansichten 1:1 | Front links, Seitenansicht rechts | verdeckte Anschluesse gestrichelt", "09")
    document = App.getDocument(SOURCE_NAME)
    front_x, side_x, baseline = 26, 233, 222
    for name in ["MDF_Left", "MDF_Right", "MDF_Bottom", "MDF_Top", "MDF_Front", "MDF_Rear", "Rear_Stop_Frame"]:
        shape = document.getObject(name).Shape
        for edge in shape.Edges:
            points = edge_points(edge)
            drawing.polyline([(front_x + point.x + 75, baseline - point.z) for point in points], "#777777", 0.16, "1.3 0.5")
            drawing.polyline([(side_x + point.y, baseline - point.z) for point in points], "#777777", 0.16, "1.3 0.5")
    drawing.rect(front_x, baseline - 170, 150, 170, fill="none", stroke="#182327", **{"stroke-width": "0.25"})
    drawing.polyline([(side_x, baseline), (side_x + 150, baseline), (side_x + 150, baseline - 170), (side_x + 10, baseline - 170), (side_x, baseline)], width=0.3)
    drawing.horizontal_dimension(front_x, front_x + 150, baseline, 232, "150.00")
    drawing.vertical_dimension(front_x - 7, baseline - 170, baseline, front_x, "170.00")
    drawing.horizontal_dimension(side_x, side_x + 150, baseline, 232, "150.00 unten")
    drawing.horizontal_dimension(side_x + 10, side_x + 150, baseline - 170, 45, "140.00 oben")
    drawing.text(94, 61, "04", 3.5)
    drawing.text(29, 132, "01", 3.5)
    drawing.text(166, 132, "02", 3.5)
    drawing.text(94, 217, "03", 3.5)
    drawing.text(94, 151, "05", 3.5)
    drawing.text(318, 130, "07 Anschlagrahmen", 3, maximum=80)
    drawing.line(374, 132, side_x + 130, 146)
    drawing.text(328, 154, "06 Rueckwand", 3)
    drawing.line(374, 156, side_x + 144, 169)
    drawing.text(14, 247, "01/02 Seiten; 03 Boden; 04 Deckel; 05 Front; 06 Rueckwand; 07 Anschlagrahmen.", 3.2)
    drawing.text(14, 256, "Frontfuellung zwischen Z=12 und Z=158. MDF-Dicke der Front 12 normal zur Flaeche.", 3.2)
    drawing.text(14, 265, "Rueckwand Y=138..150, Anschlagrahmen Y=124..136, Dichtung Y=136..138. Alle Werte in mm.", 3.2)
    return drawing


def spline_sheet():
    drawing = Drawing("10 | Lose Federn / Birkensperrholz", "Huellmasse und geneigte Profile aus dem vorhandenen CAD | 8 Stueck insgesamt", "10")
    drawing.text(14, 44, "4 x Seiten/Boden/Deckel: 79.00 x 5.80 x 2.90 mm, rechteckig.", 3.6)
    drawing.text(14, 55, "2 x Front/Seiten: 5.80 U x 100.34345 V x 2.90 W. V/W-Profil unten, 3:1.", 3.6)
    doc = App.getDocument(SOURCE_NAME)
    spec = panel_specs()[4]
    shapes = []
    for name, xpos, ypos, scale in [("Spline_Front_Left", 30, 94, 3), ("Spline_Front_Bottom", 40, 182, 10)]:
        shape = local_shape(doc.getObject(name).Shape, *spec[3:])
        bounds = shape.BoundBox
        shapes.append(shape)
        for edge in shape.Edges:
            drawing.polyline([(xpos + scale * (point.y - bounds.YMin), ypos - scale * (point.z - bounds.ZMin)) for point in edge_points(edge)], width=0.3)
        drawing.horizontal_dimension(xpos, xpos + scale * bounds.YLength, ypos, ypos + 10, number(bounds.YLength) + " Huellmass")
    drawing.text(14, 122, "2 x Front/Boden/Deckel: 80.00 U x 5.98061 V x 2.90 W. V/W-Profil unten, 10:1.", 3.6)
    drawing.text(130, 154, "Parallele Schraegkanten: 3.36646 Grad gegen den rechtwinkligen Schnitt.", 3.2, maximum=267)
    drawing.text(130, 164, "Alle Frontfedern: W-Dicke 2.90; Nur die Huellmasse sind rechteckig.", 3.2, maximum=267)
    drawing.text(130, 174, "Profile nicht durch rechteckige Feder mit identischem Huellmass ersetzen.", 3.2, maximum=267)
    drawing.text(14, 216, "Praktisch: Federn geringfuegig kleiner einpassen; Leimraum vorsehen. Nicht mit Gewalt montieren.", 3.3)
    drawing.text(14, 227, "Fraeserradien an Nutenden pruefen: Enden nachstechen ODER Federenden passend abrunden/kuerzen.", 3.3)
    drawing.text(14, 238, "CAD-Nutbreite 3.20 / Federdicke 2.90: nominell 0.30 Gesamtspiel, vor Fertigung an Reststueck testen.", 3.3)
    drawing.text(14, 253, "Konturen der Federn sind im Original-STEP enthalten; Blatt 10 zeigt die zwei schraegen Profiltypen.", 3.1)
    return drawing


def accessible_side(shape, face):
    normal = face.normalAt(0, 0)
    vertices, triangles = face.tessellate(0.1)
    triangle = triangles[0]
    point = (vertices[triangle[0]] + vertices[triangle[1]] + vertices[triangle[2]]) / 3
    start = point + normal * 0.001
    end = App.Vector(point.x, point.y, -1 if normal.z < 0 else 13)
    obstruction = shape.common(Part.makeLine(start, end))
    if obstruction.Length > 0.0001:
        return "EDGE"
    return "A" if normal.z < 0 else "B"


def dxf_contours(panel, side):
    grouped = {}
    records = []
    for face_index, face in enumerate(flat_faces(panel["shape"]), start=1):
        world_depth = face.CenterOfMass.z
        depth = world_depth if side == "A" else 12 - world_depth
        if abs(depth - 12) < 0.0001:
            continue
        if abs(depth) < 0.0001:
            layer = side + "_SURFACE"
        else:
            access = accessible_side(panel["shape"], face)
            if access not in [side, "EDGE"]:
                continue
            layer = side + ("_EDGE_W" + number(world_depth).replace(".", "p") if access == "EDGE" else "_FLOOR_D" + number(depth).replace(".", "p"))
        for wire_index, wire in enumerate(face.Wires, start=1):
            for edge_index, edge in enumerate(wire.OrderedEdges, start=1):
                copied = edge.copy()
                copied.translate(App.Vector(0, 0, -world_depth))
                if side == "B":
                    mirror = App.Matrix()
                    mirror.A11 = -1
                    mirror.A14 = panel["width"]
                    copied.transformShape(mirror, False, True)
                if type(copied.Curve).__name__ in ["Line", "Circle"]:
                    grouped.setdefault(layer, []).append(copied)
                else:
                    grouped.setdefault(layer, []).extend(Part.makePolygon(edge_points(copied)).Edges)
                for point_index, point in enumerate(edge_points(copied)):
                    records.append([panel["number"], side, layer, number(depth), face_index, wire_index, edge_index, point_index, f"{point.x:.6f}", f"{point.y:.6f}"])
    middle = []
    for edge in section_edges(panel["shape"], 6):
        copied = edge.copy()
        copied.translate(App.Vector(0, 0, -6))
        if side == "B":
            mirror = App.Matrix()
            mirror.A11 = -1
            mirror.A14 = panel["width"]
            copied.transformShape(mirror, False, True)
        middle.append(copied)
    grouped[side + "_MID_W6"] = middle
    return grouped, records


def export_dxf_panels(panels):
    import importDXF
    import FreeCADGui as Gui
    OUTPUT.mkdir(exist_ok=True)
    export_folder = OUTPUT / "DXF"
    export_folder.mkdir(exist_ok=True)
    temporary = App.newDocument("iRadio_Drawing_DXF_Export")
    exported = []
    csv_rows = []
    try:
        for panel in panels:
            for side in ["A", "B"]:
                grouped, records = dxf_contours(panel, side)
                csv_rows.extend(records)
                objects = []
                for layer, edges in grouped.items():
                    obj = temporary.addObject("Part::Feature", layer)
                    obj.Label = layer
                    obj.Shape = Part.makeCompound(edges)
                    assert abs(obj.Shape.BoundBox.ZMin) < 0.0001 and abs(obj.Shape.BoundBox.ZMax) < 0.0001
                    objects.append(obj)
                temporary.recompute()
                path = export_folder / f"{panel['number']}_{panel['name']}_{side}.dxf"
                importDXF.export(objects, str(path))
                assert path.exists() and path.stat().st_size > 100, path
                compound = Part.makeCompound([edge for edges in grouped.values() for edge in edges])
                bounds = compound.BoundBox
                circles = sorted({(round(edge.Curve.Center.x, 4), round(edge.Curve.Center.y, 4), round(edge.Curve.Radius, 4)) for edge in compound.Edges if type(edge.Curve).__name__ == "Circle"})
                exported.append({"file": path.name, "side": side, "layers": list(grouped), "entities_before_export": sum(len(edges) for edges in grouped.values()), "bytes": path.stat().st_size, "bounds_mm": [bounds.XMin, bounds.YMin, bounds.XMax, bounds.YMax], "circles_U_V_R_mm": circles})
                for obj in objects:
                    temporary.removeObject(obj.Name)
    finally:
        App.closeDocument(temporary.Name)
        App.setActiveDocument(SOURCE_NAME)
        Gui.activeDocument().activeView().fitAll()
    with (OUTPUT / "Konturpunkte_mm.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream, delimiter=";")
        writer.writerow(["Bauteil", "Seite", "Layer", "Tiefe_ab_Seite_mm", "Face", "Wire", "Edge", "Point", "U_mm", "V_mm"])
        writer.writerows(csv_rows)
    return exported


def validate_dxf_roundtrip(record):
    import importDXF
    parameters = App.ParamGet("User parameter:BaseApp/Preferences/Mod/Draft")
    settings = {"dxfShowDialog": ("Bool", False), "dxfUseLegacyImporter": ("Bool", False), "DxfImportMode": ("Int", 2)}
    existing = {entry[1] for entry in parameters.GetContents()}
    previous = {key: getattr(parameters, "Get" + kind)(key) for key, (kind, value) in settings.items()}
    document = App.newDocument("iRadio_DXF_Roundtrip")
    try:
        for key, (kind, value) in settings.items():
            getattr(parameters, "Set" + kind)(key, value)
        importDXF.insert(str(OUTPUT / "DXF" / record["file"]), document.Name)
        document.recompute()
        shapes = [obj.Shape for obj in document.Objects if hasattr(obj, "Shape") and not obj.Shape.isNull()]
        assert shapes, record["file"]
        combined = Part.makeCompound(shapes)
        bounds = combined.BoundBox
        actual = [bounds.XMin, bounds.YMin, bounds.XMax, bounds.YMax]
        assert all(abs(actual_value - expected) < 0.02 for actual_value, expected in zip(actual, record["bounds_mm"])), (record["file"], actual, record["bounds_mm"])
        assert abs(bounds.ZMin) < 0.001 and abs(bounds.ZMax) < 0.001
        actual_circles = [(edge.Curve.Center.x, edge.Curve.Center.y, edge.Curve.Radius) for edge in combined.Edges if type(edge.Curve).__name__ == "Circle"]
        for expected in record["circles_U_V_R_mm"]:
            assert any(all(abs(value - target) < 0.01 for value, target in zip(circle, expected)) for circle in actual_circles), (record["file"], expected)
        return {"file": record["file"], "roundtrip_bounds_ok": True, "roundtrip_circles_ok": True, "edges": len(combined.Edges)}
    finally:
        for key, (kind, value) in settings.items():
            if key in existing:
                getattr(parameters, "Set" + kind)(key, previous[key])
            else:
                getattr(parameters, "Rem" + kind)(key)
        App.closeDocument(document.Name)
        App.setActiveDocument(SOURCE_NAME)


def build_drawings(preview=False):
    panels = inspect_panels()
    OUTPUT.mkdir(exist_ok=True)
    pages = [("00_Uebersicht", overview_sheet(panels))]
    selected = [panels[4]] if preview else panels
    for panel in selected:
        pages.append((panel["number"] + "_" + panel["name"] + "_Ansichten", panel_sheet(panel)))
        pages.append((panel["number"] + "_" + panel["name"] + "_Details", detail_sheet(panel)))
    pages.append(("08_Verbindungen", joinery_sheet()))
    pages.append(("09_Montageuebersicht", assembly_sheet()))
    pages.append(("10_Lose_Federn", spline_sheet()))
    paths = []
    for name, page in pages:
        path = OUTPUT / (name + ".svg")
        page.save(path)
        paths.append(path)
        export_pdf([path], OUTPUT / (name + ".pdf"))
    combined = OUTPUT / "iRadio_FRS8_BR_Fertigungszeichnungen.pdf"
    export_pdf(paths, combined)
    export_preview(OUTPUT / "05_MDF_Front_Ansichten.svg", OUTPUT / "Vorschau_Front.png")
    export_preview(OUTPUT / "05_MDF_Front_Details.svg", OUTPUT / "Vorschau_Front_Details.png")
    return {"pages": len(paths), "pdf": str(combined), "output": str(OUTPUT)}


def build_package():
    drawings = build_drawings()
    panels = inspect_panels()
    exports = export_dxf_panels(panels)
    checks = [validate_dxf_roundtrip(record) for record in exports]
    report = {"source": SOURCE_NAME + ".FCStd", "units": "mm", "pages": drawings["pages"], "panels": [{key: value for key, value in panel.items() if key != "shape"} for panel in panels], "dxf": exports, "roundtrip": checks, "release_status": "ENTWURF: Chassis D73/D77, Taster, MDF und Werkzeuge vor Fertigung pruefen."}
    (OUTPUT / "Pruefbericht.json").write_text(json.dumps(report, indent=2, ensure_ascii=True), encoding="utf-8")
    (OUTPUT / "LIESMICH.txt").write_text(
        "iRadio MDF12 / FRS8 4 Ohm / Bassreflex - Fertigungsunterlagen\n\n"
        "Hauptdatei: iRadio_FRS8_BR_Fertigungszeichnungen.pdf (A3, 100% drucken).\n"
        "Je Bauteil: Ansichten + Detailblatt, dazu DXF A/B in mm. B ist bereits gespiegelt.\n"
        "Keine Werkzeugwege oder G-Code. Nicht alle DXF-Layer gemeinsam fraesen!\n"
        "SURFACE = Flaechenkontur; FLOOR_D = zugaenglicher Taschenboden, Tiefe ab A/B.\n"
        "EDGE_W = Kantennut, W absolut ab A. MID_W6 = Konturschnitt, keine Durchfraesung.\n"
        "SVG/PDF sind zeichnerische Ableitungen, keine automatisch aktualisierten CAD-Zeichnungsobjekte.\n"
        "CSV: geordnete Flaechen-Konturpunkte; MID_W6 ist nur im DXF enthalten.\n\n"
        "FREIGABESPERREN: Front CAD D77 / Hersteller D73 am echten Chassis klaeren.\n"
        "Flansch, Lochbild, Dichtung pruefen. Deckel ohne Tasterbohrungen.\n"
        "MDF-Dicke, Fraeser, Nutenden, Aufspannung und Passungen an Probestueck pruefen.\n"
        "Originalmodell bleibt unveraendert. BR-Abstimmung ca.85 Hz ist nur ein Rechenentwurf.\n",
        encoding="utf-8",
    )
    archive = OUTPUT.parent / "iRadio_FRS8_BR_Fertigungsunterlagen.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as bundle:
        for path in sorted(OUTPUT.rglob("*")):
            if path.is_file():
                bundle.write(path, arcname=str(path.relative_to(OUTPUT)))
    return {**drawings, "dxf_files": len(exports), "dxf_roundtrips_passed": len(checks), "archive": str(archive)}


if __name__ == "__main__":
    print(json.dumps(build_package(), indent=2))