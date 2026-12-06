KLUTECH ANTIVIR - KAV 0.2612
============================

On-Demand-Scanner fuer MS-DOS 6.00 und Windows 95/98.
Dieses Programm ist ein Lernprojekt, kein vollstaendiger
oder aktueller Virenschutz. Die Beispieldatenbank ist
harmlos und erkennt keine Schadsoftware.

MS-DOS
------
Starten Sie KAVDOS.EXE mit einem Verzeichnispfad:

  KAVDOS C:\DATEIEN

Der Scanner durchsucht auch Unterverzeichnisse. ESC
bricht den Scan ab. Am Ende erscheint eine Zusammenfassung
mit geprueften/uebersprungenen Dateien und bis zu acht
Funddetails; ein kurzer PC-Speaker-Ton meldet das Scan-Ende.
Verwenden Sie DOS-konforme 8.3-Namen.

Ohne Datenbankargument wird VIRENDB\KAVDOS.DAT aus dem
Arbeitsverzeichnis oder relativ zu BIN\DOS\ gesucht. Optional:

  KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT

WINDOWS 95/98
-------------
Starten Sie BIN\WIN9X\KAVWIN.EXE. Waehlen Sie ein Laufwerk oder
Verzeichnis und klicken Sie auf Scan starten. Mit
Abbrechen koennen Sie den Scan stoppen. Der Ergebnisdialog
zeigt gepruefte/uebersprungene Dateien und bis zu zwoelf
Fundpfade mit Signaturnamen.

Ohne Datenbankargument verwendet KAVWIN.EXE zuerst
VIRENDB\KAVEXT.HDB und VIRENDB\KAVEXT.NDB, falls
vorhanden. Sonst wird VIRENDB\KAVWMINI.DAT oder
VIRENDB\KAVDOS.DAT verwendet. Gesucht wird im
Arbeitsverzeichnis, neben der EXE und im uebergeordneten
Verzeichnis. Die erweiterte Datenbank liegt direkt unter
VIRENDB:

  BIN\WIN9X\KAVWIN.EXE VIRENDB

WINDOWS 2000/XP (W2K)
---------------------
Der getrennte Build verwendet SRC\W2K\ und erzeugt:

  BIN\W2K\KAVY2K.EXE
  BIN\W2K\KAVY2KAUTO.EXE

Die W2K-Programme laden dieselbe vollstaendige Datenbank aus
VIRENDB\ wie WIN9X. Mit "build_w2k.bat" oder "wmake w2k"
bauen. Die Datenbankdateien liegen ausschliesslich in VIRENDB\.

QUELLEN UND BUILD
-----------------
Quellen: SRC\DOS\, SRC\WIN9X\, SRC\W2K\ und SRC\COMMON\.
Binaries: BIN\DOS\, BIN\WIN9X\ und BIN\W2K\.
Build-Zwischendateien liegen in OBJ\.
Der Gesamt-Build erfolgt mit "build.bat" oder "wmake all".

SIGNATURDATENBANK
-----------------
DAT-Dateien enthalten Eintraege im Format:

  NAME=HEXBYTES

KAVDOS verwendet hoechstens 4.096 Signaturen und
262.144 Bytes. Die Windows-Mini-Datenbank kann bis zu
1.228.800 Bytes enthalten. KAVDOS und KAVWIN lesen einfache DAT-Dateien;
das Format ist nicht mit allen ClamAV-Signaturen kompatibel.

Die Beispielsignatur ist nur ein Testwert. ClamAV-HDB-
Dateien werden von KAVWIN zusaetzlich unterstuetzt,
NDB-Dateien und die KAV-DAT-Konvertierung jedoch nur
teilweise. Sie bieten keine vollstaendige ClamAV-
Abdeckung. Signaturdaten sind nicht Teil der MIT-Lizenz.

DISKETTE (1,44 MB)
------------------
KAVWIN.EXE, KAVAUTO.EXE, KAVDOS.EXE, LICENSE, diese
README.TXT sowie VIRENDB\KAVWMINI.DAT und
VIRENDB\KAVDOS.DAT sind fuer die Diskette vorgesehen.
KAVDOS.DAT enthaelt hoechstens 4.096 Signaturen und
262.144 Bytes;
KAVWMINI.DAT bleibt unter 1.228.800 Bytes. Keine
KAVEXT- oder HDB-Daten mitkopieren.

LIZENZ
------
MIT-Lizenz. Copyright (c) 2026 Otacon86.
Den vollstaendigen Lizenztext finden Sie in LICENSE
im Projektordner oder auf der Diskette.
