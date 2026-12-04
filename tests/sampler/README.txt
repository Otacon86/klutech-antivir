Harmloser KLUTECH ANTIVIR NDB-Sampler (ausschliesslich kuenstliche Testdaten)

Erzeugen oder erneuern (Python 3 auf dem Entwicklungs-PC):
  python tests\make_sampler.py

Im Scanner tests\sampler als Scan-Verzeichnis und
tests\signatures\sampler.ndb als Datenbank auswaehlen. Die vier Dateien
hit-001.txt bis hit-004.txt loesen jeweils genau einen anderen Testtreffer
aus; no-hit.txt loest keinen aus. Erwartet werden insgesamt 4 Funde.

Die Datenbank enthaelt vier Treffer-Regeln und zusaetzliche gueltige
NDB-Testzeilen bis mindestens 128 KiB. Die Auffuellzeilen sind TargetType 1
(PE) mit einem Offset von 1 MiB; die mitgelieferten Textdateien sind keine
PE-Dateien und loesen diese Regeln daher nicht aus. Alle Namen und Marker
sind ausdruecklich Testdaten, keine Bedrohungsbezeichnungen.
