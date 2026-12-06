CC = wcl386
WRC = wrc
PYTHON = python
CFLAGS = -q -bt=nt -bw -mf -4 -os -s -I=include
LFLAGS = -l=nt_win
WIN_LIB_PATH = -"LIBPath $(%WATCOM)\lib386\nt;$(%WATCOM)\lib386\win"
LIBS = comctl32.lib shell32.lib ole32.lib
OUT = bin\KAVWIN.exe
SOURCES = src\main.c src\engine.c src\clamav_db.c src\md5.c src\common\kavsig.c src\ui\main_window.c
WIN_RES = bin\KAVWIN.RES
AUTO_OUT = bin\KAVAUTO.EXE
AUTO_SOURCES = src\guard\main.c src\engine.c src\clamav_db.c src\md5.c src\common\kavsig.c
AUTO_RES = bin\KAVAUTO.RES
DOS_CC = wcl
DOS_CFLAGS = -q -bt=dos -ml -3 -os -s -I=include
DOS_LIB_PATH = -"LIBPath $(%WATCOM)\lib286\dos"
DOS_OUT = bin\KAVDOS.EXE
DOS_SOURCES = src\dos\main.c src\common\kavsig.c
DOS_HEADERS = include\kavdos.h include\kavsig.h
WIN_ICON = RES\KAVWIN.ICO
AUTO_ICON = RES\KAVAUTO.ICO

all: $(OUT) $(AUTO_OUT) $(DOS_OUT)

$(WIN_ICON): tools\make_icons.py
	$(PYTHON) tools\make_icons.py

$(AUTO_ICON): tools\make_icons.py
	$(PYTHON) tools\make_icons.py

$(WIN_RES): KAVWIN.RC $(WIN_ICON) include\kavres.h
	@if not exist bin mkdir bin
	$(WRC) -q -r -bt=nt -fo=$(WIN_RES) KAVWIN.RC

$(AUTO_RES): KAVAUTO.RC $(AUTO_ICON) include\kavres.h
	@if not exist bin mkdir bin
	$(WRC) -q -r -bt=nt -fo=$(AUTO_RES) KAVAUTO.RC

$(OUT): $(SOURCES) include\kav.h include\kavsig.h include\kavres.h $(WIN_RES)
	@if not exist bin mkdir bin
	$(CC) $(CFLAGS) $(SOURCES) -fe=$(OUT) $(LFLAGS) $(WIN_LIB_PATH) $(LIBS)
	$(WRC) -q $(WIN_RES)

$(AUTO_OUT): $(AUTO_SOURCES) include\kav.h include\kavsig.h include\kavres.h $(AUTO_RES)
	@if not exist bin mkdir bin
	$(CC) $(CFLAGS) $(AUTO_SOURCES) -fe=$(AUTO_OUT) $(LFLAGS) $(WIN_LIB_PATH) shell32.lib
	$(WRC) -q $(AUTO_RES)

auto: $(AUTO_OUT)

dos: $(DOS_OUT)

$(DOS_OUT): $(DOS_SOURCES) $(DOS_HEADERS)
	@if not exist bin mkdir bin
	$(DOS_CC) $(DOS_CFLAGS) $(DOS_SOURCES) $(DOS_LIB_PATH) -fe=$(DOS_OUT)

clean:
	@if exist $(OUT) del $(OUT)
	@if exist $(AUTO_OUT) del $(AUTO_OUT)
	@if exist $(WIN_RES) del $(WIN_RES)
	@if exist $(AUTO_RES) del $(AUTO_RES)
	@if exist $(DOS_OUT) del $(DOS_OUT)

dos-clean:
	@if exist $(DOS_OUT) del $(DOS_OUT)