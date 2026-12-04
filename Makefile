<<<<<<< HEAD
CC = wcl386
CFLAGS = -q -bt=nt -bw -mf -4 -os -s -I=include
LFLAGS = -l=nt_win
LIBS = comctl32.lib comdlg32.lib shell32.lib ole32.lib
OUT = bin\kavscan.exe
SOURCES = src\main.c src\engine.c src\clamav_db.c src\md5.c src\ui\main_window.c

all: $(OUT)

$(OUT): $(SOURCES) include\kav.h
	@if not exist bin mkdir bin
	$(CC) $(CFLAGS) $(SOURCES) -fe=$(OUT) $(LFLAGS) $(LIBS)

clean:
	@if exist $(OUT) del $(OUT)

=======
CC = wcl386
CFLAGS = -q -bt=nt -bw -mf -4 -os -s -I=include
LFLAGS = -l=nt_win
LIBS = comctl32.lib comdlg32.lib shell32.lib ole32.lib
OUT = bin\kavscan.exe
SOURCES = src\main.c src\engine.c src\clamav_db.c src\md5.c src\ui\main_window.c

all: $(OUT)

$(OUT): $(SOURCES) include\kav.h
	@if not exist bin mkdir bin
	$(CC) $(CFLAGS) $(SOURCES) -fe=$(OUT) $(LFLAGS) $(LIBS)

clean:
	@if exist $(OUT) del $(OUT)

>>>>>>> b4b3f4533b0aec8194db6d59c48f8b94134c7ab6
