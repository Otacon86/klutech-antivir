# KAVAUTO

`src\guard\main.c` implementiert den optionalen Win9x-Tray-Wächter. Er verwendet
`FindFirstChangeNotificationA` mit `bWatchSubtree = FALSE` und
`MsgWaitForMultipleObjects` statt periodischem Polling. Jeder zu überwachende
Unterordner muss einzeln in `KAVAUTO.INI` neben der EXE stehen; fehlende Pfade
werden übersprungen. Siehe den KAVAUTO-Abschnitt in der Projekt-README.

Bei einem Verzeichnisereignis wird der betroffene Baum erneut aufgelistet,
Dateien werden aber erst nach Whitelist- und 4-MB-Größenprüfung an die
vorhandene Scan-Engine übergeben. Treffer werden mit Signaturname gemeldet;
Umbenennen und Löschen erfolgen nur nach ausdrücklicher Auswahl.

Open-Watcom-Build: `wmake auto` erstellt `bin\KAVAUTO.EXE` samt eingebettetem
Tray-Icon; `wmake` erstellt KAVWIN, KAVAUTO und KAVDOS gemeinsam.
