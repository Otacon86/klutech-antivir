CC = wcl386
CFLAGS = -q -bt=nt -bw -mf -4 -os -s -I=include
LFLAGS = -l=nt_win
<<<<<<< HEAD
LIBS = comctl32.lib shell32.lib ole32.lib
OUT = bin\KAVWIN.exe
SOURCES = src\main.c src\engine.c src\clamav_db.c src\md5.c src\common\kavsig.c src\ui\main_window.c
DOS_CC = wcl
DOS_CFLAGS = -q -bt=dos -ml -3 -os -s -I=include
DOS_OUT = bin\KAVDOS.EXE
DOS_SOURCES = src\dos\main.c src\common\kavsig.c
DOS_HEADERS = include\kavdos.h include\kavsig.h
=======
LIBS = comctl32.lib comdlg32.lib shell32.lib ole32.lib
OUT = bin\KAVWIN.exe
SOURCES = src\main.c src\engine.c src\clamav_db.c src\md5.c src\common\kavsig.c src\ui\main_window.c
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)

all: $(OUT)

$(OUT): $(SOURCES) include\kav.h include\kavsig.h
	@if not exist bin mkdir bin
	$(CC) $(CFLAGS) $(SOURCES) -fe=$(OUT) $(LFLAGS) $(LIBS)

dos: $(DOS_OUT)

$(DOS_OUT): $(DOS_SOURCES) $(DOS_HEADERS)
	@if not exist bin mkdir bin
	$(DOS_CC) $(DOS_CFLAGS) $(DOS_SOURCES) -fe=$(DOS_OUT)

clean:
	@if exist $(OUT) del $(OUT)

dos-clean:
	@if exist $(DOS_OUT) del $(DOS_OUT)