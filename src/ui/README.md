# Win32-GUI und spaeterer Tray-Ausbau

`main_window.c` implementiert das feste ANSI-Hauptfenster, den
Laufwerk-/Verzeichnispicker und den Scan-Dialog fuer die Signaturdatenbank.
Der Fortschritts-Callback pumpt die Nachrichtenschleife periodisch, so dass
**Abbrechen** auch bei grossen Verzeichnissen und Dateien reagiert.

Tray-Icon, Echtzeit-Waechter und Warnfenster sind weiterhin nicht enthalten.
