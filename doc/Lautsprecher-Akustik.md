# Akustik-Optimierung des Lautsprechergehäuses (2× Visaton FR8)

Dieses Dokument beschreibt, wie das bestehende 3D-gedruckte Gehäuse (12 cm hoch × 25 cm breit × 12 cm tief,
zwei nach vorne abstrahlende Visaton-FR8-Breitbandchassis, je 10 W) akustisch bestmöglich ausgenutzt werden kann,
inklusive der zugrundeliegenden Berechnungen und einer Visualisierung der Schallausbreitung.

> **Material-Alternative:** Die Abschnitte 1–10 gehen von 3D-Druck mit dünnen (4 mm) Wänden aus. Wird das
> Gehäuse stattdessen aus **12 mm MDF** gebaut, ändern sich Wandstärke-abhängige Zahlen (Nettovolumen,
> Fc/Qtc) spürbar – siehe Abschnitt 11 für die neu gerechneten Werte und materialspezifische Bauhinweise.

> **Hinweis zu den Chassis-Daten:** Visaton veröffentlicht für den FR8 vollständige Thiele-Small-Parameter
> (Datenblatt: Fs = 150 Hz, Vas = 0,7 l, Qts = 1,09, Sd = 30 cm², Schallwandöffnung 75 mm). Alle Fc/Qtc-Rechnungen
> unten (Abschnitt 2, 8, 10, 11) sind mit diesen **echten Werten** gerechnet. Wichtigster Befund: Qts = 1,09
> liegt bereits deutlich über dem für eine gut bedämpfte Closed-Box üblichen Zielwert (≈ 0,5–0,7) – ein
> geschlossenes Gehäuse kann Qtc rechnerisch **nur weiter erhöhen, nie senken** (siehe Abschnitt 2.3). Das passt
> zu Visatons eigenen Einsatzempfehlungen (ELA-Zeilen, Deckenlautsprecher, Kontroll-Lautsprecher) – der FR8 ist
> primär kein Hi-Fi-Treiber für kleine geschlossene Boxen. Berechnungen, die nur auf Gehäusegeometrie beruhen
> (Volumen, stehende Wellen, Baffle Step, Bündelung), sind davon unberührt.

## 1. Kurz-Zusammenfassung (Checkliste)

1. **Trennwand zwischen den beiden Kammern** luftdicht ausführen – verhindert akustisches Übersprechen L↔R.
2. **Innenbedämpfung**: jede Kammer zu 50–70 % mit Polyesterwatte/Akustikschaumstoff locker ausstopfen.
3. **Verstrebung**: Frontplatte mit Rückwand über 1–2 Streben pro Kammer verbinden, gegen Plattenresonanzen.
4. **Abdichtung des 3D-Drucks**: Wände mit ≥3 Perimetern/30–40 % Infill drucken, Nähte mit Silikon abdichten,
   Chassis mit Dichtring montieren – FDM-Drucke sind von Haus aus **nicht luftdicht**. *(Bei 12 mm MDF entfällt
   das größtenteils – verleimte Stoßfugen sind bereits luftdicht, siehe Abschnitt 11.)*
5. **Gewindeeinsätze (Messing-Inserts)** für die Chassis-Schrauben statt direkt ins Druckmaterial. *(Bei MDF
   reichen meist Vorbohrung + Holzschrauben, siehe Abschnitt 11.5.)*
6. **EQ-Kompensation** im 15-Band-Hardware-EQ (`/api/eq15`): Bass-Shelf unterhalb ≈ 500 Hz anheben
   (Baffle-Step-Verlust) und ggf. Kerbe bei ≈ 1,4–1,5 kHz (Gehäuseresonanz) leicht absenken.
7. **Aufstellung**: Hörposition mittig vor der Box halten – oberhalb ≈ 1,7 kHz bündelt das 8-cm-Chassis merklich.
8. **Qts des FR8 ist mit 1,09 sehr hoch** (reales Datenblatt, siehe Abschnitt 2.3) – jedes geschlossene
   Gehäuse erhöht Qtc weiter (≈ 1,3–1,5 in allen gerechneten Varianten). Starke Innenbedämpfung ist deshalb
   kein „Nice-to-have“, sondern die wichtigste Gegenmaßnahme gegen eine hörbare Bassüberhöhung um ≈ 180–200 Hz.

Details und Berechnungen dazu in den folgenden Abschnitten.

## 2. Ausgangslage

| Größe | Wert |
|---|---|
| Gehäuse außen (H × B × T) | 12 cm × 25 cm × 12 cm |
| Bruttovolumen außen | 3,6 l |
| Chassis | 2× Visaton FR8, 8 cm Breitband, 10 W, beide frontabstrahlend |
| Material | 3D-Druck (FDM), Wandstärke hier mit 4 mm angenommen – Alternative: 12 mm MDF, siehe Abschnitt 11 |

### 2.1 Netto-Innenvolumen je Kammer

Bei 4 mm Wandstärke und einer mittigen Trennwand (ebenfalls 4 mm) zwischen den beiden Chassis:

```
Innenmaße gesamt (ohne Trennwand):  (12,0 − 0,8) × (25,0 − 0,8) × (12,0 − 0,8) cm
                                   = 11,2 × 24,2 × 11,2 cm ≈ 3,04 l brutto

Je Kammer (Breite geteilt, minus Trennwandstärke):
  Kammerbreite = (24,2 − 0,4) / 2 = 11,9 cm
  Kammervolumen brutto = 11,2 × 11,9 × 11,2 cm ≈ 1,50 l

Abzüglich Chassis-Verdrängung (Korb/Magnet, ~0,10–0,15 l für ein 8-cm-Chassis):
  Netto-Luftvolumen Vb ≈ 1,35–1,40 l pro Kammer
```

**Das ist wenig Luftvolumen** – entsprechend wichtig sind Bedämpfung und eine realistische Erwartungshaltung
an die Bassausdehnung (siehe 2.2). Positiv: Für ein kleines 8-cm-Chassis ist ein geschlossenes Volumen in
dieser Größenordnung tatsächlich plausibel (siehe Beispielrechnung unten) – die Box ist nicht "zu klein",
sie muss nur richtig bedämpft und abgedichtet sein.

### 2.2 Geschlossenes Gehäuse: Abstimmung (mit echten Visaton-TSP)

Für ein geschlossenes Gehäuse gilt:

$$F_c = F_s \cdot \sqrt{1 + \dfrac{V_{as}}{V_b}} \qquad Q_{tc} = Q_{ts} \cdot \sqrt{1 + \dfrac{V_{as}}{V_b}}$$

Mit den realen Visaton-Datenblattwerten $F_s = 150\,\text{Hz}$, $V_{as} = 0{,}7\,\text{l}$, $Q_{ts} = 1{,}09$ und
$V_b = 1{,}4\,\text{l}$:

```
Kompliance-Verhältnis: 1 + Vas/Vb = 1 + 0,7/1,4 = 1,50
√1,50 = 1,225

Fc  = 150 Hz × 1,225 ≈ 184 Hz
Qtc = 1,09 × 1,225   ≈ 1,34     (deutlich unterbedämpft – hörbare Bassüberhöhung/„Eintonbass“ um Fc zu erwarten)
```

→ Anders als mit den ursprünglichen Platzhaltern berechnet, ist hier **kein** sauber bedämpfter Bassabfall zu
erwarten, sondern eine Resonanzüberhöhung um ≈ 180 Hz. Siehe Abschnitt 2.3 für Einordnung und Gegenmaßnahmen.

### 2.3 Qtc > 1: Warum ein geschlossenes Gehäuse dieses Chassis nicht „zähmen“ kann

Mathematisch gilt für jede Closed-Box-Abstimmung $Q_{tc} = Q_{ts} \cdot \sqrt{1 + V_{as}/V_b} \geq Q_{ts}$ –
der Faktor unter der Wurzel ist für jedes endliche $V_b > 0$ größer als 1. Ein geschlossenes Gehäuse kann
Qtc also **nur erhöhen, nie senken**. Mit $Q_{ts} = 1{,}09$ bereits oberhalb des für eine gut bedämpfte
Closed-Box üblichen Zielbereichs (Qtc ≈ 0,5–0,7) landet jede realistische Gehäusegröße zwangsläufig bei
Qtc deutlich über 1 – unabhängig davon, ob das Gehäuse 0,9 l oder 2,0 l Nettovolumen hat (siehe Abschnitt
10/11: Qtc bleibt in allen gerechneten Varianten zwischen ≈ 1,27 und 1,46).

**Praktische Einordnung:**
- Das passt zu Visatons eigenen Anwendungsbeispielen für den FR8 (ELA-Zeilen, Deckenlautsprecher,
  Kontroll-Lautsprecher) – diese Einsatzfälle verwenden typischerweise **kein** kleines geschlossenes
  Luftvolumen, sondern offenen Einbau oder große/unendliche Schallwände.
- In der vorhandenen iRadio-Gehäusegeometrie (fest vorgegeben) ist ein Umstieg auf offenen Einbau nicht
  praktikabel – das Gehäuse bleibt geschlossen, aber die Erwartungshaltung sollte angepasst werden: eine
  hörbare, leicht „bassbetonte“ Überhöhung um ≈ 180–200 Hz ist wahrscheinlicher als ein neutraler Abfall.
- **Gegenmaßnahme:** Starke Innenbedämpfung (Checkliste Punkt 2) wirkt hier doppelt wichtig – Faserdämmstoff
  erhöht die akustischen Verluste in der Kammer über das hinaus, was die reinen Qts/Qes/Qms-Werte erfassen,
  und kann die Resonanzüberhöhung hörbar abmildern, auch wenn das rechnerische Qtc unverändert bleibt.
- Alternativ ließe sich der 15-Band-Hardware-EQ (`/api/eq15`) nutzen, um gezielt eine Kerbe um 180–200 Hz
  einzufügen und die Resonanzüberhöhung elektronisch zu kompensieren, statt sie rein akustisch zu bekämpfen.

## 3. Stehende Wellen im Gehäuse (Kammerresonanzen)

Für eine Innenkammer mit den Maßen $L$ gilt für die erste axiale Raummode:

$$f = \dfrac{c}{2L}, \qquad c \approx 343\,\text{m/s}$$

Mit den oben berechneten Innenmaßen einer Kammer (11,2 cm × 11,9 cm × 11,2 cm):

```
Höhe (11,2 cm):  f = 34300 / (2 × 11,2) ≈ 1531 Hz
Tiefe (11,2 cm): f = 34300 / (2 × 11,2) ≈ 1531 Hz
Breite (11,9 cm):f = 34300 / (2 × 11,9) ≈ 1441 Hz
```

**Wichtiger Befund:** Alle drei Kammermaße liegen sehr nah beieinander (die Kammer ist fast würfelförmig,
11,2 × 11,9 × 11,2 cm). Das ist akustisch ungünstig, weil sich die stehenden Wellen aller drei Achsen bei
**derselben Frequenz (≈ 1,44–1,53 kHz)** überlagern und gegenseitig verstärken, statt sich über den
Frequenzbereich zu verteilen (Faustregel im Lautsprecherbau: Kantenverhältnisse nahe 1:1:1 vermeiden,
besser z. B. 1 : 1,3 : 1,6). Da die Gehäusegeometrie hier baulich vorgegeben ist, lässt sich das nicht durch
andere Proportionen lösen – **Innenbedämpfung ist deshalb kein "nice to have", sondern hier die wichtigste
Einzelmaßnahme**, um diese konzentrierte Kammerresonanz zu bedämpfen (siehe Checkliste, Punkt 2).

## 4. Schallbeugung an der Gehäusekante (Baffle Step)

Ist die Schallwellenlänge größer als die Gehäusebreite, strahlt der Lautsprecher zunehmend in den vollen
Raumwinkel statt nur nach vorne ab – das kostet bis zu 6 dB Pegel im Bass gegenüber den Mitten. Näherungsformel:

$$f_{\text{Baffle}} \approx \dfrac{115}{W_{[m]}}$$

Mit der Gehäusebreite $W = 0{,}25\,\text{m}$:

```
f_Baffle ≈ 115 / 0,25 = 460 Hz
```

Unterhalb von ca. 460 Hz ist also mit einem sanften, breitbandigen Pegelverlust im Bass zu rechnen – **das ist
kein Fehler des Gehäuses, sondern reine Physik kleiner Boxen.** Da die iRadio-Platine ohnehin einen 15-Band-
Hardware-EQ (TAS5805M) besitzt, lässt sich das gezielt mit einem sanften Bass-Shelf (+3…+6 dB unterhalb
≈ 500 Hz, abfallend) über `/api/eq15` kompensieren.

## 5. Bündelung bei hohen Frequenzen (Beaming)

Ein Chassis strahlt näherungsweise dann noch in alle Richtungen ab, wenn die Wellenlänge deutlich größer ist
als der Membrandurchmesser. Oberhalb dieser Grenze bündelt sich der Schall zunehmend nach vorne:

$$f_{\text{Beaming}} \approx \dfrac{c}{\pi \cdot d}$$

Mit einem für ein "8-cm"-Chassis typischen effektiven Membrandurchmesser $d \approx 6{,}5\,\text{cm}$:

```
f_Beaming ≈ 343 / (π × 0,065) ≈ 1680 Hz
```

Oberhalb von ca. 1,7 kHz wird die Abstrahlung zunehmend enger (siehe Diagramm in Abschnitt 7) – das bedeutet
in der Praxis: **Der Klang oberhalb ca. 2 kHz ist deutlich seitenabhängig.** Die Hörposition sollte möglichst
mittig vor dem Gehäuse liegen, nicht stark seitlich versetzt, sonst wirkt der Klang schnell dumpf/höhenarm.

## 6. Übersprechen zwischen den Kammern & Trennwand

Ist zwischen den beiden Chassis keine (oder keine luftdichte) Trennwand vorhanden, koppeln sich die
Luftvolumina beider Kanäle akustisch: Der linke Kanal regt über die gemeinsame Luftmasse auch die rechte
Membran (und umgekehrt) mechanisch an. Das verschlechtert die Kanaltrennung (Stereo-Übersprechen) besonders
im Bass- und Grundtonbereich, wo die Kammer als Ganzes "mitschwingt". **Eine luftdicht verklebte/versiegelte
Mittelwand ist deshalb Pflicht**, nicht optional – siehe Checkliste Punkt 1 und die rote gestrichelte Linie
im Diagramm unten.

## 7. Schallausbreitung – Visualisierung

![Schallausbreitung der iRadio-Box: Draufsicht mit Abstrahlkeulen bei 200 Hz, 1 kHz und 4 kHz, Kammertrennwand und stehender Welle](lautsprecher-schallausbreitung.svg)

Das Diagramm zeigt die Draufsicht des Gehäuses mit beiden Chassis (L/R). Die drei überlagerten "Keulen"
stellen die Öffnungswinkel der Abstrahlung bei 200 Hz (nahezu Kugelstrahler, ± 80°), 1 kHz (± 45°) und
4 kHz (deutliche Bündelung, ± 18°) dar – berechnet nach Abschnitt 5. Die rote gestrichelte Linie markiert die
notwendige Trennwand zwischen den Kammern (Abschnitt 6), der Doppelpfeil die stehende Welle aus Abschnitt 3.

## 8. Optionale Abstimmung: Bassreflex/aperiodisch statt geschlossen

Mit den echten Visaton-Werten ($Q_{ts} = 1{,}09$) ist eine klassische Bassreflex-Abstimmung (Zielbereich
üblicherweise $Q_{ts} ≈ 0{,}35$–$0{,}5$) ebenfalls **nicht ideal** – ein so hoher Qts passt eher zu offenem
Einbau als zu einem abgestimmten Resonanzrohr; am kleinen Port drohen zudem Chuffing-Geräusche bei den
ohnehin geringen 10 W. Falls du dennoch experimentieren möchtest, gilt für die Helmholtz-Resonanz eines
Bassreflex-Rohrs:

$$f_b = \dfrac{c}{2\pi} \sqrt{\dfrac{S_p}{V_b \cdot L_{eff}}}$$

mit $S_p$ = Querschnittsfläche des Rohrs, $L_{eff}$ = wirksame Rohrlänge (physische Länge + Mündungskorrektur,
näherungsweise $L_{eff} \approx L_{Rohr} + 1{,}5 \cdot r_{Rohr}$ pro offenem Ende).

Beispiel für ein 2-cm-Rohr ($r$ = 1 cm, $S_p ≈ 3{,}14\,\text{cm}^2$), Ziel $f_b = 110\,\text{Hz}$, $V_b = 1{,}4\,\text{l}$:

```
Leff = Sp / (Vb × (2π·fb/c)²) ≈ 5,5 cm
Physische Rohrlänge ≈ Leff − Mündungskorrektur ≈ 3,8 cm  → passt ins 12 cm tiefe Gehäuse
```

**Empfehlung:** Statt eines exakt getunten Rohrs eher eine **aperiodische Öffnung** (eine Bohrung von
1,5–2 cm Ø, locker mit Dämmwolle verstopft) verwenden – das gibt etwas mehr Tiefbass-Anteil als geschlossen,
ohne die Risiken einer falsch abgestimmten Resonanz. Das ist die robustere Wahl für ein DIY-3D-Druck-Gehäuse
ohne exakte Chassis-Datenblattwerte.

## 9. Eigene Messung von Fs und Vas (optional, für genauere Berechnung)

Die Berechnungen in Abschnitt 2.2/8 sind bereits mit den Visaton-Datenblattwerten gerechnet. Eine eigene
Messung lohnt sich trotzdem, falls dein konkretes Exemplar fertigungsbedingt abweicht (typische
Serienstreuung ±10–20 % bei Fs/Qts):

1. **Fs (Freiluft-Resonanz) messen**: Chassis frei (nicht eingebaut) an einen bekannten Vorwiderstand
   (z. B. 100 Ω) in Reihe mit einem Sinus-Sweep-Generator (z. B. REW, kostenlos) anschließen und die
   Spannung über dem Chassis messen. Der Frequenzgang zeigt ein Impedanzmaximum – dessen Frequenz ist $F_s$.
2. **Vas ableiten (Zusatzmassen- oder Zusatzvolumen-Methode)**: Chassis in eine bekannte, kleine Testbox
   (z. B. 1 l) einbauen, erneut die Resonanzspitze messen ($F_c$), und mit der Formel aus Abschnitt 2.2 nach
   $V_{as}$ auflösen: $V_{as} = V_b \cdot \left(\left(\dfrac{F_c}{F_s}\right)^2 - 1\right)$.
3. **Qts** ergibt sich aus der Impedanzkurve (Halbwertsbreite der Resonanzspitze) – REW berechnet das direkt.

Mit einer eigenen Messung lassen sich die Formeln in Abschnitt 2.2 und 8 für dein konkretes Chassis-Exemplar
noch genauer nachrechnen, statt dich auf die (meist etwas gerundeten) Datenblattwerte zu verlassen.

## 10. Gehäuse-Optimierung – wenn die Geometrie leicht angepasst werden darf

Die bisherigen Abschnitte behandeln das Gehäuse als fest vorgegeben. Wenn die Außenform **etwas** verändert
werden darf (kein komplettes Neudesign, aber Tiefe/Breite und Detailgeometrie sind verhandelbar), lässt sich
die Akustik mit wenigen, gezielten Anpassungen spürbar verbessern – ohne die Front (Display, Bedienung) neu
gestalten zu müssen. Alle Maßnahmen aus Abschnitt 1–9 (Trennwand, Bedämpfung, Abdichtung, Inserts, EQ) bleiben
zusätzlich gültig; das Folgende sind **weitere** Maßnahmen, die die Geometrie selbst betreffen.

### 10.1 Übersicht der Änderungen

| Parameter | Bisher | Optimiert | Effekt |
|---|---|---|---|
| Tiefe (außen) | 12 cm | **16 cm** (+4 cm) | größter Hebel: mehr Volumen + entkoppelt Kammer-Raummoden |
| Breite (außen) | 25 cm | **26 cm** (+1 cm) | Kammerverhältnis weiter von 1:1:1 wegbewegt |
| Chassis-Einbau | starr, 0° | **≈ 8° Toe-in** je Chassis (angewinkelter Einbau-Cup) | zielt Hochton-Bündelung auf Hörposition |
| Chassis-Position | mittig in Kammerhälfte | **leicht außermittig** | bricht symmetrische Diffraktions-/Reflexionsmuster |
| Frontkanten | scharfkantig | **R ≈ 8 mm gerundet** | reduziert Kantendiffraktion (Frequenzgang-Welligkeit) |
| Trennwand | exakt parallel | **leicht angewinkelt** (wenige Grad) | zusätzliche Glättung stehender Wellen |
| Frontplatte | 4 mm (wie Seiten) | **≈ 6 mm, dickwandiger** | weniger Plattenresonanz direkt am Treiber |

Höhe bleibt bei 12 cm, da sie meist durch Display/Bedienelemente vorgegeben ist.

### 10.2 Tiefe vergrößern (12 → 16 cm) – größter Einzeleffekt

Die Tiefe ist von außen kaum sichtbar (im Gegensatz zu Breite/Höhe der Frontfläche) und daher der
unkritischste Freiheitsgrad. Mit 4 mm Wandstärke, 4 mm Trennwand und neuer Außenbreite 26 cm ergibt sich pro
Kammer:

```
Innenmaße je Kammer:  H = 11,2 cm   B = 12,4 cm   T = 15,2 cm
  (vorher:            H = 11,2 cm   B = 11,9 cm   T = 11,2 cm)

Verhältnis vorher:  1 : 1,06 : 1,00   → fast würfelförmig (siehe Abschnitt 3)
Verhältnis neu:     1 : 1,11 : 1,36   → deutlich auseinandergezogen
```

**Stehende Wellen (siehe Formel Abschnitt 3), vorher/neu im Vergleich:**

```
Achse       vorher     neu
Höhe        1531 Hz    1531 Hz   (unverändert, da Höhe gleich bleibt)
Breite      1441 Hz    1383 Hz
Tiefe       1531 Hz    1128 Hz   ← deutliche Verschiebung nach unten

Spreizung der drei Moden:  vorher ≈ 90 Hz   →   neu ≈ 400 Hz
```

Die drei Resonanzen liegen jetzt deutlich auseinander statt sich bei ≈ 1,44–1,53 kHz zu bündeln – die
verbleibende Bedämpfung (Abschnitt 3/Checkliste) muss dadurch weniger Arbeit leisten und wirkt gleichmäßiger.

**Netto-Luftvolumen und Abstimmung (mit den echten Visaton-TSP aus Abschnitt 2.2):**

```
Vb neu ≈ 11,2 × 12,4 × 15,2 cm − 0,12 l Verdrängung ≈ 1,99 l   (vorher: 1,4 l, +42 %)

Fc  = 150 Hz × √(1 + 0,7/1,99) ≈ 174 Hz     (vorher ≈ 184 Hz)
Qtc = 1,09 × √(1 + 0,7/1,99)   ≈ 1,27       (vorher ≈ 1,34, weiterhin deutlich > 0,7, siehe Abschnitt 2.3)
```

→ Das größere Volumen senkt Fc/Qtc leicht, ändert aber nichts an der grundsätzlichen Qtc-Problematik aus
Abschnitt 2.3 – die Innenbedämpfung bleibt die wichtigste Gegenmaßnahme.

Nebeneffekt: Die größere Breite senkt den Baffle-Step-Punkt aus Abschnitt 4 minimal (115/0,26 m ≈ 442 Hz statt
460 Hz) – akustisch kaum relevant, aber ebenfalls in die richtige Richtung.

### 10.3 Chassis leicht anwinkeln (Toe-in über angewinkelten Einbau-Cup)

Statt die komplette Frontfläche zu verformen, genügt es, jedes Chassis in einem **eigenen, leicht
angewinkelten Einbau-Cup** (≈ 8°, siehe Diagramm) zu montieren – die äußere Gehäusekontur bleibt dabei
rechteckig und unverändert. Die Wirkung: Die in Abschnitt 5 berechnete Hochton-Bündelung (± 18° bei 4 kHz)
wird damit direkt auf die Hörposition ausgerichtet, statt strikt parallel nach vorne zu zeigen. Das verbessert
Stereo-Abbildung und Höhenwiedergabe an der vorgesehenen Hörposition, kostet aber etwas Energie außerhalb
dieses Winkels – ein für ein Tischradio mit fester, bekannter Hörposition sinnvoller Kompromiss.

### 10.4 Frontkanten abrunden

Scharfe Gehäusekanten nahe der Membran erzeugen Sekundärschallquellen (Kantendiffraktion), die sich mit dem
Direktschall überlagern und eine Welligkeit im Frequenzgang erzeugen (typischerweise im Bereich weniger
100 Hz bis einige kHz, abhängig vom Abstand Kante–Chassis). Eine Rundung von **ca. 8 mm Radius** an den
vorderen Gehäusekanten reduziert diesen Effekt spürbar und ist im 3D-Druck ohne Mehraufwand umsetzbar (Fillet
im CAD-Modell).

### 10.5 Chassis leicht außermittig platzieren

Eine Chassis-Position exakt in der Mitte der Baffle-Hälfte erzeugt symmetrische Reflexions-/Diffraktionswege,
die sich bei bestimmten Frequenzen konstruktiv addieren. Ein Versatz von einigen Millimetern aus der Mitte
(vertikal und/oder horizontal) verteilt diese Überlagerungen breitbandiger – eine einfache, kostenlose
Maßnahme.

### 10.6 Trennwand leicht anwinkeln (optional, weitere Feinabstimmung)

Parallele Innenwände erzeugen scharfe, hochgütige stehende Wellen (siehe Abschnitt 3). Wird die Trennwand
zwischen den Kammern (und optional die Rückwand) um wenige Grad angewinkelt statt exakt parallel zur
Frontplatte zu verlaufen, verteilt sich die Resonanzenergie über einen etwas breiteren Frequenzbereich
(niedrigere effektive Güte der Mode) statt sich in einer scharfen Spitze zu konzentrieren. Da dies rein die
Innenkontur betrifft, bleibt die Außenform komplett unverändert – geeignet, falls nur die inneren
Druckteile, nicht aber die äußere Optik angepasst werden soll.

### 10.7 Aufbau-Bild

![Optimierte Gehäusekonstruktion: vergrößerte Tiefe, angewinkelte Chassis-Cups, abgerundete Frontkanten, leicht angewinkelte Trennwand und zusätzliche Verstrebungen im Vergleich zum bisherigen Gehäuse](lautsprecher-gehaeuse-optimierung.svg)

Das Diagramm überlagert das bisherige Gehäuse (gestrichelt) mit der optimierten Konstruktion (durchgezogen)
in der Draufsicht und zeigt alle Änderungen aus 10.1–10.6 an ihrer jeweiligen Position: vergrößerte Tiefe,
abgerundete Frontkanten, die ≈ 8°-Einwinkelung beider Chassis-Cups mit Konvergenzpunkt an der Hörposition,
den leichten Versatz der Chassis aus der Kammermitte, die angewinkelte Trennwand sowie die zusätzlichen
Verstrebungen und die bedämpfte untere Kammerhälfte.

## 11. Material-Alternative: 12 mm MDF statt 3D-Druck

**Kurzantwort: Ja, 12 mm MDF ist für dieses Gehäuse gut geeignet – akustisch sogar im Vorteil gegenüber
3D-Druck.** Die Berechnungen aus Abschnitt 2 und 10 gingen von 4 mm Wandstärke aus; mit 12 mm musst du das
Nettovolumen neu rechnen, da die dickere Wand bei diesem kleinen Gehäuse spürbar mehr Innenraum kostet.

### 11.1 MDF vs. 3D-Druck (FDM) – akustisch

| Eigenschaft | 3D-Druck (FDM, 4 mm) | MDF (12 mm) |
|---|---|---|
| Biegesteifigkeit (∝ Wandstärke³) | Referenz | ≈ 27× steifer bei 3-facher Wandstärke |
| Innere Materialdämpfung | gering (Kunststoff "klingelt") | hoch – Standardmaterial im Lautsprecherbau |
| Luftdichtigkeit der Wand selbst | nicht gegeben (Layer-Lines/Poren) | von Haus aus praktisch luftdicht |
| Nahtabdichtung nötig | ja, zusätzlich (Silikon) | nein, verleimte Stoßfugen reichen |
| Schraubenhalt für Chassis | schwach, Inserts empfohlen | gut, Vorbohrung + Holzschraube meist ausreichend |
| Zusatzmasse | gering | höher (dämpft zusätzlich Gehäusevibration) |

Die Checklisten-Punkte 3–5 aus Abschnitt 1 (Verstrebung, Abdichtung, Gewindeeinsätze) sind bei MDF also
deutlich unkritischer als beim dünnwandigen 3D-Druck – Details dazu in 11.5.

### 11.2 Netto-Volumen neu berechnen (12 mm Wand- und Trennwandstärke)

**a) Ursprüngliches Gehäuse (12 × 25 × 12 cm):**

```
Innenmaße gesamt: (12,0 − 2,4) × (25,0 − 2,4) × (12,0 − 2,4) cm = 9,6 × 22,6 × 9,6 cm ≈ 2,08 l brutto
Kammerbreite:     (22,6 − 1,2) / 2 = 10,7 cm
Kammervolumen brutto = 9,6 × 10,7 × 9,6 ≈ 0,99 l
Netto (− 0,12 l Chassis-Verdrängung) ≈ 0,87 l pro Kammer      (zum Vergleich, 3D-Druck 4 mm: 1,40 l)
```

**b) Optimiertes Gehäuse aus Abschnitt 10 (12 × 26 × 16 cm):**

```
Innenmaße gesamt: (12,0 − 2,4) × (26,0 − 2,4) × (16,0 − 2,4) cm = 9,6 × 23,6 × 13,6 cm ≈ 3,08 l brutto
Kammerbreite:     (23,6 − 1,2) / 2 = 11,2 cm
Kammervolumen brutto = 9,6 × 11,2 × 13,6 ≈ 1,46 l
Netto (− 0,12 l Chassis-Verdrängung) ≈ 1,34 l pro Kammer      (zum Vergleich, 3D-Druck 4 mm: 1,99 l)
```

Mit 12 mm MDF ist das Nettovolumen in beiden Fällen ca. 30–38 % kleiner als mit den dünnen 4-mm-Wänden aus
Abschnitt 2/10 – die Wandstärke "kostet" bei einem so kompakten Gehäuse relativ viel Raum.

### 11.3 Auswirkung auf Abstimmung und stehende Wellen (optimiertes Gehäuse, 12 mm MDF)

```
Fc  = 150 Hz × √(1 + 0,7/1,34) ≈ 185 Hz     (3D-Druck 4 mm: ≈ 174 Hz)
Qtc = 1,09 × √(1 + 0,7/1,34)   ≈ 1,35       (3D-Druck 4 mm: ≈ 1,27 – in beiden Fällen deutlich > 0,7, siehe 2.3)

Innenmaße Kammer: 9,6 × 11,2 × 13,6 cm  → Verhältnis 1 : 1,17 : 1,42  (weiterhin gut gespreizt)
Stehende Wellen:  Höhe 1786 Hz · Breite 1531 Hz · Tiefe 1261 Hz       (Spreizung ≈ 525 Hz)
```

Fc verschiebt sich durch das etwas geringere Nettovolumen leicht nach oben (≈ 185 statt ≈ 174 Hz) – im
Bassbereich eine gehörmäßig kleine Verschiebung (≈ 11 Hz). Die Kammerproportionen aus Abschnitt 10 bleiben
auch mit 12 mm MDF gut über ~500 Hz gespreizt statt gebündelt (vgl. Abschnitt 3). Am grundsätzlichen
Qtc-Befund aus Abschnitt 2.3 ändert die Materialwahl nichts – das ist eine reine Luftfedereigenschaft, keine
Material-/Steifigkeitsfrage. In Summe überwiegt der Steifigkeits-/Dämpfungsvorteil von MDF trotzdem den
kleinen Volumenverlust gegenüber dünnem 3D-Druck.

### 11.4 Volumen zurückgewinnen (falls gewünscht)

Um mit 12 mm MDF exakt auf das 3D-Druck-Volumen von ≈ 2,0 l zu kommen, müsste die Tiefe bei gleicher
Höhe/Breite auf ≈ 22 cm steigen – für ein Tischradio meist unpraktisch tief. Empfehlung: bei 16 cm Tiefe
bleiben und die ca. 11 Hz höhere Fc akzeptieren, statt das Gehäuse unnötig zu vertiefen.

### 11.5 Praktische Bauhinweise für MDF

- **Verleimung**: Stoßfugen (Front/Seiten/Trennwand) mit PVA-Holzleim verleimen und verspannen – ausgehärteter
  Holzleim ist von sich aus luftdicht; Silikon nur dort, wo keine vollflächige Verleimung möglich ist (z. B.
  eine demontierbare Rückwand).
- **Trennwand** idealerweise in eine gefräste Nut (Dado) der Seitenwände einleimen statt nur stumpf zu stoßen
  – stabiler und luftdichter als ein reiner Stoßstoß.
- **Chassis-Montage**: Dichtring (Moosgummi) zwischen Chassis-Flansch und Front, vorbohren und mit
  Holzschrauben befestigen; bei häufigem Ein-/Ausbau Gewindeeinsätze (Rampa-Muffen, M4) verwenden.
- **Frontkanten abrunden** (Abschnitt 10.4, R ≈ 8 mm) mit Oberfräse + Abrundfräser.
- **Toe-in** (Abschnitt 10.3): in MDF einfacher als zwei im Gehrungswinkel (≈ 8°) verleimte
  Frontplatten-Segmente statt eines gedruckten Einbau-Cups umzusetzen – die Klebefuge der beiden Segmente
  kann zugleich als Ansatzpunkt für die Trennwand dienen.
- **Verstrebung**: bei den hier vorliegenden kleinen Feldern (≤ 16 cm) mit 12 mm MDF optional, aber bei der
  größeren, durch die Chassis-Ausschnitte geschwächten Frontplatte (26 cm Breite) weiterhin empfehlenswert.
