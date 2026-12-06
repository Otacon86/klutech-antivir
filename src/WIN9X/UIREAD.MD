# Win32-GUI

`MAINWIN.C` implementiert das feste ANSI-Hauptfenster, den
Laufwerk-/Verzeichnispicker und den Scan-Dialog fuer die Signaturdatenbank.
Der Fortschritts-Callback pumpt die Nachrichtenschleife periodisch, so dass
**Abbrechen** auch bei grossen Verzeichnissen und Dateien reagiert.

Das Hauptfenster wird von KAVWIN aus `KAVWIN.C` und den gemeinsamen
Scan-Modulen in `SRC\COMMON\` verwendet.
