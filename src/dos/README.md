# KAVDOS

Eigenstaendiger Open-Watcom-C-Scanner fuer MS-DOS 6.00 im Large-Modell. Der
DOS-Code liegt getrennt von der Windows-9x-Anwendung und verwendet weder
Win32-Header noch deren Build-Ziel.

## Bauen

In einer Open-Watcom-Eingabeaufforderung im Projektverzeichnis:

```bat
wmake dos
```

Der Build verwendet `wcl -bt=dos -ml -3` (16-Bit-DOS, Large Memory Model,
i386-Code) und legt `bin\KAVDOS.EXE` an. DOS 6.00 unterstuetzt nur
8.3-Dateinamen; vor dem Einsatz auf DOS muss die Datei daher auf einem System
mit Unterstuetzung fuer lange Dateinamen in einen 8.3-Namen wie
`KAVSCAN.EXE` umbenannt werden. `wmake` ohne Ziel baut weiterhin
ausschliesslich die bestehende Windows-9x-Version. `wmake dos-clean` entfernt
nur die DOS-Ausgabe.

## Bedienung und Signaturen

```bat
KAVDOS C:\DATEIEN
```

Ohne Datenbankargument werden alle `virendb\*.dat`-Dateien aus dem
Arbeitsverzeichnis geladen. Eine einzelne eigene `.dat`-Datei kann optional
als zweites Argument angegeben werden:

```bat
KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT
```

Pfade und Dateien muessen DOS-konforme 8.3-Namen verwenden. Der Scanner
durchsucht Unterverzeichnisse, zeigt den aktuellen Dateipfad, gepruefte
Dateien und Funde an und kann mit **ESC** abgebrochen werden. Ein Fund wird
pro passender Signatur und Datei gezaehlt.

Die Textdateien werden vor dem Scan strikt zeilenweise geprueft und in einen
festen Speicherbereich mit maximal 256 Signaturen geladen. Leere Zeilen und
Zeilen mit `#` am Anfang werden ignoriert. `# DATE=YYYY-MM-DD` ist optional;
ohne Kommentar wird das juengste Dateidatum der Datenbankdateien verwendet.
Jede Signaturzeile hat das Format `NAME=HEXBYTES`, z. B.:

```text
SAMPLE_TEXT=4B41565343414E
```

Hex-Bytes muessen vollstaendig und ohne Trennzeichen angegeben werden. Pro
Signatur sind maximal 64 Bytes und pro Datenbankzeile maximal 160 Zeichen
zulaessig. Eine ungueltige oder zu lange Zeile beendet die Pruefung mit
Fehlerstatus; sie wird nicht stillschweigend uebersprungen. Jede Signatur
wird einzeln verarbeitet und die Datei in 1-KB-Bloecken durchsucht. Das
begrenzt den Speicherbedarf, kann bei grossen Datenbanken aber langsam sein.

Dies ist ein Grundgeruest, kein vollstaendiger Virenschutz. Die Beispielzeile
ist nur ein harmloser Testwert; die Syntax ist ein eigenes einfaches Format
und nicht mit ClamAV-Datenbanken kompatibel.
