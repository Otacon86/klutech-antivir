# KLUTECH ANTIVIR

**Autor:** Otacon86

**Version:** KAV 0.2612

KLUTECH ANTIVIR ist ein einfacher On-Demand-Scanner mit Builds fuer MS-DOS
und Windows 95/98. Das Projekt ist ein Prototyp und kein vollstaendiger oder
aktueller Virenschutz. Die mitgelieferte Signatur ist ein harmloser
Beispielwert und erkennt keine Schadsoftware.

<<<<<<< HEAD
## Systemanforderungen
=======
- **MS-DOS 6.00:** eigenständiger 16-Bit-Scanner im Large-Modell. Er durchsucht
  das angegebene Verzeichnis einschließlich Unterverzeichnissen, zeigt
  geprüfte Dateien und Funde an und lässt sich mit **ESC** abbrechen. Wegen
  DOS gelten 8.3-Dateinamen und die Speichergrenzen des Programms.
- **Windows 95/98:** Win32-GUI mit Auswahl eines Laufwerks oder Verzeichnisses,
  Fortschrittsanzeige, Zähler für geprüfte Dateien und Funde sowie
  Abbruchmöglichkeit.
- Beide Varianten laden einfache `.dat`-Signaturen aus `virendb\`. Das
  gemeinsame Format `NAME=HEXBYTES` ist kompakt und auf höchstens 256
  Signaturen begrenzt. Es ist kein allgemeines Virendatenbankformat.
- KAVWIN kann einzelne ClamAV-`.hdb`- und `.ndb`-Dateien oder einen Ordner
  mit solchen Dateien als Programmargument verwenden. Es werden nur
  Teilmengen der ClamAV-Formate unterstützt; Einzelheiten und Einschränkungen
  stehen weiter unten.
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

- **MS-DOS:** MS-DOS 6.00, 16-Bit Large-Modell (`-ml`), mindestens 2 MB RAM.
- **Windows:** Windows 95 oder Windows 98.
- **Build:** Open Watcom V2 in einer passenden Build-Eingabeaufforderung.

<<<<<<< HEAD
## Bauen
=======
Die **Diskettenversion (1,44 MB)** ist als kompakte Laufzeit-Ausgabe für einen
DOS-Rechner gedacht: Sie enthält das DOS-Programm, eine kleine
`VIRENDB`-Datenbank und die knappe `README.TXT`. Sie ist auf das begrenzte
Speichermedium und die 8.3-Namensregeln ausgelegt. Quellcode, Build-Werkzeuge
und große ClamAV-Datenbanken gehören nicht in diese Ausgabe. Für die Floppy
werden nur die kompakten `virendb\*.dat`-Dateien übernommen, nicht ein
eventuell vorhandener, älterer `virendb\HDB\`-Ordner.
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

Im Projektverzeichnis ausfuehren:

```bat
wmake
wmake dos
```

`wmake` erstellt `bin\KAVWIN.exe` fuer Win32. `wmake dos` erstellt
`bin\KAVDOS.EXE` fuer MS-DOS 6.00.

## Signaturdatenbank

Beide Programme laden ohne eigenen Datenbankpfad die `.dat`-Dateien direkt
aus `virendb/` vor dem Scan. Die Beispiel-Datei
[`virendb/example.dat`](virendb/example.dat) zeigt das einfache Format:

```text
NAME=HEXBYTES
```

<<<<<<< HEAD
Jede Signaturzeile enthaelt einen Namen, ein Gleichheitszeichen und eine
gerade Anzahl hexadezimaler Zeichen (Bytes ohne Trennzeichen). Leere Zeilen
und Kommentarzeilen mit `#` werden ignoriert. Optional kann eine Kommentarzeile
das Datenbankdatum enthalten:
=======
Ohne zusätzliches Argument lädt KAVDOS alle `virendb\*.dat`-Dateien relativ
zum aktuellen Arbeitsverzeichnis. Optional kann eine eigene Datenbankdatei
angegeben werden:

```bat
KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT
```

Verwende unter DOS ausschließlich 8.3-Datei- und Verzeichnisnamen. **ESC**
bricht den Scan ab.

### Windows 95/98

Starte `bin\KAVWIN.exe`. Wähle im Fenster ein Laufwerk oder Verzeichnis und
klicke auf **Scan starten**. Der Fortschritt und die Anzahl geprüfter
Dateien und Funde werden angezeigt. Über **Abbrechen** lässt sich der Scan
stoppen.

KAVWIN lädt ohne Datenbankargument die `.dat`-Dateien aus `virendb\`. Eine
alternative Datenbank kann beim Start übergeben werden, zum Beispiel:

```bat
bin\KAVWIN.exe KAVextended\KAVHDB.HDB
```

## KAV-Datenbankformat

Jede Signaturzeile hat das Format `NAME=HEXBYTES`: ein Name, ein Gleichheits-
zeichen und eine gerade Anzahl hexadezimaler Zeichen (Bytes ohne Trennzeichen).
Leere Zeilen und Kommentarzeilen, die mit `#` beginnen, werden ignoriert.
Optional kann das Datenbankdatum in einer Kommentarzeile stehen:
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

```text
# DATE=YYYY-MM-DD
```

Ohne diese Zeile wird das Dateidatum der geladenen `.dat`-Dateien verwendet.
Unter DOS ist die Datenbank auf 256 Signaturen begrenzt. Ein eigener
Datenbankpfad kann als Programmargument uebergeben werden.

## ClamAV-Datenbankunterstuetzung

<<<<<<< HEAD
KAVWIN kann eine ClamAV-`.hdb`- oder `.ndb`-Datei direkt als einzelnes
Programmargument lesen. HDB-Eintraege werden anhand von MD5 und Dateigroesse
geprueft. Bei NDB werden TargetType 0 und 1, feste dezimale Offsets oder `*`
sowie Hex-Bytes und `??` unterstuetzt. Erweiterte ClamAV-Ausdruecke sind nicht
implementiert.
=======
ClamAV-Signaturen sind Drittanbieter-Daten und nicht dasselbe wie die
MIT-lizenzierte KAV-Software. Beziehe sie aus einer offiziellen bzw.
vertrauenswürdigen ClamAV-Quelle und prüfe die jeweils geltenden
Nutzungs- und Weitergabebedingungen. Die MIT-Lizenz dieses Projekts erteilt
keine Rechte an ClamAV-Datenbanken.

KAVWIN kann einzelne ClamAV-`.hdb`- oder `.ndb`-Dateien sowie Ordner mit
solchen Dateien als Programmargument lesen. HDB-Einträge werden anhand von
MD5 und Dateigröße geprüft. Bei NDB werden TargetType 0 und 1, dezimale feste
Offsets oder `*`, Hex-Bytes und `??` unterstützt. Erweiterte ClamAV-Ausdrücke
sind nicht implementiert.
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

`tools/filter_db.py` bereitet entpackte Datenbanken fuer KAVWIN vor: Es
uebernimmt HDB-Dateien unveraendert und filtert NDB-Dateien auf TargetType 0
und 1. Das Skript konvertiert keine Daten. Fuer beide Programme kann eine
einfache NDB-Teilmenge mit `tools/convert_ndb.py` nach `virendb/` konvertiert
werden:

```bat
python tools\convert_ndb.py C:\AV\DB\sample.ndb virendb\sample.dat
```

Der Konverter uebernimmt nur NDB-Zeilen mit TargetType 0, beliebigem Offset
(`*`), einem Namen mit maximal 31 Zeichen und einer exakten Hex-Signatur von
1 bis 64 Bytes. TargetType 1, feste Offsets, `??` und weitere NDB-Syntax
werden uebersprungen; die Zusammenfassung nennt die Anzahl. Das Ergebnis
verwendet `NAME=HEXBYTES`, wird beim naechsten Start aus `virendb/` geladen
und kann die optionale Kommentarzeile `# DATE=YYYY-MM-DD` enthalten.

HDB-Eintraege sind MD5-Dateihashes und lassen sich nicht verlustfrei in
Byte-Muster umwandeln. Sie bleiben daher fuer KAVWIN als HDB nutzbar; KAVDOS
verarbeitet ClamAV-Daten ausschliesslich ueber das einfache `.dat`-Format.

## Automatisches Aktualisieren

<<<<<<< HEAD
Kopiere die lokalen ClamAV-Dateien `main.cvd`, `daily.cvd` oder beliebige
andere `.cvd`-Dateien direkt in den Projektordner `CLAMAV\`. Starte danach
`update_db.bat` per Doppelklick. Die Batch-Datei legt `CLAMAV\` bei Bedarf an
und meldet klar, wenn darin keine `.cvd`-Datei liegt. Es wird nichts aus dem
Internet geladen. Benoetigt werden Python 3.8 oder neuer sowie `sigtool` aus
einer ClamAV-Installation; `sigtool` muss im `PATH` liegen oder dessen
Installationsordner muss in `CLAMAV_HOME` angegeben sein.
=======
Der Updater entpackt die lokalen CVD-Dateien mit `sigtool` und schreibt die
unterstützte NDB-Teilmenge nach `virendb\KAVDB.DAT`. Diese DAT-Datei wird beim
nächsten Start automatisch geladen. HDB-Dateien werden nicht in `virendb\`
abgelegt, damit die Standarddatenbank kompakt bleibt.
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

Der Updater entpackt die lokalen CVD-Dateien mit `sigtool`, uebernimmt
enthaltene HDB-Dateien nach `virendb\HDB\` unter kurzen Namen wie
`KAVH0001.HDB` und konvertiert die kompatible NDB-Teilmenge nach
`virendb\KAVDB.DAT`. Die DAT-Datei enthaelt das aktuelle Datum als
`# DATE=YYYY-MM-DD` und wird beim naechsten Start automatisch von KAVDOS und
KAVWIN geladen. Fuer die zusaetzlichen HDB-Signaturen starte KAVWIN mit dem
gewuenschten HDB-Dateipfad, zum Beispiel:

```bat
bin\KAVWIN.exe virendb\HDB\KAVH0001.HDB
```

Der gemeinsame DOS-/Windows-DAT-Bestand ist bewusst auf 256 Eintraege
begrenzt. Es werden nur NDB-Signaturen mit TargetType 0, Offset `*`, Namen
bis 31 Zeichen und exakten Hex-Mustern bis 64 Bytes uebernommen. Andere
NDB-Zeilen und Eintraege oberhalb des Limits werden gezaehlt und uebersprungen.
HDB-Hashes werden nicht in Byte-Muster umgewandelt und bleiben als HDB fuer
KAVWIN erhalten. Fuer vollstaendige ClamAV-Datenbankabdeckung ist dieses
kompakte KAV-DAT-Format nicht geeignet.

### Erweiterte Datenbank für KAVWIN

`update_db.bat` erzeugt zusätzlich `KAVextended\` mit zusammengeführten,
ungefilterten `.hdb`- und `.ndb`-Dateien unter den 8.3-Namen
`KAVHDB.HDB` und `KAVNDB.NDB`. Die Datensätze werden nicht auf das
256-Signatur-Limit der Disketten-DAT-Datei gekürzt. Starte KAVWIN aus dem
Projektverzeichnis und übergib den Ordner:

```bat
bin\KAVWIN.exe KAVextended
```

KAVWIN liest die HDB-/NDB-Dateien im Ordner zeilenweise, ohne die gesamte
Datenbank in den Arbeitsspeicher zu laden. Die Dateien enthalten die
extrahierten HDB-/NDB-Datensätze unverändert; andere ClamAV-Datenbanktypen
werden nicht unterstützt. Auch NDB-Syntax ist nicht vollständig implementiert:
KAVWIN verarbeitet TargetType 0/1, dezimale Offsets oder `*`, Hex-Bytes und
`??`. Nicht unterstützte oder zu lange NDB-Zeilen werden übersprungen und
mit einer Diagnose über `stderr` gemeldet. Die erweiterte Ausgabe ist daher
ungekürzt, aber kein vollständiger ClamAV-Scanner; große NDB-Bestände können
außerdem langsam zu durchsuchen sein.
`KAVextended\` ist eine generierte lokale Datenbank und wird nicht eingecheckt.

## Lizenz

Dieses Projekt steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
