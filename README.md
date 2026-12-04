<<<<<<< HEAD
# KLUTECH ANTIVIR
Autor: Otacon86  
Version: Pre-Alpha 2026-12

Ein speicherschonender C-Prototyp fuer einen On-Demand-Scanner unter Windows
95/98/ME und i486. Der Prototyp liest entpackte ClamAV-Textdatenbanken
zeilenweise; er laedt keine Datenbank vollstaendig in den Arbeitsspeicher.

> **Prototyp, kein einsatzfaehiger Virenschutz:** Echtzeit-Waechter, Tray-GUI,
> Quarantaene, vollstaendige ClamAV-Signatursyntax und Wirksamkeit gegen
> aktuelle Schadsoftware sind nicht implementiert. Die Testsignaturen sind
> harmlose lokale Testdaten. Ein sauberer Scan ist keine Sicherheitsgarantie.

## Struktur

```text
KLUTECH-ANTIVIR/
|-- Makefile                 Open Watcom V2 / Win32-NT-Target, i486
|-- README.md
|-- include/
|   `-- kav.h                Engine- und Datenbank-Schnittstellen
|-- src/
|   |-- main.c               WinMain-Einstiegspunkt
|   |-- engine.c             DB-Auswahl und speicherschonender Verzeichnisbaum-Scan
|   |-- clamav_db.c          Zeilenweises HDB-/NDB-Lesen und Matching
|   |-- md5.c                Kleiner MD5 fuer HDB-Dateihashes
|   |-- guard/README.md      Erweiterungspunkt fuer spaeteren Win9x-Waechter
|   |-- ui/main_window.c     Kompaktes Win32-ANSI-Fenster und Scansteuerung
|   `-- ui/README.md         Hinweise zur spaeteren Tray-Erweiterung
|-- tests/
|   |-- fixtures/known-good.txt
|   `-- signatures/          harmlose HDB-/NDB-Testsignaturen
`-- tools/
    `-- filter_db.py         Entwicklungs-PC-Filter fuer entpackte DBs
```

## Bauen (Open Watcom V2)

In einer Open Watcom Eingabeaufforderung:

```bat
wmake
```

Das Makefile verwendet `wcl386`, das Win32-NT-Target (`-bt=nt`), GUI-Subsystem
(`-bw`), Flat-Model (`-mf`) und `-4` fuer 486-Codegenerierung. Es linkt
`comctl32.lib` fuer den Fortschrittsbalken sowie `comdlg32.lib` fuer die
Signaturauswahl und `shell32.lib`/`ole32.lib` fuer den Verzeichnispicker. Das
erzeugte Win32-PE-Programm ist kein Nachweis, dass jede
Laufzeitumgebung auf jeder Win9x-Installation funktioniert. Die Oberflaeche
und Dateioperationen verwenden ANSI-APIs, keine Unicode-APIs. Der Compiler
benoetigt seine uebliche C-Laufzeitbibliothek.

## Bedienung

`bin\kavscan.exe` starten, dann ueber **Scan starten** ein Laufwerk oder
Verzeichnis und eine entpackte `.hdb`- oder `.ndb`-Datenbank auswaehlen. Alle
Unterverzeichnisse und Dateien werden durchsucht. Zur Fortschrittsanzeige
werden die Dateien zuerst gezaehlt und danach gescannt; Pfade und
Verzeichnisdaten bleiben in festen `MAX_PATH`-Puffern, eine Dateiliste wird
nicht im RAM aufgebaut. `.`/`..` und Reparse-Point-Eintraege werden
uebersprungen. Die GUI zeigt Bearbeitungsphase, aktuelle Datei, Fortschritt
und Zaehler; **Abbrechen** wird regelmaessig ueber die
Win32-Nachrichtenschleife verarbeitet.

Zugriffssperren, zu lange Pfade oder veraenderte Verzeichnisse werden
uebersprungen, aber als unvollstaendige Pruefung gemeldet. Die GUI zeigt dann
einen Fehlerstatus statt einen vollstaendigen Scan zu behaupten.

## Unterstuetzte Signaturen und Ressourcen

* **HDB:** `MD5:Dateigroesse:MalwareName`, MD5 in 32 Hex-Zeichen, Groesse als
  Dezimalzahl. Der MD5 der zu scannenden Datei wird einmal berechnet; danach
  wird die Datenbank mit einem festen 4-KB-Zeilenpuffer gestreamt.
* **NDB:** `Name:TargetType:Offset:HexSignature`. Target 0 (beliebige Datei)
  und Target 1 (Datei mit MZ-/PE-Kopf) werden geprueft; andere gueltige
  Targettypen werden uebersprungen. Offset ist eine dezimale Dateiposition
  oder `*` (beliebige Position). Hex-Bytes und `??` (beliebiges Byte) werden
  unterstuetzt.
* Andere NDB-Offsetformen und Signaturkonstrukte (z. B. Wildcard-
  Wiederholungen, Alternativen, regulare Ausdruecke und Teilstrings) werden
  als Fehler gemeldet, nicht stillschweigend als Trefferfreiheit behandelt.
* Jede NDB-Signatur wird einzeln aus der DB gelesen und die Datei gestreamt.
  Das haelt den Speicherverbrauch begrenzt, kann bei grossen Datenbanken aber
  sehr langsam sein. Die maximale Datenbankzeile ist 4095 Bytes.

Die Scan-Datei und Datenbankdateien muessen in den 32-Bit-Dateigroessenbereich
passen; feste NDB-Offsets sind auf 0 bis 2 GiB begrenzt. Nicht
unterstuetzte/fehlerhafte DB-Zeilen brechen die Pruefung dieser Datenbank mit
einem Fehlerstatus ab.

## Datenbank-Filter am Entwicklungs-PC

Das Skript kopiert `.hdb`-Dateien unveraendert (HDB ist nicht nach
Plattformtyp klassifiziert) und schreibt aus `.ndb`-Dateien nur TargetType 0
und 1. Unterverzeichnisse bleiben erhalten:

```bat
python tools\filter_db.py PFAD_ZUR_ENTPACKTEN_DB PFAD_ZUR_REDUZIERTEN_DB
```

Das Skript laedt einzelne Textdateien zeilenweise. Es ist ein einfacher
TargetType-Filter, kein vollstaendiger ClamAV-Parser und keine Garantie, dass
jede uebernommene Signatur vom C-Prototyp verarbeitet werden kann. ClamAV-
Datenbanken sind nicht beigefuegt.

## Geplante Module (nicht implementiert)

`src/guard/` ist ein Strukturplatzhalter. Ein spaeterer Win9x-Waechter braucht
gesonderte Tests der Verfuegbarkeit von
`FindFirstChangeNotificationA`, Toolhelp-APIs und Tray-Nachrichten sowie eine
explizite Nutzerentscheidung zu Quarantaene. Dieser Prototyp ueberwacht keine
Ordner/Prozesse und loescht oder verschiebt keine Dateien. `src/ui/` enthaelt
das Hauptfenster; Tray-Icon und Tray-Menue sind noch nicht implementiert.
=======
# KLUTECH ANTIVIR
Autor: Otacon86  
Version: Pre-Alpha 2026-12

Ein speicherschonender C-Prototyp fuer einen On-Demand-Scanner unter Windows
95/98/ME und i486. Der Prototyp liest entpackte ClamAV-Textdatenbanken
zeilenweise; er laedt keine Datenbank vollstaendig in den Arbeitsspeicher.

> **Prototyp, kein einsatzfaehiger Virenschutz:** Echtzeit-Waechter, Tray-GUI,
> Quarantaene, vollstaendige ClamAV-Signatursyntax und Wirksamkeit gegen
> aktuelle Schadsoftware sind nicht implementiert. Die Testsignaturen sind
> harmlose lokale Testdaten. Ein sauberer Scan ist keine Sicherheitsgarantie.

## Struktur

```text
KLUTECH-ANTIVIR/
|-- Makefile                 Open Watcom V2 / Win32-NT-Target, i486
|-- README.md
|-- include/
|   `-- kav.h                Engine- und Datenbank-Schnittstellen
|-- src/
|   |-- main.c               WinMain-Einstiegspunkt
|   |-- engine.c             DB-Auswahl und speicherschonender Verzeichnisbaum-Scan
|   |-- clamav_db.c          Zeilenweises HDB-/NDB-Lesen und Matching
|   |-- md5.c                Kleiner MD5 fuer HDB-Dateihashes
|   |-- guard/README.md      Erweiterungspunkt fuer spaeteren Win9x-Waechter
|   |-- ui/main_window.c     Kompaktes Win32-ANSI-Fenster und Scansteuerung
|   `-- ui/README.md         Hinweise zur spaeteren Tray-Erweiterung
|-- tests/
|   |-- fixtures/known-good.txt
|   `-- signatures/          harmlose HDB-/NDB-Testsignaturen
`-- tools/
    `-- filter_db.py         Entwicklungs-PC-Filter fuer entpackte DBs
```

## Bauen (Open Watcom V2)

In einer Open Watcom Eingabeaufforderung:

```bat
wmake
```

Das Makefile verwendet `wcl386`, das Win32-NT-Target (`-bt=nt`), GUI-Subsystem
(`-bw`), Flat-Model (`-mf`) und `-4` fuer 486-Codegenerierung. Es linkt
`comctl32.lib` fuer den Fortschrittsbalken sowie `comdlg32.lib` fuer die
Signaturauswahl und `shell32.lib`/`ole32.lib` fuer den Verzeichnispicker. Das
erzeugte Win32-PE-Programm ist kein Nachweis, dass jede
Laufzeitumgebung auf jeder Win9x-Installation funktioniert. Die Oberflaeche
und Dateioperationen verwenden ANSI-APIs, keine Unicode-APIs. Der Compiler
benoetigt seine uebliche C-Laufzeitbibliothek.

## Bedienung

`bin\kavscan.exe` starten, dann ueber **Scan starten** ein Laufwerk oder
Verzeichnis und eine entpackte `.hdb`- oder `.ndb`-Datenbank auswaehlen. Alle
Unterverzeichnisse und Dateien werden durchsucht. Zur Fortschrittsanzeige
werden die Dateien zuerst gezaehlt und danach gescannt; Pfade und
Verzeichnisdaten bleiben in festen `MAX_PATH`-Puffern, eine Dateiliste wird
nicht im RAM aufgebaut. `.`/`..` und Reparse-Point-Eintraege werden
uebersprungen. Die GUI zeigt Bearbeitungsphase, aktuelle Datei, Fortschritt
und Zaehler; **Abbrechen** wird regelmaessig ueber die
Win32-Nachrichtenschleife verarbeitet.

Zugriffssperren, zu lange Pfade oder veraenderte Verzeichnisse werden
uebersprungen, aber als unvollstaendige Pruefung gemeldet. Die GUI zeigt dann
einen Fehlerstatus statt einen vollstaendigen Scan zu behaupten.

## Unterstuetzte Signaturen und Ressourcen

* **HDB:** `MD5:Dateigroesse:MalwareName`, MD5 in 32 Hex-Zeichen, Groesse als
  Dezimalzahl. Der MD5 der zu scannenden Datei wird einmal berechnet; danach
  wird die Datenbank mit einem festen 4-KB-Zeilenpuffer gestreamt.
* **NDB:** `Name:TargetType:Offset:HexSignature`. Target 0 (beliebige Datei)
  und Target 1 (Datei mit MZ-/PE-Kopf) werden geprueft; andere gueltige
  Targettypen werden uebersprungen. Offset ist eine dezimale Dateiposition
  oder `*` (beliebige Position). Hex-Bytes und `??` (beliebiges Byte) werden
  unterstuetzt.
* Andere NDB-Offsetformen und Signaturkonstrukte (z. B. Wildcard-
  Wiederholungen, Alternativen, regulare Ausdruecke und Teilstrings) werden
  als Fehler gemeldet, nicht stillschweigend als Trefferfreiheit behandelt.
* Jede NDB-Signatur wird einzeln aus der DB gelesen und die Datei gestreamt.
  Das haelt den Speicherverbrauch begrenzt, kann bei grossen Datenbanken aber
  sehr langsam sein. Die maximale Datenbankzeile ist 4095 Bytes.

Die Scan-Datei und Datenbankdateien muessen in den 32-Bit-Dateigroessenbereich
passen; feste NDB-Offsets sind auf 0 bis 2 GiB begrenzt. Nicht
unterstuetzte/fehlerhafte DB-Zeilen brechen die Pruefung dieser Datenbank mit
einem Fehlerstatus ab.

## Datenbank-Filter am Entwicklungs-PC

Das Skript kopiert `.hdb`-Dateien unveraendert (HDB ist nicht nach
Plattformtyp klassifiziert) und schreibt aus `.ndb`-Dateien nur TargetType 0
und 1. Unterverzeichnisse bleiben erhalten:

```bat
python tools\filter_db.py PFAD_ZUR_ENTPACKTEN_DB PFAD_ZUR_REDUZIERTEN_DB
```

Das Skript laedt einzelne Textdateien zeilenweise. Es ist ein einfacher
TargetType-Filter, kein vollstaendiger ClamAV-Parser und keine Garantie, dass
jede uebernommene Signatur vom C-Prototyp verarbeitet werden kann. ClamAV-
Datenbanken sind nicht beigefuegt.

## Geplante Module (nicht implementiert)

`src/guard/` ist ein Strukturplatzhalter. Ein spaeterer Win9x-Waechter braucht
gesonderte Tests der Verfuegbarkeit von
`FindFirstChangeNotificationA`, Toolhelp-APIs und Tray-Nachrichten sowie eine
explizite Nutzerentscheidung zu Quarantaene. Dieser Prototyp ueberwacht keine
Ordner/Prozesse und loescht oder verschiebt keine Dateien. `src/ui/` enthaelt
das Hauptfenster; Tray-Icon und Tray-Menue sind noch nicht implementiert.
>>>>>>> b4b3f4533b0aec8194db6d59c48f8b94134c7ab6
