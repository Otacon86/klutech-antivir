# KAVDOS

Eigenstaendiger Open-Watcom-C-Scanner fuer MS-DOS 6.00 im Large-Modell. Der
DOS-Code liegt unter `SRC\DOS\`, gemeinsame Module unter `SRC\COMMON\`, und
verwendet weder
Win32-Header noch deren Build-Ziel.

## Bauen

In einer Open-Watcom-Eingabeaufforderung im Projektverzeichnis:

```bat
wmake dos
```

Der Build verwendet `wcl -bt=dos -ml -3` (16-Bit-DOS, Large Memory Model,
i386-Code) und legt `BIN\DOS\KAVDOS.EXE` an. DOS 6.00 unterstuetzt nur
8.3-Dateinamen; vor dem Einsatz auf DOS muss die Datei daher auf einem System
mit Unterstuetzung fuer lange Dateinamen in einen 8.3-Namen wie
`KAVSCAN.EXE` umbenannt werden. `wmake` ohne Ziel baut KAVWIN, KAVAUTO und
KAVDOS; `wmake dos` baut nur KAVDOS. `wmake dos-clean` entfernt nur die
DOS-Ausgabe.

## Bedienung und Signaturen

```bat
KAVDOS C:\DATEIEN
```

Ohne Datenbankargument wird `VIRENDB\KAVDOS.DAT` aus dem
Arbeitsverzeichnis oder relativ zu `BIN\DOS\` geladen. Eine einzelne eigene `.dat`-Datei kann optional
als zweites Argument angegeben werden:

```bat
KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT
```

Pfade und Dateien muessen DOS-konforme 8.3-Namen verwenden. Der Scanner
durchsucht Unterverzeichnisse, zeigt den aktuellen Dateipfad, gepruefte
Dateien und Funde an und kann mit **ESC** abgebrochen werden. Ein Fund wird
pro passender Signatur und Datei gezaehlt.

Die Datenbankdateien werden vor dem Scan vollstaendig validiert; dabei werden
maximal 4.096 Signaturen aus einer hoechstens 256-KB-grossen Datenbank
gezaehlt, aber nicht als Array im Speicher gehalten.
Beim Scan wird jeweils nur eine Signatur aus der gewaehlten Datenbankdatei
eingelesen und nach der Pruefung verworfen. Datenbankzeilen werden blockweise
mit einem statischen 4-KB-Puffer gelesen; die Zieldatei wird mit einem statischen
16-KB-Puffer durchsucht. Es gibt keine Heap-Allokationen fuer die Signaturen.
Leere Zeilen und Zeilen mit `#` am Anfang werden ignoriert.
`# DATE=YYYY-MM-DD` ist optional; ohne Kommentar wird das juengste Dateidatum
der Datenbankdateien verwendet. Jede Signaturzeile hat das Format
`NAME=HEXBYTES`, z. B.:

```text
SAMPLE_TEXT=4B41565343414E
```

Hex-Bytes muessen vollstaendig und ohne Trennzeichen angegeben werden. Pro
Signatur sind maximal 64 Bytes und pro Datenbankzeile maximal 160 Zeichen
zulaessig. Eine ungueltige oder zu lange Zeile beendet die Pruefung mit
Fehlerstatus; sie wird nicht stillschweigend uebersprungen. Der geringe
Speicherverbrauch bedeutet, dass die Datenbank fuer jede Zieldatei erneut
gelesen wird; grosse Datenbanken und Verzeichnisbaeume koennen daher laenger
zum Scannen brauchen.

Dies ist ein Grundgeruest, kein vollstaendiger Virenschutz. Die Beispielzeile
ist nur ein harmloser Testwert; die Syntax ist ein eigenes einfaches Format
und nicht mit ClamAV-Datenbanken kompatibel.
