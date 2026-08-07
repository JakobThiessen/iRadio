#!/usr/bin/env python3
"""iRadio Discovery-Client (Windows/macOS/Linux/Android via Termux).

Sendet einen UDP-Broadcast mit dem Discovery-Magic-String und zeigt alle
antwortenden iRadio-Geraete (IP, Name, Version, MAC) an. Nuetzlich, wenn
http://iradio.local nicht aufgeloest werden kann (z. B. Android-Browser
ohne Bonjour/mDNS) und kein Router-Zugriff besteht.

Nutzung:
    python find_iradio.py

Auf Android ohne Root: Termux (F-Droid/Play Store) installieren, dann
"pkg install python" und dieses Skript ausfuehren - keine weiteren
Abhaengigkeiten noetig (nur Standardbibliothek).
"""
import json
import socket
import sys

PORT = 4210
MAGIC = b"IRADIO_DISCOVER"
TIMEOUT = 3.0


def main() -> int:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.settimeout(TIMEOUT)
    sock.sendto(MAGIC, ("255.255.255.255", PORT))

    print(f"Suche iRadio-Geraete (Broadcast auf Port {PORT}, {TIMEOUT:.0f}s)...\n")
    found = set()
    try:
        while True:
            data, addr = sock.recvfrom(1024)
            if addr[0] in found:
                continue
            found.add(addr[0])
            try:
                info = json.loads(data.decode("utf-8"))
                print(f"  {addr[0]:<15}  {info.get('name', '?')}  "
                      f"v{info.get('version', '?')}  MAC {info.get('mac', '?')}  "
                      f"-> http://{info.get('host', '?')}.local")
            except (ValueError, UnicodeDecodeError):
                print(f"  {addr[0]:<15}  (Antwort nicht lesbar: {data!r})")
    except socket.timeout:
        pass
    finally:
        sock.close()

    if not found:
        print("Kein iRadio gefunden. Pruefe, ob du im selben WLAN/Subnetz bist")
        print("(Broadcast wird von den meisten Routern nicht ueber Subnetz-/")
        print("Guest-WLAN-Grenzen hinweg weitergeleitet).")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
