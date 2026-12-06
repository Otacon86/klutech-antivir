#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "kav.h"

#ifndef FILE_ATTRIBUTE_REPARSE_POINT
#define FILE_ATTRIBUTE_REPARSE_POINT 0x00000400UL
#endif

typedef struct KavTreeScanContext {
    const char *database_name;
    const KavSignature *signatures;
    unsigned long signature_count;
    KavScanProgressCallback callback;
    void *callback_context;
    KavScanFindingCallback finding_callback;
    void *finding_context;
    unsigned long total_files;
    unsigned long files_checked;
    unsigned long files_skipped;
    unsigned long findings;
    int had_errors;
} KavTreeScanContext;

static int append_path(char output[MAX_PATH], const char *parent,
                       const char *name)
{
    size_t parent_length;
    size_t name_length;
    size_t separator_length;

    parent_length = strlen(parent);
    name_length = strlen(name);
    separator_length = 0;
    if (parent_length > 0 &&
        parent[parent_length - 1] != '\\' &&
        parent[parent_length - 1] != '/') {
        separator_length = 1;
    }
    if (parent_length + separator_length + name_length >= MAX_PATH) {
        return 0;
    }
    memcpy(output, parent, parent_length);
    if (separator_length != 0) {
        output[parent_length++] = '\\';
    }
    memcpy(output + parent_length, name, name_length + 1);
    return 1;
}

static void copy_signature_name(char *destination, unsigned int capacity,
                                const char *name)
{
    unsigned int length;

    if (destination == NULL || capacity == 0) {
        return;
    }
    length = 0;
    while (length + 1U < capacity && name[length] != '\0') {
        destination[length] = name[length];
        ++length;
    }
    destination[length] = '\0';
}

static int parse_database_date(const char *line, char date[11])
{
    static const unsigned char month_days[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    const char *value;
    unsigned int index;
    unsigned int year;
    unsigned int month;
    unsigned int day;
    unsigned int maximum_day;

    if (strncmp(line, "# DATE=", 7) != 0) {
        return 0;
    }
    value = line + 7;
    if (strlen(value) != 10 || value[4] != '-' || value[7] != '-') {
        return -1;
    }
    for (index = 0; index < 10; ++index) {
        if (index != 4 && index != 7 &&
            (value[index] < '0' || value[index] > '9')) {
            return -1;
        }
    }
    year = (unsigned int)(value[0] - '0') * 1000U +
           (unsigned int)(value[1] - '0') * 100U +
           (unsigned int)(value[2] - '0') * 10U +
           (unsigned int)(value[3] - '0');
    month = (unsigned int)(value[5] - '0') * 10U +
            (unsigned int)(value[6] - '0');
    day = (unsigned int)(value[8] - '0') * 10U +
          (unsigned int)(value[9] - '0');
    if (year == 0 || month < 1U || month > 12U) {
        return -1;
    }
    maximum_day = month_days[month - 1U];
    if (month == 2U &&
        (year % 400U == 0U || (year % 4U == 0U && year % 100U != 0U))) {
        maximum_day = 29U;
    }
    if (day < 1U || day > maximum_day) {
        return -1;
    }
    memcpy(date, value, 10);
    date[10] = '\0';
    return 1;
}

static void keep_latest_date(char destination[11], const char source[11])
{
    if (source[0] != '\0' &&
        (destination[0] == '\0' || strcmp(source, destination) > 0)) {
        memcpy(destination, source, 11);
    }
}

static void file_modified_date(const char *path, char date[11])
{
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    SYSTEMTIME modified;

    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &attributes) ||
        !FileTimeToSystemTime(&attributes.ftLastWriteTime, &modified)) {
        return;
    }
    wsprintfA(date, "%04u-%02u-%02u", (unsigned int)modified.wYear,
              (unsigned int)modified.wMonth, (unsigned int)modified.wDay);
}

static int append_loaded_signature(KavSignature **signatures,
                                   unsigned long *count,
                                   unsigned long *capacity,
                                   const KavSignature *signature)
{
    KavSignature *resized;
    unsigned long new_capacity;

    if (*count == *capacity) {
        new_capacity = *capacity == 0 ? 32UL : *capacity * 2UL;
        if (new_capacity < *capacity ||
            new_capacity > (unsigned long)(0xffffffffUL /
                                            sizeof(**signatures))) {
            return 0;
        }
        resized = (KavSignature *)realloc(*signatures,
                    (size_t)new_capacity * sizeof(**signatures));
        if (resized == NULL) {
            return 0;
        }
        *signatures = resized;
        *capacity = new_capacity;
    }
    (*signatures)[(*count)++] = *signature;
    return 1;
}

static int load_signature_file(const char *database_name,
                               KavSignature **signatures,
                               unsigned long *count,
                               unsigned long *capacity,
                               char database_date[11],
                               char fallback_date[11])
{
    FILE *database;
    char line[KAV_LINE_SIZE];
    char modified_date[11];
    KavSignature signature;
    unsigned long line_number;
    size_t length;
    int parsed;

    database = fopen(database_name, "r");
    if (database == NULL) {
        fprintf(stderr, "%s: cannot open signature database\n",
                database_name);
        return 0;
    }
    modified_date[0] = '\0';
    file_modified_date(database_name, modified_date);
    keep_latest_date(fallback_date, modified_date);
    line_number = 0;
    while (fgets(line, sizeof(line), database) != NULL) {
        ++line_number;
        length = strlen(line);
        if (length == sizeof(line) - 1U && line[length - 1U] != '\n') {
            fprintf(stderr, "%s:%lu: overlong database line\n",
                    database_name, line_number);
            fclose(database);
            return 0;
        }
        if (length > 0 && line[length - 1U] == '\n') {
            line[--length] = '\0';
        }
        if (length > 0 && line[length - 1U] == '\r') {
            line[--length] = '\0';
        }
        if (line[0] == '#') {
            char comment_date[11];

            parsed = parse_database_date(line, comment_date);
            if (parsed < 0) {
                fprintf(stderr, "%s:%lu: invalid database date\n",
                        database_name, line_number);
                fclose(database);
                return 0;
            }
            if (parsed > 0) {
                keep_latest_date(database_date, comment_date);
            }
            continue;
        }
        parsed = kav_parse_signature(line, &signature);
        if (parsed < 0) {
            fprintf(stderr, "%s:%lu: invalid signature line\n",
                    database_name, line_number);
            fclose(database);
            return 0;
        }
        if (parsed > 0 &&
            !append_loaded_signature(signatures, count, capacity,
                                     &signature)) {
            fprintf(stderr, "Not enough memory to load signatures\n");
            fclose(database);
            return 0;
        }
    }
    if (ferror(database)) {
        fprintf(stderr, "%s: error reading signature database\n",
                database_name);
        fclose(database);
        return 0;
    }
    fclose(database);
    return 1;
}

int kav_load_signature_file(const char *database_name,
                            KavSignature **signatures,
                            unsigned long *signature_count,
                            char database_date[11])
{
    unsigned long capacity;
    char fallback_date[11];

    if (database_name == NULL || signatures == NULL ||
        signature_count == NULL || database_date == NULL) {
        return KAV_SCAN_ERROR;
    }
    *signatures = NULL;
    *signature_count = 0;
    memset(database_date, 0, 11);
    memset(fallback_date, 0, sizeof(fallback_date));
    capacity = 0;
    if (!load_signature_file(database_name, signatures, signature_count,
                             &capacity, database_date, fallback_date) ||
        *signature_count == 0) {
        if (*signature_count == 0) {
            fprintf(stderr, "%s: database contains no signatures\n",
                    database_name);
        }
        free(*signatures);
        *signatures = NULL;
        *signature_count = 0;
        return KAV_SCAN_ERROR;
    }
    if (database_date[0] == '\0') {
        memcpy(database_date, fallback_date, 11);
    }
    return KAV_SCAN_OK;
}

static int find_database_file(const char *directory, const char *name,
                              char output[MAX_PATH])
{
    DWORD attributes;

    if (!append_path(output, directory, name)) {
        return 0;
    }
    attributes = GetFileAttributesA(output);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static int find_default_signature_file(char output[MAX_PATH])
{
    char candidates[3][MAX_PATH];
    char executable[MAX_PATH];
    char application_directory[MAX_PATH];
    char *separator;
    DWORD length;
    unsigned int candidate_count;
    unsigned int index;

    candidate_count = 1;
    lstrcpynA(candidates[0], "VIRENDB", MAX_PATH);
    length = GetModuleFileNameA(NULL, executable, MAX_PATH);
    if (length != 0 && length < MAX_PATH) {
        executable[length] = '\0';
        separator = strrchr(executable, '\\');
        if (separator != NULL) {
            if (separator == executable + 2 && executable[1] == ':') {
                separator[1] = '\0';
            } else {
                *separator = '\0';
            }
            lstrcpynA(application_directory, executable, MAX_PATH);
            if (append_path(candidates[candidate_count],
                            application_directory, "VIRENDB")) {
                ++candidate_count;
            }
            separator = strrchr(application_directory, '\\');
            if (separator != NULL) {
                if (separator == application_directory + 2 &&
                    application_directory[1] == ':') {
                    separator[1] = '\0';
                } else {
                    *separator = '\0';
                }
                if (candidate_count < 3 &&
                    append_path(candidates[candidate_count],
                                application_directory, "VIRENDB")) {
                    ++candidate_count;
                }
            }
        }
    }
    for (index = 0; index < candidate_count; ++index) {
        if (find_database_file(candidates[index], "KAVWMINI.DAT", output) ||
            find_database_file(candidates[index], "KAVDOS.DAT", output)) {
            return 1;
        }
    }
    return 0;
}

int kav_load_default_signatures(KavSignature **signatures,
                                unsigned long *signature_count,
                                char database_date[11])
{
    char database_name[MAX_PATH];

    if (signatures == NULL || signature_count == NULL ||
        database_date == NULL) {
        return KAV_SCAN_ERROR;
    }
    if (!find_default_signature_file(database_name)) {
        fprintf(stderr, "VIRENDB: KAVWMINI.DAT or KAVDOS.DAT not found\n");
        return KAV_SCAN_ERROR;
    }
    return kav_load_signature_file(database_name, signatures,
                                   signature_count, database_date);
}

void kav_free_signatures(KavSignature *signatures)
{
    free(signatures);
}

static int scan_file_signatures(const char *file_name,
                                const KavSignature *signatures,
                                unsigned long signature_count,
                                int *match_count,
                                char *signature_name,
                                unsigned int signature_name_size,
                                KavScanProgressCallback callback,
                                void *context)
{
    HANDLE file;
    unsigned char buffer[KAV_IO_SIZE];
    unsigned int prefix[KAV_SIGNATURE_SIZE];
    unsigned int matched;
    unsigned long index;
    DWORD count;
    DWORD error;
    int found;

    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    for (index = 0; index < signature_count; ++index) {
        SetLastError(NO_ERROR);
        file = CreateFileA(file_name, GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == INVALID_HANDLE_VALUE) {
            error = GetLastError();
            fprintf(stderr, "%s: CreateFileA failed (error %lu)\n",
                    file_name, (unsigned long)error);
            SetLastError(error);
            return KAV_SCAN_ERROR;
        }
        kav_build_prefix(&signatures[index], prefix);
        matched = 0;
        for (;;) {
            if (callback != NULL &&
                callback("Scanne Signaturen...", file_name, 0, 0, 0,
                         (unsigned long)*match_count, context) != 0) {
                CloseHandle(file);
                return KAV_SCAN_CANCELLED;
            }
            if (!ReadFile(file, buffer, sizeof(buffer), &count, NULL)) {
                error = GetLastError();
                fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                        file_name, (unsigned long)error);
                CloseHandle(file);
                SetLastError(error);
                return KAV_SCAN_ERROR;
            }
            found = kav_match_chunk(&signatures[index], prefix, &matched,
                                    buffer, (unsigned int)count);
            if (found) {
                if (*match_count == 0 && signature_name != NULL &&
                    signature_name_size != 0) {
                    copy_signature_name(signature_name, signature_name_size,
                                        signatures[index].name);
                }
                ++(*match_count);
                break;
            }
            if (count == 0) {
                break;
            }
        }
        CloseHandle(file);
    }
    return KAV_SCAN_OK;
}

int kav_scan_signature_file(const char *file_name,
                            const KavSignature *signatures,
                            unsigned long signature_count,
                            int *match_count, char *signature_name,
                            unsigned int signature_name_size)
{
    if (file_name == NULL || signatures == NULL || signature_count == 0 ||
        match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    SetLastError(NO_ERROR);
    return scan_file_signatures(file_name, signatures, signature_count,
                                match_count, signature_name,
                                signature_name_size, NULL, NULL);
}

static int tree_progress(KavTreeScanContext *context, int counting,
                         const char *path)
{
    unsigned long current;
    unsigned long total;
    const char *status;

    if (context->callback == NULL) {
        return KAV_SCAN_OK;
    }
    if (counting) {
        current = 0;
        total = 0;
        status = "Zaehle Dateien...";
    } else {
        current = context->files_checked;
        total = context->total_files;
        status = "Scanne Dateien...";
    }
    if (context->callback(status, path, current, total,
                          context->files_checked, context->findings,
                          context->callback_context) != 0) {
        return KAV_SCAN_CANCELLED;
    }
    return KAV_SCAN_OK;
}

static int tree_file_progress(const char *status, const char *file_name,
                              unsigned long current, unsigned long total,
                              unsigned long files_checked,
                              unsigned long matches,
                              void *opaque_context)
{
    KavTreeScanContext *context;

    (void)current;
    (void)total;
    (void)files_checked;
    (void)matches;
    context = (KavTreeScanContext *)opaque_context;
    if (context->callback == NULL) {
        return 0;
    }
    return context->callback(status, file_name, context->files_checked,
                             context->total_files, context->files_checked,
                             context->findings,
                             context->callback_context);
}

static int scan_directory_tree(KavTreeScanContext *context,
                               const char *directory, int counting)
{
    char search_path[MAX_PATH];
    char child_path[MAX_PATH];
    WIN32_FIND_DATAA find_data;
    HANDLE search;
    DWORD find_error;
    int result;

    if (tree_progress(context, counting, directory) == KAV_SCAN_CANCELLED) {
        return KAV_SCAN_CANCELLED;
    }
    if (!append_path(search_path, directory, "*.*")) {
        context->had_errors = 1;
        return KAV_SCAN_OK;
    }
    search = FindFirstFileA(search_path, &find_data);
    if (search == INVALID_HANDLE_VALUE) {
        find_error = GetLastError();
        if (find_error != ERROR_FILE_NOT_FOUND &&
            find_error != ERROR_NO_MORE_FILES) {
            context->had_errors = 1;
        }
        return KAV_SCAN_OK;
    }

    result = KAV_SCAN_OK;
    for (;;) {
        if (tree_progress(context, counting, find_data.cFileName) ==
            KAV_SCAN_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (strcmp(find_data.cFileName, ".") != 0 &&
            strcmp(find_data.cFileName, "..") != 0 &&
            (find_data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0) {
            if (!append_path(child_path, directory, find_data.cFileName)) {
                context->had_errors = 1;
                if (!counting &&
                    (find_data.dwFileAttributes &
                     FILE_ATTRIBUTE_DIRECTORY) == 0 &&
                    context->files_skipped != 0xffffffffUL) {
                    ++context->files_skipped;
                }
            } else if ((find_data.dwFileAttributes &
                        FILE_ATTRIBUTE_DIRECTORY) != 0) {
                result = scan_directory_tree(context, child_path, counting);
                if (result == KAV_SCAN_CANCELLED) {
                    break;
                }
            } else if (counting) {
                if (context->total_files == 0xffffffffUL) {
                    context->had_errors = 1;
                } else {
                    ++context->total_files;
                }
            } else {
                int file_matches;
                int file_result;
                char signature_name[KAV_MATCH_NAME_SIZE];

                file_matches = 0;
                signature_name[0] = '\0';
                if (context->signatures != NULL) {
                    file_result = scan_file_signatures(
                        child_path, context->signatures,
                        context->signature_count, &file_matches,
                        signature_name, sizeof(signature_name),
                        tree_file_progress, context);
                } else {
                    file_result = kav_scan_file_with_name(
                        child_path, context->database_name, &file_matches,
                        signature_name, sizeof(signature_name),
                        tree_file_progress, context);
                }
                if (file_result == KAV_SCAN_CANCELLED) {
                    result = KAV_SCAN_CANCELLED;
                    break;
                }
                if (context->findings <=
                    0xffffffffUL - (unsigned long)file_matches) {
                    context->findings += (unsigned long)file_matches;
                } else {
                    context->findings = 0xffffffffUL;
                    context->had_errors = 1;
                }
                if (file_matches > 0 &&
                    context->finding_callback != NULL) {
                    context->finding_callback(child_path, signature_name,
                                              context->finding_context);
                }
                if (file_result != KAV_SCAN_OK) {
                    context->had_errors = 1;
                    if (context->files_skipped != 0xffffffffUL) {
                        ++context->files_skipped;
                    }
                } else if (context->files_checked != 0xffffffffUL) {
                    ++context->files_checked;
                } else {
                    context->had_errors = 1;
                }
            }
            if (result == KAV_SCAN_ERROR) {
                context->had_errors = 1;
                result = KAV_SCAN_OK;
            }
        }
        if (!FindNextFileA(search, &find_data)) {
            find_error = GetLastError();
            if (find_error != ERROR_NO_MORE_FILES) {
                context->had_errors = 1;
            }
            break;
        }
    }
    FindClose(search);
    return result;
}

static int has_extension(const char *name, const char *extension)
{
    const char *dot;
    const char *left;
    const char *right;

    dot = strrchr(name, '.');
    if (dot == NULL) {
        return 0;
    }
    left = dot;
    right = extension;
    while (*left != '\0' && *right != '\0') {
        char a;
        char b;

        a = *left;
        b = *right;
        if (a >= 'A' && a <= 'Z') {
            a = (char)(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = (char)(b - 'A' + 'a');
        }
        if (a != b) {
            return 0;
        }
        ++left;
        ++right;
    }
    return (*left == '\0' && *right == '\0');
}

static int scan_database_files(const char *file_name,
                               const char *database_directory,
                               const char *pattern, int is_hdb,
                               unsigned long *database_count,
                               int *match_count,
                               char *signature_name,
                               unsigned int signature_name_size,
                               KavScanProgressCallback callback,
                               void *context)
{
    char search_path[MAX_PATH];
    char database_path[MAX_PATH];
    char file_signature_name[KAV_MATCH_NAME_SIZE];
    WIN32_FIND_DATAA find_data;
    HANDLE search;
    DWORD find_error;
    DWORD scan_error;
    int file_matches;
    int result;

    if (!append_path(search_path, database_directory, pattern)) {
        fprintf(stderr, "%s: database search path is too long\n",
                database_directory);
        return KAV_SCAN_ERROR;
    }
    search = FindFirstFileA(search_path, &find_data);
    if (search == INVALID_HANDLE_VALUE) {
        find_error = GetLastError();
        if (find_error == ERROR_FILE_NOT_FOUND ||
            find_error == ERROR_NO_MORE_FILES) {
            return KAV_SCAN_OK;
        }
        fprintf(stderr, "%s: database enumeration failed (error %lu)\n",
                search_path, (unsigned long)find_error);
        SetLastError(find_error);
        return KAV_SCAN_ERROR;
    }

    result = KAV_SCAN_OK;
    scan_error = NO_ERROR;
    for (;;) {
        if ((find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
            (find_data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0) {
            if (!append_path(database_path, database_directory,
                             find_data.cFileName)) {
                fprintf(stderr, "%s: database path is too long\n",
                        database_directory);
                scan_error = NO_ERROR;
                result = KAV_SCAN_ERROR;
                break;
            }
            file_matches = 0;
            file_signature_name[0] = '\0';
            if (is_hdb) {
                result = kav_scan_hdb_named(
                    file_name, database_path, &file_matches,
                    file_signature_name, sizeof(file_signature_name),
                    callback, context);
            } else {
                result = kav_scan_ndb_named(
                    file_name, database_path, &file_matches,
                    file_signature_name, sizeof(file_signature_name),
                    callback, context);
            }
            if (result != KAV_SCAN_OK) {
                scan_error = GetLastError();
                break;
            }
            if (*match_count == 0 && file_matches != 0 &&
                signature_name != NULL && signature_name_size != 0) {
                copy_signature_name(signature_name, signature_name_size,
                                    file_signature_name);
            }
            if (*match_count > INT_MAX - file_matches) {
                *match_count = INT_MAX;
            } else {
                *match_count += file_matches;
            }
            if (*database_count < 0xffffffffUL) {
                ++(*database_count);
            }
        }
        if (!FindNextFileA(search, &find_data)) {
            find_error = GetLastError();
            if (find_error != ERROR_NO_MORE_FILES) {
                fprintf(stderr,
                        "%s: database enumeration failed (error %lu)\n",
                        search_path, (unsigned long)find_error);
                scan_error = find_error;
                result = KAV_SCAN_ERROR;
            }
            break;
        }
    }
    FindClose(search);
    if (result != KAV_SCAN_OK) {
        SetLastError(scan_error);
    }
    return result;
}

static int scan_clamav_database_directory(
    const char *file_name, const char *database_directory, int *match_count,
    char *signature_name, unsigned int signature_name_size,
    KavScanProgressCallback callback, void *context)
{
    unsigned long database_count;
    int result;

    database_count = 0;
    *match_count = 0;
    result = scan_database_files(file_name, database_directory, "*.hdb", 1,
                                 &database_count, match_count, signature_name,
                                 signature_name_size, callback, context);
    if (result != KAV_SCAN_OK) {
        return result;
    }
    result = scan_database_files(file_name, database_directory, "*.ndb", 0,
                                 &database_count, match_count, signature_name,
                                 signature_name_size, callback, context);
    if (result != KAV_SCAN_OK) {
        return result;
    }
    if (database_count == 0) {
        fprintf(stderr, "%s: no HDB or NDB files found\n",
                database_directory);
        return KAV_SCAN_ERROR;
    }
    return KAV_SCAN_OK;
}

int kav_scan_file(const char *file_name, const char *database_name,
                  int *match_count, KavScanProgressCallback callback,
                  void *context)
{
    return kav_scan_file_with_name(file_name, database_name, match_count,
                                   NULL, 0, callback, context);
}

int kav_scan_file_with_name(const char *file_name, const char *database_name,
                            int *match_count, char *signature_name,
                            unsigned int signature_name_size,
                            KavScanProgressCallback callback, void *context)
{
    DWORD attributes;

    if (database_name == NULL || file_name == NULL || match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    SetLastError(NO_ERROR);
    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    if (callback != NULL &&
        callback("Scanne Dateien...", file_name, 0, 0, 0, 0,
                 context) != 0) {
        return KAV_SCAN_CANCELLED;
    }
    attributes = GetFileAttributesA(database_name);
    if (attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        return scan_clamav_database_directory(file_name, database_name,
                                             match_count, signature_name,
                                             signature_name_size, callback,
                                             context);
    }
    if (has_extension(database_name, ".hdb")) {
        return kav_scan_hdb_named(file_name, database_name, match_count,
                                  signature_name, signature_name_size,
                                  callback, context);
    }
    if (has_extension(database_name, ".ndb")) {
        return kav_scan_ndb_named(file_name, database_name, match_count,
                                  signature_name, signature_name_size,
                                  callback, context);
    }

    fprintf(stderr, "%s: unsupported database extension (expected .hdb/.ndb)\n",
            database_name);
    return KAV_SCAN_ERROR;
}

static int scan_directory_common(const char *root_path,
                                 const char *database_name,
                                 const KavSignature *signatures,
                                 unsigned long signature_count,
                                 unsigned long *files_checked,
                                 unsigned long *match_count,
                                 unsigned long *files_skipped,
                                 KavScanProgressCallback callback,
                                 void *callback_context,
                                 KavScanFindingCallback finding_callback,
                                 void *finding_context)
{
    KavTreeScanContext context;
    DWORD attributes;
    DWORD database_attributes;
    int result;

    if (files_checked == NULL || match_count == NULL || root_path == NULL) {
        return KAV_SCAN_ERROR;
    }
    *files_checked = 0;
    *match_count = 0;
    if (files_skipped != NULL) {
        *files_skipped = 0;
    }
    if (signatures == NULL) {
        if (database_name == NULL) {
            return KAV_SCAN_ERROR;
        }
        if (!has_extension(database_name, ".hdb") &&
            !has_extension(database_name, ".ndb")) {
            database_attributes = GetFileAttributesA(database_name);
            if (database_attributes == INVALID_FILE_ATTRIBUTES ||
                (database_attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                return KAV_SCAN_ERROR;
            }
        }
    } else if (signature_count == 0) {
        return KAV_SCAN_ERROR;
    }
    attributes = GetFileAttributesA(root_path);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        return KAV_SCAN_ERROR;
    }

    context.database_name = database_name;
    context.signatures = signatures;
    context.signature_count = signature_count;
    context.callback = callback;
    context.callback_context = callback_context;
    context.finding_callback = finding_callback;
    context.finding_context = finding_context;
    context.total_files = 0;
    context.files_checked = 0;
    context.files_skipped = 0;
    context.findings = 0;
    context.had_errors = 0;

    result = scan_directory_tree(&context, root_path, 1);
    if (result == KAV_SCAN_OK) {
        result = scan_directory_tree(&context, root_path, 0);
    }
    *files_checked = context.files_checked;
    *match_count = context.findings;
    if (files_skipped != NULL) {
        *files_skipped = context.files_skipped;
    }
    if (result != KAV_SCAN_OK) {
        return result;
    }
    return context.had_errors ? KAV_SCAN_ERROR : KAV_SCAN_OK;
}

int kav_scan_directory(const char *root_path, const char *database_name,
                       unsigned long *files_checked,
                       unsigned long *match_count,
                       KavScanProgressCallback callback, void *callback_context)
{
    return scan_directory_common(root_path, database_name, NULL, 0,
                                 files_checked, match_count, NULL, callback,
                                 callback_context, NULL, NULL);
}

int kav_scan_directory_ex(const char *root_path, const char *database_name,
                          unsigned long *files_checked,
                          unsigned long *match_count,
                          unsigned long *files_skipped,
                          KavScanProgressCallback callback,
                          void *callback_context,
                          KavScanFindingCallback finding_callback,
                          void *finding_context)
{
    return scan_directory_common(root_path, database_name, NULL, 0,
                                 files_checked, match_count, files_skipped,
                                 callback, callback_context, finding_callback,
                                 finding_context);
}

int kav_scan_signature_directory(const char *root_path,
                                 const KavSignature *signatures,
                                 unsigned long signature_count,
                                 unsigned long *files_checked,
                                 unsigned long *match_count,
                                 KavScanProgressCallback callback,
                                 void *callback_context)
{
    return scan_directory_common(root_path, NULL, signatures,
                                 signature_count, files_checked, match_count,
                                 NULL, callback, callback_context, NULL, NULL);
}

int kav_scan_signature_directory_ex(
    const char *root_path, const KavSignature *signatures,
    unsigned long signature_count, unsigned long *files_checked,
    unsigned long *match_count, unsigned long *files_skipped,
    KavScanProgressCallback callback, void *callback_context,
    KavScanFindingCallback finding_callback, void *finding_context)
{
    return scan_directory_common(root_path, NULL, signatures,
                                 signature_count, files_checked, match_count,
                                 files_skipped, callback, callback_context,
                                 finding_callback, finding_context);
}
