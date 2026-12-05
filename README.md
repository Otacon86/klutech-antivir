# KLUTECH ANTIVIR

**Autor:** Otacon86

**Version:** KAV 0.2612

KLUTECH ANTIVIR ist ein einfacher On-Demand-Scanner mit Builds fuer MS-DOS
und Windows 95/98. Das Projekt ist ein Prototyp und kein vollstaendiger oder
aktueller Virenschutz. Die mitgelieferte Signatur ist ein harmloser
Beispielwert und erkennt keine Schadsoftware.

## Systemanforderungen

- **MS-DOS:** MS-DOS 6.00, 16-Bit Large-Modell (`-ml`), mindestens 2 MB RAM.
- **Windows:** Windows 95 oder Windows 98.
- **Build:** Open Watcom V2 in einer passenden Build-Eingabeaufforderung.

## Bauen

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

Jede Signaturzeile enthaelt einen Namen, ein Gleichheitszeichen und eine
gerade Anzahl hexadezimaler Zeichen (Bytes ohne Trennzeichen). Leere Zeilen
und Kommentarzeilen mit `#` werden ignoriert. Optional kann eine Kommentarzeile
das Datenbankdatum enthalten:

```text
# DATE=YYYY-MM-DD
```

Ohne diese Zeile wird das Dateidatum der geladenen `.dat`-Dateien verwendet.
Unter DOS ist die Datenbank auf 256 Signaturen begrenzt. Ein eigener
Datenbankpfad kann als Programmargument uebergeben werden.

## ClamAV-Datenbankunterstuetzung

KAVWIN kann eine ClamAV-`.hdb`- oder `.ndb`-Datei direkt als einzelnes
Programmargument lesen. HDB-Eintraege werden anhand von MD5 und Dateigroesse
geprueft. Bei NDB werden TargetType 0 und 1, feste dezimale Offsets oder `*`
sowie Hex-Bytes und `??` unterstuetzt. Erweiterte ClamAV-Ausdruecke sind nicht
implementiert.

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

Kopiere die lokalen ClamAV-Dateien `main.cvd`, `daily.cvd` oder beliebige
andere `.cvd`-Dateien direkt in den Projektordner `CLAMAV\`. Starte danach
`update_db.bat` per Doppelklick. Die Batch-Datei legt `CLAMAV\` bei Bedarf an
und meldet klar, wenn darin keine `.cvd`-Datei liegt. Es wird nichts aus dem
Internet geladen. Benoetigt werden Python 3.8 oder neuer sowie `sigtool` aus
einer ClamAV-Installation; `sigtool` muss im `PATH` liegen oder dessen
Installationsordner muss in `CLAMAV_HOME` angegeben sein.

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

## Lizenz

Dieses Projekt steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
