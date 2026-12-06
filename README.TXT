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
bricht den Scan ab. Verwenden Sie DOS-konforme 8.3-Namen.

Ohne Datenbankargument werden die Dateien VIRENDB\*.DAT
aus dem aktuellen Arbeitsverzeichnis geladen. Optional:

  KAVDOS C:\DATEIEN C:\SIGNATUR\BASIC.DAT

WINDOWS 95/98
-------------
Starten Sie KAVWIN.exe. Waehlen Sie ein Laufwerk oder
Verzeichnis und klicken Sie auf Scan starten. Mit
Abbrechen koennen Sie den Scan stoppen.

Ohne Datenbankargument verwendet KAVWIN.exe zuerst
KAVEXT, falls vorhanden, sonst die DAT-Dateien in
VIRENDB. Die erweiterte HDB/NDB-Datenbank liegt unter
KAVEXT:

  KAVWIN.exe KAVEXT

SIGNATURDATENBANK
-----------------
DAT-Dateien enthalten Eintraege im Format:

  NAME=HEXBYTES

Es sind hoechstens 256 Signaturen vorgesehen. KAVDOS
und KAVWIN lesen einfache DAT-Dateien; das Format ist
nicht mit allen ClamAV-Signaturen kompatibel.

Die Beispielsignatur ist nur ein Testwert. ClamAV-HDB-
Dateien werden von KAVWIN zusaetzlich unterstuetzt,
NDB-Dateien und die KAV-DAT-Konvertierung jedoch nur
teilweise. Sie bieten keine vollstaendige ClamAV-
Abdeckung. Signaturdaten sind nicht Teil der MIT-Lizenz.

LIZENZ
------
MIT-Lizenz. Copyright (c) 2026 Otacon86.
Den vollstaendigen Lizenztext finden Sie in LICENSE
im ZIP-Paket bzw. im Projektarchiv.
