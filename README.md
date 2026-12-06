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
  gelten 8.3-Dateinamen und die Speichergrenzen des Programms. Signaturen
  werden einzeln aus der Datenbank gestreamt; statische 4-KB-/16-KB-Puffer
  vermeiden das Laden der gesamten Datenbank in den Arbeitsspeicher.
- **Windows 95/98:** Win32-GUI mit Auswahl eines Laufwerks oder Verzeichnisses,
  Fortschrittsanzeige, Zähler für geprüfte Dateien und Funde sowie
  Abbruchmöglichkeit. Ohne explizite Datenbank wählt KAVWIN `KAVEXT\`, falls
  vorhanden, andernfalls `VIRENDB\`. Die Retro-Icons werden als klassische,
  unkomprimierte ICO-Ressourcen eingebunden.
- **KAVAUTO:** optionaler Tray-Wächter ohne sichtbares Hauptfenster. Er wartet
  ereignisbasiert auf Dateiänderungen in den konfigurierten Ordnern und scannt
  nur ausgewählte ausführbare Dateitypen bis 4 MB.
- KAVDOS und der DAT-Fallback von KAVWIN/KAVAUTO laden einfache
  `.dat`-Signaturen aus `virendb\`. Das gemeinsame Format `NAME=HEXBYTES`
  ist kompakt und auf höchstens 256 Signaturen begrenzt.
- KAVWIN kann einzelne ClamAV-`.hdb`- und `.ndb`-Dateien oder einen Ordner mit
  solchen Dateien als Programmargument verwenden. Es werden nur Teilmengen
  der ClamAV-Formate unterstützt.

## Disketten- und ZIP-Version

Die **Diskettenversion (1,44 MB)** ist als kompakte DOS-Laufzeitausgabe
gedacht: Sie enthält KAVDOS, `README.TXT` und nur die kleinen
`virendb\*.dat`-Dateien. Quellcode, Build-Werkzeuge und große ClamAV-
Datenbanken gehören nicht auf die Diskette. Einen eventuell vorhandenen
älteren Ordner `virendb\HDB\` nicht in die Floppy-Ausgabe übernehmen.

Die **ZIP-Version** enthält das vollständige Projekt mit KAVDOS-, KAVWIN- und
KAVAUTO-Quellcode, Builddateien, Icons, Dokumentation und Werkzeugen zur
Datenbankpflege. Die generierte erweiterte Datenbank `KAVEXT\` wird
lokal aus ClamAV-Dateien erstellt und nicht ins Repository eingecheckt.

Beide Varianten verwenden dieselbe kompakte KAV-DAT-Syntax. Die ZIP-Version
enthält nicht automatisch eine vollständige oder aktuelle ClamAV-Datenbank.

## Systemanforderungen und Build

- **MS-DOS:** MS-DOS 6.00, 16-Bit Large-Modell (`-ml`), mindestens 2 MB RAM.
- **Windows:** Windows 95 oder Windows 98.
- **Build:** Open Watcom V2 mit `wcl`, `wcl386`, `wmake` und `wrc`, sowie
  Python 3.8 oder neuer.

Im Projektverzeichnis `build.bat` oder `wmake` ausführen:

```bat
wmake
```

Der Gesamtlauf erzeugt zuerst `RES\KAVWIN.ICO` und `RES\KAVAUTO.ICO`,
kompiliert `KAVWIN.RC` und `KAVAUTO.RC` und erstellt anschließend
`bin\KAVWIN.exe`, `bin\KAVAUTO.EXE` und `bin\KAVDOS.EXE`. Alle Programm-,
Ressourcen- und Icondateinamen sind 8.3-konform. `wmake dos` baut weiterhin
nur den DOS-Scanner.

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

Ohne Datenbankargument lädt KAVWIN zuerst `KAVEXT\`, falls vorhanden, sonst
die `.dat`-Dateien aus `virendb\`. Eine alternative DAT-, HDB- oder NDB-Datei
kann beim Start übergeben werden. Für die erweiterte Datenbank siehe
[KAVEXT](#erweiterte-datenbank-für-kavwin).

### KAVAUTO (Windows 95/98)

Starte `bin\KAVAUTO.EXE` aus dem Projektverzeichnis. Der Wächter erscheint nur
als Tray-Icon. Das Kontextmenü schaltet die Überwachung aus/ein, startet
`KAVWIN.exe` oder beendet KAVAUTO. Beim Wiederaufnehmen wird ein einmaliger
Abgleich der überwachten Ordner ausgeführt.

Ohne Konfigurationsdatei werden das Windows-Verzeichnis, `SYSTEM` darunter,
`DESKTOP` darunter und der Windows-Temp-Ordner überwacht; nicht vorhandene
Ordner werden übersprungen. `KAVAUTO.INI` neben der EXE kann bis zu acht Ordner
unter `[Paths]` festlegen:

```ini
[Paths]
Path1=C:\WINDOWS
Path2=C:\WINDOWS\SYSTEM
Path3=C:\TEMP
Path4=C:\DOWNLOAD
```

Nicht angegebene Einträge behalten ihre Standardwerte; ein leerer Eintrag
deaktiviert den betreffenden Platz. Nicht vorhandene Ordner werden übersprungen;
andere Pfadfehler werden gemeldet. Doppelte Pfade werden zusammengefasst,
überlappende Ordner aber einzeln überwacht. Die Benachrichtigung beobachtet nur
den jeweiligen Ordner selbst; weitere Unterordner müssen als eigene Pfade
eingetragen werden. Relative Pfade beziehen sich auf den Ordner der INI-Datei.
Da `FindFirstChangeNotification` keine Dateinamen liefert, werden bei einem
Ereignis die betreffenden Ordner erneut aufgelistet; vor dem Öffnen filtert
KAVAUTO streng auf `.EXE`, `.COM`, `.SCR`, `.BAT`, `.PIF`, `.VBS` und `.DLL`
und überspringt Dateien größer als 4 MB. Bei einem Treffer kannst du die Datei
mit `.VIR` umbenennen, löschen oder unverändert lassen.

KAVAUTO verwendet zuerst eine HDB-/NDB-Datenbank in `KAVEXT\`; andernfalls
lädt es die DAT-Signaturen aus `VIRENDB\`. Die Verzeichnisse werden relativ zum
aktuellen Projekt-/Arbeitsverzeichnis gesucht. Der Wächter scannt beim ersten
Start keine vorhandenen Dateien, sondern reagiert auf Änderungen ab dem Start.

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

Der Updater erzeugt sowohl die kompakte `virendb\KAVDB.DAT` als auch
`KAVEXT\`. Die DAT-Datei enthält höchstens 256 unterstützte
Signaturen; HDB-Dateien werden nicht in `virendb\` abgelegt.

### Erweiterte Datenbank für KAVWIN

`update_db.bat` erstellt zusätzlich `KAVEXT\` mit zusammengeführten,
ungefilterten `.hdb`- und `.ndb`-Dateien unter den 8.3-Namen `KAVHDB.HDB`
und `KAVNDB.NDB`. Die Datensätze werden nicht auf das 256-Signatur-Limit der
Disketten-DAT-Datei gekürzt. Starte KAVWIN aus dem Projektverzeichnis:

```bat
bin\KAVWIN.exe KAVEXT
```

Beim Start zeigt KAVWIN den Ladevorgang und die Anzahl unterstützter
Signaturen an. HDB-Dateien werden zeilenweise geprüft; NDB-Einträge werden
einmalig in einen kompakten, wiederverwendbaren Byte-Paar-Index geladen.
Zieldateien werden anschließend gestreamt und mit passenden Kandidaten
abgeglichen, statt für jede Signatur vollständig erneut gelesen zu werden.
Nicht unterstützte NDB-Syntax wird übersprungen und über `stderr` gemeldet;
fehlerhafte Einträge oder Zeilen über 64 KB brechen das Laden mit einer
Fehlermeldung ab. Andere ClamAV-Datenbanktypen werden nicht unterstützt.
KAVEXT ist kein vollständiger ClamAV-Scanner und wird lokal generiert, nicht
eingecheckt.

## Lizenz

Dieses Projekt steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
