# KLUTECH ANTIVIR

**Version:** KAV 0.2612

**Autor:** Otacon86

KLUTECH ANTIVIR ist ein kleines On-Demand-Scanprojekt mit getrennten
Programmen für MS-DOS 6.00 und Windows 95/98. Es dient als historisches
Lern- und Demonstrationsprojekt und ist kein vollständiger, unterstützter
oder aktueller Virenschutz. Die enthaltene Beispielsignatur ist harmlos und
erkennt keine Schadsoftware. Verwende das Programm nicht als Ersatz für
aktuelle Sicherheitssoftware.

## Funktionen und Grenzen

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
- KAVWIN kann zusätzlich einzelne ClamAV-`.hdb`- und `.ndb`-Dateien als
  Programmargument verwenden. Es werden nur Teilmengen der ClamAV-Formate
  unterstützt; Einzelheiten und Einschränkungen stehen weiter unten.

## Disketten- und ZIP-Version

Die **Diskettenversion (1,44 MB)** ist als kompakte Laufzeit-Ausgabe für einen
DOS-Rechner gedacht: Sie enthält das DOS-Programm, eine kleine
`VIRENDB`-Datenbank und die knappe `README.TXT`. Sie ist auf das begrenzte
Speichermedium und die 8.3-Namensregeln ausgelegt. Quellcode, Build-Werkzeuge
und große ClamAV-Datenbanken gehören nicht in diese Ausgabe.

Die **ZIP-Version** ist das vollständige Projektpaket für Windows und
Entwicklung. Sie enthält zusätzlich zu den Laufzeitdateien die Quellen,
Dokumentation, Open-Watcom-Builddateien sowie Werkzeuge für Datenbankpflege
und -konvertierung. Lokale ClamAV-Datenbankdateien können separat in
`CLAMAV\` abgelegt und mit `update_db.bat` verarbeitet werden.

Beide Ausgaben verwenden dieselbe KAV-DOS-Signatursyntax. Die ZIP-Ausgabe
enthält nicht automatisch eine vollständige, aktuelle ClamAV-Datenbank; der
Updater lädt keine Signaturen aus dem Internet.

## Bauen mit Open Watcom V2

**System:** MS-DOS 6.00 für KAVDOS, Windows 95/98 für KAVWIN. Für KAVDOS
sind ein 16-Bit-Build im Large-Modell und mindestens 2 MB RAM vorgesehen.
Zum Übersetzen wird Open Watcom V2 benötigt.

Installiere Open Watcom V2 und öffne eine passende Open-Watcom-
Eingabeaufforderung im Projektverzeichnis. Mit `wmake` wird die
Windows-Version, mit `wmake dos` die DOS-Version gebaut:

```bat
wmake
wmake dos
```

Die Ausgaben liegen unter `bin\KAVWIN.exe` und `bin\KAVDOS.EXE`. KAVDOS.EXE
ist ein 8.3-konformer Name und kann unter DOS direkt verwendet werden. Die
DOS-Ausgabe wird als 16-Bit-Programm im Large-Modell erstellt.

## Bedienung

### MS-DOS

Wechsle in das Projekt- bzw. Programmverzeichnis und starte den Scan mit
einem Verzeichnispfad:

```bat
KAVDOS C:\DATEIEN
```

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
bin\KAVWIN.exe virendb\HDB\KAVH0001.HDB
```

## KAV-Datenbankformat

Jede Signaturzeile hat das Format `NAME=HEXBYTES`: ein Name, ein Gleichheits-
zeichen und eine gerade Anzahl hexadezimaler Zeichen (Bytes ohne Trennzeichen).
Leere Zeilen und Kommentarzeilen, die mit `#` beginnen, werden ignoriert.
Optional kann das Datenbankdatum in einer Kommentarzeile stehen:

```text
# DATE=YYYY-MM-DD
SAMPLE_TEXT=4B41565343414E
```

Ohne Datumszeile wird das Datum der Datenbankdatei verwendet. KAVDOS erlaubt
maximal 256 Signaturen, bis zu 64 Bytes je Signatur und begrenzte Zeilenlängen.
Ungültige Einträge führen zu einem Fehler und werden nicht stillschweigend
übersprungen. KAVWIN und KAVDOS lesen die einfachen `.dat`-Dateien beim Start.

## ClamAV-Signaturen

ClamAV-Signaturen sind Drittanbieter-Daten und nicht dasselbe wie die
MIT-lizenzierte KAV-Software. Beziehe sie aus einer offiziellen bzw.
vertrauenswürdigen ClamAV-Quelle und prüfe die jeweils geltenden
Nutzungs- und Weitergabebedingungen. Die MIT-Lizenz dieses Projekts erteilt
keine Rechte an ClamAV-Datenbanken.

KAVWIN kann einzelne ClamAV-`.hdb`- oder `.ndb`-Dateien als einzelnes
Programmargument lesen. HDB-Einträge werden anhand von MD5 und Dateigröße
geprüft. Bei NDB werden TargetType 0 und 1, dezimale feste Offsets oder `*`,
Hex-Bytes und `??` unterstützt. Erweiterte ClamAV-Ausdrücke sind nicht
implementiert.

`tools\filter_db.py` bereitet entpackte Datenbanken für KAVWIN vor: HDB-Dateien
werden unverändert übernommen, NDB-Dateien auf TargetType 0 und 1 gefiltert.
Für die gemeinsame DOS-/Windows-DAT-Datenbank kann eine eingeschränkte
NDB-Teilmenge konvertiert werden:

```bat
python tools\convert_ndb.py C:\AV\DB\sample.ndb virendb\sample.dat
```

Der Konverter übernimmt nur TargetType 0, Offset `*`, Namen mit höchstens
31 Zeichen und exakte Hex-Signaturen mit 1 bis 64 Bytes. TargetType 1, feste
Offsets, `??` und weitere NDB-Syntax werden ausgelassen. HDB-Einträge sind
MD5-Dateihashes und lassen sich nicht verlustfrei in Byte-Muster umwandeln;
sie bleiben als HDB nur für KAVWIN nutzbar. Die KAV-DAT-Datei ist daher kein
Ersatz für eine vollständige ClamAV-Datenbank.

### Lokale Datenbank mit `update_db.bat` aktualisieren

Lege lokale ClamAV-`.cvd`-Dateien, zum Beispiel `main.cvd` und `daily.cvd`,
im Projektordner `CLAMAV\` ab und starte `update_db.bat`. Das Skript lädt
nichts aus dem Internet. Benötigt werden Python 3.8 oder neuer und `sigtool`
aus einer ClamAV-Installation. `sigtool` muss im `PATH` liegen oder sein
Installationsordner über `CLAMAV_HOME` angegeben sein.

Der Updater entpackt die lokalen CVD-Dateien mit `sigtool`, legt HDB-Dateien
unter kurzen Namen wie `virendb\HDB\KAVH0001.HDB` ab und schreibt die
unterstützte NDB-Teilmenge nach `virendb\KAVDB.DAT`. Diese DAT-Datei wird beim
nächsten Start automatisch geladen. Für HDB-Dateien starte KAVWIN mit dem
gewünschten Dateipfad, wie im Bedienungsbeispiel gezeigt.

Der gemeinsame DOS-/Windows-DAT-Bestand bleibt auf 256 Einträge beschränkt.
Es werden nur NDB-Signaturen mit TargetType 0, Offset `*`, Namen bis
31 Zeichen und exakten Hex-Mustern bis 64 Bytes übernommen. Andere Einträge
und solche oberhalb des Limits werden gezählt und ausgelassen.

## Lizenz

KLUTECH ANTIVIR steht unter der MIT-Lizenz. Siehe [LICENSE](LICENSE).
