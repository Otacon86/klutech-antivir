# KLUTECH ANTIVIR

**Version:** KAV 0.2612
**Autor:** Otacon86

KLUTECH ANTIVIR ist ein kleines On-Demand-Scanprojekt mit getrennten
Programmen für MS-DOS 6.00, Windows 95/98 und einem optionalen
Windows-2000/XP-Zweig. Es ist ein historisches Lern-
und Demonstrationsprojekt, kein vollständiger oder aktueller Virenschutz.
Die enthaltene Beispielsignatur ist harmlos und erkennt keine Schadsoftware.
Verwende das Programm nicht als Ersatz für aktuelle Sicherheitssoftware.

## Funktionen und Grenzen

- **MS-DOS 6.00:** eigenständiger 16-Bit-Scanner im Large-Modell. Er durchsucht
  das angegebene Verzeichnis einschließlich Unterverzeichnissen, zeigt
  geprüfte und übersprungene Dateien sowie Funddetails an und lässt sich mit
  **ESC** abbrechen. Am Scan-Ende erscheint eine Zusammenfassung und ein kurzer
  PC-Speaker-Ton. Unter DOS gelten 8.3-Dateinamen und die Speichergrenzen des
  Programms. Signaturen werden einzeln aus der Datenbank gestreamt; statische
  4-KB-/16-KB-Puffer vermeiden das Laden der gesamten Datenbank in den
  Arbeitsspeicher.
- **Windows 95/98:** Win32-GUI mit Auswahl eines Laufwerks oder Verzeichnisses,
  Fortschrittsanzeige, Zähler für geprüfte Dateien und Funde sowie
  Abbruchmöglichkeit. Nach jedem Scan zeigt ein Ergebnisdialog geprüfte und
  übersprungene Dateien sowie Fundpfade und Signaturnamen; Details sind auf
  zwölf Funde begrenzt. Ein kurzer Systemklang wird am Scan-Ende angefordert.
  Ohne explizite Datenbank bevorzugt KAVWIN `VIRENDB\KAVEXT.HDB` und
  `VIRENDB\KAVEXT.NDB`, danach `VIRENDB\KAVWMINI.DAT` oder
  `VIRENDB\KAVDOS.DAT`. Die Retro-Icons werden als klassische, unkomprimierte
  ICO-Ressourcen eingebunden.
- **KAVAUTO:** optionaler Tray-Wächter ohne sichtbares Hauptfenster. Er wartet
  ereignisbasiert auf Dateiänderungen in den konfigurierten Ordnern und scannt
  nur ausgewählte ausführbare Dateitypen bis 4 MB.
- KAVDOS und der DAT-Fallback von KAVWIN/KAVAUTO laden einfache
  `.dat`-Signaturen aus `VIRENDB\`. Das gemeinsame Format `NAME=HEXBYTES`
  wird verwendet. KAVDOS begrenzt die Datenbank auf 4.096 Signaturen und
  262.144 Bytes; die Windows-Mini-Datenbank darf bis zu 1.228.800 Bytes groß
  sein.
- KAVWIN kann einzelne ClamAV-`.hdb`- und `.ndb`-Dateien oder einen Ordner mit
  solchen Dateien als Programmargument verwenden. Es werden nur Teilmengen
  der ClamAV-Formate unterstützt.

## Disketten- und ZIP-Version

Die **Diskettenversion (1,44 MB)** kann KAVWIN, KAVAUTO, KAVDOS,
`README.TXT`, `LICENSE` und die kompakten Datenbanken in `VIRENDB\` enthalten.
KAVWIN verwendet `KAVWMINI.DAT`, KAVDOS benötigt `KAVDOS.DAT`. Die Programme
liegen in den Plattformordnern unter `BIN\`. Quellcode,
Build-Werkzeuge und große ClamAV-Datenbanken gehören nicht auf die Diskette.
Einen eventuell vorhandenen älteren Ordner `virendb\HDB\` nicht in die
Floppy-Ausgabe übernehmen.

Die **ZIP-Version** enthält das vollständige Projekt mit KAVDOS-, KAVWIN- und
KAVAUTO-Quellcode, Builddateien, Icons, Dokumentation und Werkzeugen zur
Datenbankpflege. Die generierten Datenbanken unter `VIRENDB\` werden lokal
aus ClamAV-Dateien erstellt und nicht ins Repository eingecheckt.

Beide Varianten verwenden dieselbe kompakte KAV-DAT-Syntax. Die ZIP-Version
enthält nicht automatisch eine vollständige oder aktuelle ClamAV-Datenbank.

## Systemanforderungen und Build

- **MS-DOS:** MS-DOS 6.00, 16-Bit Large-Modell (`-ml`), mindestens 2 MB RAM.
- **Windows:** Windows 95/98 für den Basiszweig; Windows 2000/XP für den
  W2K-Zweig.
- **Build:** Open Watcom V2 mit `wcl`, `wcl386`, `wmake` und `wrc`, sowie
  Python 3.8 oder neuer.

Im Projektverzeichnis `build.bat` oder `wmake` ausführen:

```bat
wmake
```

Der Gesamtlauf erzeugt zuerst `RES\KAVWIN.ICO` und `RES\KAVAUTO.ICO`,
kompiliert `KAVWIN.RC` und `KAVAUTO.RC` und erstellt Programme unter
`BIN\DOS\`, `BIN\WIN9X\` und `BIN\W2K\`. Die Plattformquellen liegen unter
`SRC\DOS\`, `SRC\WIN9X\`, `SRC\W2K\` und `SRC\COMMON\`; Build-Zwischendateien
kommen nach `OBJ\`. `wmake dos`, `wmake win9x` und `wmake w2k` bauen einzelne
Plattformen. `BUILDW2K.BAT` baut den W2K-Zweig.

Alle Windows-Varianten suchen ihre Datenbank relativ zur EXE und zum
Arbeitsverzeichnis in der gemeinsamen `VIRENDB\`. KAVWIN und KAVAUTO laden
bevorzugt `KAVEXT.HDB`/`KAVEXT.NDB`, mit DAT-Fallback auf `KAVWMINI.DAT` oder
`KAVDOS.DAT`. W2K verwendet dieselben vollständigen Datenbankdateien.

## Bedienung

### MS-DOS

Starte den Scan mit einem Verzeichnispfad:

```bat
KAVDOS C:\DATEIEN
```

Ohne zusätzliches Argument lädt KAVDOS `VIRENDB\KAVDOS.DAT` relativ zum
Arbeitsverzeichnis oder zur Projektwurzel. Eine eigene DAT-Datei kann als
zweites Argument angegeben werden:

```bat
KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT
```

Verwende unter DOS ausschließlich 8.3-Datei- und Verzeichnisnamen. **ESC**
bricht den Scan ab.

### Windows 95/98

Starte `BIN\WIN9X\KAVWIN.EXE`, wähle ein Laufwerk oder Verzeichnis und klicke
auf **Scan starten**. Fortschritt, geprüfte Dateien und Funde werden angezeigt;
der Scan lässt sich abbrechen. Nach Abschluss oder Abbruch zeigt ein Dialog
die Scan-Zusammenfassung mit bis zu zwölf Fundpfaden und Signaturnamen.

Ohne Datenbankargument lädt KAVWIN zuerst `VIRENDB\KAVEXT.HDB` /
`VIRENDB\KAVEXT.NDB`, falls vorhanden; andernfalls nutzt es
`VIRENDB\KAVWMINI.DAT` oder `VIRENDB\KAVDOS.DAT`. Gesucht wird im
Arbeitsverzeichnis sowie neben der EXE und in übergeordneten Projektordnern.
Eine alternative DAT-, HDB- oder NDB-Datei kann beim Start übergeben werden.
Für die erweiterte Datenbank siehe
[KAVEXT](#erweiterte-datenbank-für-kavwin).

### KAVAUTO (Windows 95/98)

Starte `BIN\WIN9X\KAVAUTO.EXE` aus dem Projektverzeichnis. Der Wächter
erscheint nur als Tray-Icon. Das Kontextmenü schaltet die Überwachung aus/ein, startet
`KAVWIN.exe` oder beendet KAVAUTO. Beim Wiederaufnehmen wird ein einmaliger
Abgleich der überwachten Ordner ausgeführt.

KAVWIN und KAVAUTO bestätigen Windows-Shutdown-Anfragen unmittelbar und
brechen laufende Scans bzw. Dateiüberwachung ab. Der Tray-Wächter beendet dabei
auch sein verstecktes Fenster und gibt seine Änderungsbenachrichtigungen frei.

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

KAVAUTO verwendet zuerst `VIRENDB\KAVEXT.HDB` / `VIRENDB\KAVEXT.NDB`;
andernfalls lädt es `KAVWMINI.DAT` oder `KAVDOS.DAT` aus `VIRENDB\`. Die
Datenbanksuche berücksichtigt
das aktuelle Arbeitsverzeichnis, das EXE-Verzeichnis und dessen Elternordner.
Der Wächter scannt beim ersten Start keine vorhandenen Dateien, sondern
reagiert auf Änderungen ab dem Start.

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
maximal 4.096 Signaturen in einer höchstens 262.144 Bytes großen Datenbank,
bis zu 64 Bytes je Signatur und begrenzte Zeilenlängen. Es streamt die
Datenbank mit einem kleinen festen Puffer und hält Signaturen nicht als Array
im Speicher. Ungültige Einträge führen zu einem Fehler und werden nicht
stillschweigend übersprungen.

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

Der Updater erzeugt direkt in `VIRENDB\` die vier Dateien `KAVEXT.HDB`,
`KAVEXT.NDB`, `KAVDOS.DAT` und `KAVWMINI.DAT`. `KAVDOS.DAT` ist auf 4.096
Signaturen und 262.144 Bytes begrenzt; `KAVWMINI.DAT` enthält so viele
unterstützte Signaturen, wie in das Limit von 1.228.800 Bytes (1,2 MB) passen.
Alle Plattformen verwenden ausschließlich diese gemeinsame Datenbankstruktur.

### Erweiterte Datenbank für KAVWIN

`update_db.bat` erstellt zusätzlich `VIRENDB\KAVEXT.HDB` und
`VIRENDB\KAVEXT.NDB` mit zusammengeführten, ungefilterten Datensätzen. Diese
KAVDOS bleibt auf 4.096 Signaturen / 262.144 Bytes begrenzt; KAVWMINI wird
separat bis 1.228.800 Bytes gefüllt. Starte KAVWIN aus dem Projektverzeichnis:

```bat
BIN\WIN9X\KAVWIN.EXE VIRENDB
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
