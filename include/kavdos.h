#ifndef KAVDOS_H
#define KAVDOS_H

#include "kavsig.h"

#define KAV_DOS_PATH_SIZE 128
#define KAV_DOS_LINE_SIZE 161
#define KAV_DOS_DATABASE_BUFFER_SIZE 4096U
#define KAV_DOS_SCAN_BUFFER_SIZE 16384U
#define KAV_DOS_MAX_SIGNATURES 256U
#define KAV_DOS_MAX_DEPTH 16

typedef struct KavDosScanState {
    const char *database_name;
    unsigned long files_checked;
    unsigned long findings;
    int cancelled;
    int failed;
} KavDosScanState;

#endif
