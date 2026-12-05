# KLUTECH ANTIVIR

**Version:** KAV 0.2612
**Autor:** Otacon86

KLUTECH ANTIVIR ist ein kleines On-Demand-Scanprojekt mit getrennten
Programmen für MS-DOS 6.00 und Windows 95/98. Es ist ein historisches Lern-
und Demonstrationsprojekt, kein vollständiger oder aktueller Virenschutz.
Die enthaltene Beispielsignatur ist harmlos und erkennt keine Schadsoftware.
Verwende das Programm nicht als Ersatz für aktuelle Sicherheitssoftware.

## Funktionen und Grenzen

- **MS-DOS 6.00:** eigenständiger 16-Bit-Scanner im Large-Modell. Er durchsucht
  das angegebene Verzeichnis einschließlich Unterverzeichnissen, zeigt
  geprüfte Dateien und Funde an und lässt sich mit **ESC** abbrechen. Unter DOS
  gelten 8.3-Dateinamen und die Speichergrenzen des Programms.
- **Windows 95/98:** Win32-GUI mit Auswahl eines Laufwerks oder Verzeichnisses,
  Fortschrittsanzeige, Zähler für geprüfte Dateien und Funde sowie
  Abbruchmöglichkeit.
- Beide Varianten laden einfache `.dat`-Signaturen aus `virendb\`. Das
  gemeinsame Format `NAME=HEXBYTES` ist kompakt und auf höchstens 256
  Signaturen begrenzt.
- KAVWIN kann einzelne ClamAV-`.hdb`- und `.ndb`-Dateien oder einen Ordner mit
  solchen Dateien als Programmargument verwenden. Es werden nur Teilmengen
  der ClamAV-Formate unterstützt.

## Disketten- und ZIP-Version

Die **Diskettenversion (1,44 MB)** ist als kompakte DOS-Laufzeitausgabe
gedacht: Sie enthält KAVDOS, `README.TXT` und nur die kleinen
`virendb\*.dat`-Dateien. Quellcode, Build-Werkzeuge und große ClamAV-
Datenbanken gehören nicht auf die Diskette. Einen eventuell vorhandenen
älteren Ordner `virendb\HDB\` nicht in die Floppy-Ausgabe übernehmen.

Die **ZIP-Version** enthält das vollständige Projekt mit KAVDOS- und
KAVWIN-Quellcode, Builddateien, Dokumentation und Werkzeugen zur
Datenbankpflege. Die generierte erweiterte Datenbank `KAVextended\` wird
lokal aus ClamAV-Dateien erstellt und nicht ins Repository eingecheckt.

Beide Varianten verwenden dieselbe kompakte KAV-DAT-Syntax. Die ZIP-Version
enthält nicht automatisch eine vollständige oder aktuelle ClamAV-Datenbank.

## Systemanforderungen und Build

- **MS-DOS:** MS-DOS 6.00, 16-Bit Large-Modell (`-ml`), mindestens 2 MB RAM.
- **Windows:** Windows 95 oder Windows 98.
- **Build:** Open Watcom V2 in einer passenden Build-Eingabeaufforderung.

Im Projektverzeichnis ausführen:

```bat
wmake
wmake dos
```

`wmake` erstellt `bin\KAVWIN.exe`; `wmake dos` erstellt
`bin\KAVDOS.EXE`. Beide Namen sind 8.3-konform.

## Bedienung

### MS-DOS

Starte den Scan mit einem Verzeichnispfad:

```bat
KAVDOS C:\DATEIEN
```

Ohne zusätzliches Argument lädt KAVDOS alle `virendb\*.dat`-Dateien relativ
zum aktuellen Arbeitsverzeichnis. Eine eigene DAT-Datei kann als zweites
Argument angegeben werden:

```bat
KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT
```

Verwende unter DOS ausschließlich 8.3-Datei- und Verzeichnisnamen. **ESC**
bricht den Scan ab.

### Windows 95/98

Starte `bin\KAVWIN.exe`, wähle ein Laufwerk oder Verzeichnis und klicke auf
**Scan starten**. Fortschritt, geprüfte Dateien und Funde werden angezeigt;
der Scan lässt sich abbrechen.

Ohne Datenbankargument lädt KAVWIN die `.dat`-Dateien aus `virendb\`. Eine
alternative DAT-, HDB- oder NDB-Datei kann beim Start übergeben werden. Für
die erweiterte Datenbank siehe [KAVextended](#erweiterte-datenbank-für-kavwin).

## KAV-Datenbankformat

Jede Signaturzeile hat das Format `NAME=HEXBYTES`: ein Name, ein
Gleichheitszeichen und eine gerade Anzahl hexadezimaler Zeichen (Bytes ohne
Trennzeichen). Leere Zeilen und Kommentarzeilen, die mit `#` beginnen, werden
ignoriert. Optional kann das Datenbankdatum in einer Kommentarzeile stehen:

```text
# DATE=YYYY-MM-DD
SAMPLE_TEXT=4B41565343414E
```

Ohne Datumszeile wird das Datum der Datenbankdatei verwendet. KAVDOS erlaubt
maximal 256 Signaturen, bis zu 64 Bytes je Signatur und begrenzte Zeilenlängen.
Ungültige Einträge führen zu einem Fehler und werden nicht stillschweigend
übersprungen.

## ClamAV-Signaturen und Datenbankpflege

ClamAV-Signaturen sind Drittanbieter-Daten und nicht durch die MIT-Lizenz
dieses Projekts abgedeckt. Beziehe sie aus einer offiziellen bzw.
vertrauenswürdigen ClamAV-Quelle und prüfe die geltenden Nutzungs- und
Weitergabebedingungen. Der Updater lädt keine Signaturen aus dem Internet.

KAVWIN prüft HDB-Einträge anhand von MD5 und Dateigröße. Bei NDB unterstützt
es TargetType 0 und 1, dezimale Offsets oder `*`, Hex-Bytes und `??`.
Erweiterte ClamAV-Ausdrücke werden nicht implementiert.

`tools\filter_db.py` kann entpackte Datenbanken für KAVWIN filtern oder mit
`--extended` HDB-/NDB-Dateien unverändert zusammenführen. Für die kompakte
DOS-/Windows-DAT-Datenbank kann eine eingeschränkte NDB-Teilmenge konvertiert
werden:

```bat
python tools\convert_ndb.py C:\AV\DB\sample.ndb virendb\sample.dat
```

Der Konverter übernimmt nur TargetType 0, Offset `*`, Namen mit höchstens
31 Zeichen und exakte Hex-Signaturen mit 1 bis 64 Bytes. TargetType 1, feste
Offsets, `??` und weitere NDB-Syntax werden ausgelassen. HDB-Einträge sind
MD5-Dateihashes und lassen sich nicht verlustfrei in Byte-Muster umwandeln.
Die KAV-DAT-Datei ist daher kein Ersatz für eine vollständige ClamAV-Datenbank.

### Lokale Datenbank mit `update_db.bat` aktualisieren

Lege lokale ClamAV-Dateien wie `main.cvd` und `daily.cvd` in `CLAMAV\` im
Projektverzeichnis und starte `update_db.bat`. Benötigt werden Python 3.8 oder
neuer sowie `sigtool` aus einer ClamAV-Installation. `sigtool` muss im `PATH`
liegen oder sein Installationsordner über `CLAMAV_HOME` angegeben sein.

Der Updater erzeugt sowohl die kompakte `virendb\KAVDB.DAT` als auch die
erweiterte Variante. Die DAT-Datei enthält höchstens 256 unterstützte
Signaturen; HDB-Dateien werden nicht in `virendb\` abgelegt.

### Erweiterte Datenbank für KAVWIN

`update_db.bat` erstellt zusätzlich `KAVextended\` mit zusammengeführten,
ungefilterten `.hdb`- und `.ndb`-Dateien unter den 8.3-Namen `KAVHDB.HDB`
und `KAVNDB.NDB`. Die Datensätze werden nicht auf das 256-Signatur-Limit der
Disketten-DAT-Datei gekürzt. Starte KAVWIN aus dem Projektverzeichnis:

```bat
bin\KAVWIN.exe KAVextended
```

KAVWIN liest die Dateien im Ordner zeilenweise, ohne die gesamte Datenbank
in den Arbeitsspeicher zu laden. Andere ClamAV-Datenbanktypen werden nicht
unterstützt. Nicht unterstützte oder zu lange NDB-Zeilen werden übersprungen
und über `stderr` gemeldet. Die erweiterte Ausgabe ist ungekürzt, aber kein
vollständiger ClamAV-Scanner; große NDB-Bestände können langsam zu durchsuchen
sein. `KAVextended\` wird lokal generiert und nicht eingecheckt.

## Lizenz

Dieses Projekt steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
