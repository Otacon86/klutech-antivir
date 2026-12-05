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

## Lizenz

Dieses Projekt steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
