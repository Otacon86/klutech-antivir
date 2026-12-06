#ifndef KAV_H
#define KAV_H

#include <windows.h>
#include "kavsig.h"

#define KAV_APP_NAME "KLUTECH ANTIVIR"
#define KAV_AUTHOR "Otacon86"

#define KAV_DATABASE_DIR "VIRENDB"

#define KAV_LINE_SIZE 4096
#define KAV_IO_SIZE 4096
#define KAV_MATCH_NAME_SIZE 128

#define KAV_SCAN_OK 0
#define KAV_SCAN_CANCELLED 1
#define KAV_SCAN_ERROR (-1)

typedef int (*KavScanProgressCallback)(const char *status,
                                       const char *file_name,
                                       unsigned long current,
                                       unsigned long total,
                                       unsigned long files_checked,
                                       unsigned long matches,
                                       void *context);
typedef void (*KavScanFindingCallback)(const char *file_name,
                                       const char *signature_name,
                                       void *context);

typedef struct KavMd5Context {
    unsigned long state[4];
    unsigned long count[2];
    unsigned char buffer[64];
} KavMd5Context;

void kav_md5_init(KavMd5Context *context);
void kav_md5_update(KavMd5Context *context, const unsigned char *data,
                    unsigned int length);
void kav_md5_final(unsigned char digest[16], KavMd5Context *context);

int kav_scan_file(const char *file_name, const char *database_name,
                  int *match_count, KavScanProgressCallback callback,
                  void *context);
int kav_scan_file_with_name(const char *file_name, const char *database_name,
                            int *match_count, char *signature_name,
                            unsigned int signature_name_size,
                            KavScanProgressCallback callback, void *context);
int kav_scan_signature_file(const char *file_name,
                            const KavSignature *signatures,
                            unsigned long signature_count,
                            int *match_count, char *signature_name,
                            unsigned int signature_name_size);
int kav_scan_directory(const char *root_path, const char *database_name,
                       unsigned long *files_checked,
                       unsigned long *match_count,
                       KavScanProgressCallback callback, void *context);
int kav_scan_directory_ex(const char *root_path, const char *database_name,
                          unsigned long *files_checked,
                          unsigned long *match_count,
                          unsigned long *files_skipped,
                          KavScanProgressCallback callback,
                          void *callback_context,
                          KavScanFindingCallback finding_callback,
                          void *finding_context);
int kav_scan_signature_directory(const char *root_path,
                                 const KavSignature *signatures,
                                 unsigned long signature_count,
                                 unsigned long *files_checked,
                                 unsigned long *match_count,
                                 KavScanProgressCallback callback,
                                 void *context);
int kav_scan_signature_directory_ex(
    const char *root_path, const KavSignature *signatures,
    unsigned long signature_count, unsigned long *files_checked,
    unsigned long *match_count, unsigned long *files_skipped,
    KavScanProgressCallback callback, void *callback_context,
    KavScanFindingCallback finding_callback, void *finding_context);
int kav_load_signature_file(const char *database_name,
                            KavSignature **signatures,
                            unsigned long *signature_count,
                            char database_date[11]);
int kav_load_default_signatures(KavSignature **signatures,
                                unsigned long *signature_count,
                                char database_date[11]);
void kav_set_database_error(const char *path, const char *operation,
                            DWORD error);
const char *kav_get_database_error(void);
void kav_clear_database_error(void);
void kav_free_signatures(KavSignature *signatures);
int kav_scan_hdb(const char *file_name, const char *database_name,
                 int *match_count, KavScanProgressCallback callback,
                 void *context);
int kav_scan_hdb_named(const char *file_name, const char *database_name,
                       int *match_count, char *signature_name,
                       unsigned int signature_name_size,
                       KavScanProgressCallback callback, void *context);
int kav_scan_ndb(const char *file_name, const char *database_name,
                 int *match_count, KavScanProgressCallback callback,
                 void *context);
int kav_scan_ndb_named(const char *file_name, const char *database_name,
                       int *match_count, char *signature_name,
                       unsigned int signature_name_size,
                       KavScanProgressCallback callback, void *context);
int kav_count_clamav_signatures(const char *database_directory,
                                unsigned long *signature_count,
                                KavScanProgressCallback callback,
                                void *context);
void kav_free_clamav_cache(void);
int kav_ui_run(HINSTANCE instance, int show_command,
               const char *database_name);

#endif
