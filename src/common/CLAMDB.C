#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "kav.h"

#define KAV_READ_ERROR (-1)
#define KAV_READ_CANCELLED (-2)
#define KAV_READ_NO_MEMORY (-3)
#define KAV_READ_TOO_LONG (-4)
#define KAV_MAX_DATABASE_LINE 65536UL
#define KAV_NDB_PAIR_BUCKETS 65536UL
#define KAV_NDB_BYTE_BUCKETS 256UL
#define KAV_NDB_ENTRY_BLOCK 4096UL
#define KAV_NDB_BUFFER_BLOCK 65536UL

typedef struct KavNdbEntry {
    unsigned long pattern_offset;
    unsigned long name_offset;
    unsigned long next;
    unsigned long offset;
    unsigned int pattern_length;
    unsigned int seed_offset;
    unsigned short seed;
    unsigned char target_type;
    unsigned char any_offset;
    unsigned char seed_length;
} KavNdbEntry;

typedef struct KavNdbIndex {
    char path[MAX_PATH];
    KavNdbEntry *entries;
    unsigned long entry_count;
    unsigned long entry_capacity;
    unsigned char *pattern_data;
    unsigned long pattern_used;
    unsigned long pattern_capacity;
    char *name_data;
    unsigned long name_used;
    unsigned long name_capacity;
    unsigned long *pair_heads;
    unsigned long *byte_heads;
    unsigned long no_seed_head;
    unsigned int max_pattern_length;
    unsigned long unsupported_rows;
    int has_pe_entries;
    int has_non_pe_entries;
    struct KavNdbIndex *next;
} KavNdbIndex;

typedef struct KavLineReader {
    HANDLE file;
    unsigned char buffer[KAV_IO_SIZE];
    DWORD position;
    DWORD available;
    unsigned long bytes_read;
    unsigned long total_size;
    unsigned long line_number;
    const char *scan_file;
    const char *progress_status;
    KavScanProgressCallback callback;
    void *context;
} KavLineReader;

static KavNdbIndex *g_ndb_indexes;

static int report_progress(KavScanProgressCallback callback, void *context,
                           const char *status, const char *file_name,
                           unsigned long current, unsigned long total,
                           unsigned long files_checked,
                           unsigned long matches)
{
    return callback != NULL &&
           callback(status, file_name, current, total, files_checked, matches,
                    context) != 0;
}

static int reader_byte(KavLineReader *reader, unsigned char *value)
{
    DWORD count;

    if (reader->position >= reader->available) {
        if (!ReadFile(reader->file, reader->buffer, KAV_IO_SIZE, &count, NULL)) {
            return KAV_READ_ERROR;
        }
        if (count == 0) {
            return 0;
        }
        reader->available = count;
        reader->position = 0;
        reader->bytes_read += count;
        if (report_progress(reader->callback, reader->context,
                            reader->progress_status == NULL
                                ? "Lade Signaturen..."
                                : reader->progress_status,
                            reader->scan_file,
                            reader->bytes_read, reader->total_size, 0, 0)) {
            return KAV_READ_CANCELLED;
        }
    }
    *value = reader->buffer[reader->position++];
    return 1;
}

static int grow_line_buffer(char **line, size_t *capacity, size_t required)
{
    char *resized;
    size_t new_capacity;

    if (required <= *capacity) {
        return 1;
    }
    new_capacity = *capacity == 0 ? 256U : *capacity;
    while (new_capacity < required) {
        if (new_capacity > ((size_t)-1) / 2U) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2U;
    }
    resized = (char *)realloc(*line, new_capacity);
    if (resized == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
    *line = resized;
    *capacity = new_capacity;
    return 1;
}

static int reader_line(KavLineReader *reader, char **line,
                       size_t *capacity)
{
    size_t length;
    int status;
    unsigned char value;

    length = 0;
    if (!grow_line_buffer(line, capacity, 2U)) {
        return KAV_READ_NO_MEMORY;
    }
    for (;;) {
        status = reader_byte(reader, &value);
        if (status < 0) {
            return status;
        }
        if (status == 0) {
            if (length == 0) {
                return 0;
            }
            break;
        }
        if (value == '\n') {
            break;
        }
        if (length >= KAV_MAX_DATABASE_LINE) {
            SetLastError(ERROR_INVALID_DATA);
            return KAV_READ_TOO_LONG;
        }
        if (length > ((size_t)-1) - 2U) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return KAV_READ_NO_MEMORY;
        }
        if (!grow_line_buffer(line, capacity, length + 2U)) {
            return KAV_READ_NO_MEMORY;
        }
        (*line)[length++] = (char)value;
    }
    if (length > 0 && (*line)[length - 1U] == '\r') {
        --length;
    }
    (*line)[length] = '\0';
    ++reader->line_number;
    return 1;
}

static HANDLE open_read(const char *path)
{
    HANDLE file;
    DWORD error;

    file = CreateFileA(path, GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        fprintf(stderr, "%s: CreateFileA failed (error %lu)\n",
                path, (unsigned long)error);
        kav_set_database_error(path, "CreateFileA failed", error);
        SetLastError(error);
    }
    return file;
}

static int handle_size(HANDLE file, const char *path, unsigned long *size)
{
    DWORD high_size;
    DWORD low_size;

    high_size = 0;
    SetLastError(NO_ERROR);
    low_size = GetFileSize(file, &high_size);
    if (low_size == INVALID_FILE_SIZE && GetLastError() != NO_ERROR) {
        DWORD error;

        error = GetLastError();
        fprintf(stderr, "%s: GetFileSize failed (error %lu)\n",
                path, (unsigned long)error);
        kav_set_database_error(path, "GetFileSize failed", error);
        return 0;
    }
    if (high_size != 0) {
        fprintf(stderr, "%s: files larger than 4 GB are unsupported\n", path);
        kav_set_database_error(path, "file exceeds the supported 4 GB size",
                               ERROR_FILE_TOO_LARGE);
        return 0;
    }
    *size = (unsigned long)low_size;
    return 1;
}

static void trim(char **text)
{
    char *end;

    while (**text == ' ' || **text == '\t') {
        ++(*text);
    }
    end = *text + strlen(*text);
    while (end > *text && (end[-1] == ' ' || end[-1] == '\t')) {
        --end;
    }
    *end = '\0';
}

static int parse_decimal(const char *text, unsigned long *value)
{
    unsigned long result;

    if (*text == '\0') {
        return 0;
    }
    result = 0;
    while (*text != '\0') {
        unsigned int digit;

        if (*text < '0' || *text > '9') {
            return 0;
        }
        digit = (unsigned int)(*text - '0');
        if (result > (0xffffffffUL - digit) / 10UL) {
            return 0;
        }
        result = result * 10UL + digit;
        ++text;
    }
    *value = result;
    return 1;
}

static int hex_value(char value)
{
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f') {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F') {
        return value - 'A' + 10;
    }
    return -1;
}

static int parse_md5(const char *text, unsigned char digest[16])
{
    int index;

    if (strlen(text) != 32) {
        return 0;
    }
    for (index = 0; index < 16; ++index) {
        int high;
        int low;

        high = hex_value(text[index * 2]);
        low = hex_value(text[index * 2 + 1]);
        if (high < 0 || low < 0) {
            return 0;
        }
        digest[index] = (unsigned char)((high << 4) | low);
    }
    return 1;
}

static int file_md5(const char *path, unsigned char digest[16],
                    unsigned long *file_size,
                    KavScanProgressCallback callback, void *callback_context)
{
    HANDLE file;
    DWORD count;
    unsigned char buffer[KAV_IO_SIZE];
    KavMd5Context md5_context;
    unsigned long bytes_read;
    int status;
    DWORD error;

    file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return KAV_SCAN_ERROR;
    }
    if (!handle_size(file, path, file_size)) {
        CloseHandle(file);
        return KAV_SCAN_ERROR;
    }
    kav_md5_init(&md5_context);
    bytes_read = 0;
    status = KAV_SCAN_OK;
    for (;;) {
        if (!ReadFile(file, buffer, KAV_IO_SIZE, &count, NULL)) {
            error = GetLastError();
            fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                    path, (unsigned long)error);
            status = KAV_SCAN_ERROR;
            break;
        }
        if (count == 0) {
            break;
        }
        kav_md5_update(&md5_context, buffer, count);
        bytes_read += count;
        if (report_progress(callback, callback_context, "Scanne Dateien...", path,
                            bytes_read, *file_size, 0, 0)) {
            status = KAV_SCAN_CANCELLED;
            break;
        }
    }
    CloseHandle(file);
    if (status != KAV_SCAN_OK) {
        if (status == KAV_SCAN_ERROR) {
            SetLastError(error);
        }
        return status;
    }
    kav_md5_final(digest, &md5_context);
    return KAV_SCAN_OK;
}

static int file_is_pe(const char *path)
{
    HANDLE file;
    DWORD high_size;
    DWORD low_size;
    DWORD count;
    DWORD move_result;
    unsigned char dos_header[64];
    unsigned char signature[4];
    unsigned long pe_offset;

    file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return -1;
    }
    high_size = 0;
    SetLastError(NO_ERROR);
    low_size = GetFileSize(file, &high_size);
    if (low_size == INVALID_FILE_SIZE && GetLastError() != NO_ERROR) {
        fprintf(stderr, "%s: GetFileSize failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    if (high_size != 0 || low_size < sizeof(dos_header)) {
        CloseHandle(file);
        return 0;
    }
    if (!ReadFile(file, dos_header, sizeof(dos_header), &count, NULL)) {
        fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    if (count != sizeof(dos_header) ||
        dos_header[0] != 'M' || dos_header[1] != 'Z') {
        CloseHandle(file);
        return 0;
    }
    pe_offset = (unsigned long)dos_header[60] |
                ((unsigned long)dos_header[61] << 8) |
                ((unsigned long)dos_header[62] << 16) |
                ((unsigned long)dos_header[63] << 24);
    if (pe_offset > 0x7fffffffUL || pe_offset > low_size - 4UL) {
        CloseHandle(file);
        return 0;
    }
    move_result = SetFilePointer(file, (LONG)pe_offset, NULL, FILE_BEGIN);
    if (move_result == INVALID_SET_FILE_POINTER &&
        GetLastError() != NO_ERROR) {
        fprintf(stderr, "%s: SetFilePointer failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    if (!ReadFile(file, signature, sizeof(signature), &count, NULL)) {
        fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    CloseHandle(file);
    return count == sizeof(signature) &&
           signature[0] == 'P' && signature[1] == 'E' &&
           signature[2] == 0 && signature[3] == 0;
}

static int pattern_matches(const unsigned char *data,
                           const unsigned char *pattern,
                           const unsigned char *mask,
                           unsigned int pattern_length)
{
    unsigned int index;

    for (index = 0; index < pattern_length; ++index) {
        if ((data[index] & mask[index]) != pattern[index]) {
            return 0;
        }
    }
    return 1;
}

static void report_match(int *match_count)
{
    if (*match_count < INT_MAX) {
        ++(*match_count);
    }
}

static void store_signature_name(char *destination, unsigned int capacity,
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

int kav_scan_hdb(const char *file_name, const char *database_name,
                 int *match_count, KavScanProgressCallback callback,
                 void *context)
{
    return kav_scan_hdb_named(file_name, database_name, match_count, NULL, 0,
                              callback, context);
}

int kav_scan_hdb_named(const char *file_name, const char *database_name,
                       int *match_count, char *signature_name,
                       unsigned int signature_name_size,
                       KavScanProgressCallback callback, void *context)
{
    HANDLE database;
    KavLineReader reader;
    char *line;
    size_t line_capacity;
    unsigned char file_digest[16];
    unsigned char expected_digest[16];
    unsigned long file_size;
    unsigned long database_size;
    int status;
    int result;
    int scan_status;

    if (file_name == NULL || database_name == NULL || match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    scan_status = file_md5(file_name, file_digest, &file_size,
                           callback, context);
    if (scan_status != KAV_SCAN_OK) {
        return scan_status;
    }
    database = open_read(database_name);
    if (database == INVALID_HANDLE_VALUE) {
        return KAV_SCAN_ERROR;
    }
    if (!handle_size(database, database_name, &database_size)) {
        CloseHandle(database);
        return KAV_SCAN_ERROR;
    }
    reader.file = database;
    reader.position = 0;
    reader.available = 0;
    reader.bytes_read = 0;
    reader.total_size = database_size;
    reader.line_number = 0;
    reader.scan_file = file_name;
    reader.progress_status = "Scanne Dateien...";
    reader.callback = callback;
    reader.context = context;
    line = NULL;
    line_capacity = 0;
    result = 0;
    for (;;) {
        char *first;
        char *second;
        char *name;
        unsigned long expected_size;

        status = reader_line(&reader, &line, &line_capacity);
        if (status == 0) {
            break;
        }
        if (status == KAV_READ_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (status < 0) {
            fprintf(stderr, "%s:%lu: database line could not be read%s\n",
                    database_name, reader.line_number + 1UL,
                    status == KAV_READ_NO_MEMORY
                        ? ": not enough memory" : "");
            result = KAV_SCAN_ERROR;
            break;
        }
        first = line;
        trim(&first);
        if (*first == '\0' || *first == '#') {
            continue;
        }
        second = strchr(first, ':');
        if (second == NULL) {
            result = KAV_SCAN_ERROR;
            break;
        }
        *second++ = '\0';
        if (!parse_md5(first, expected_digest)) {
            result = KAV_SCAN_ERROR;
            break;
        }
        first = second;
        second = strchr(first, ':');
        if (second == NULL) {
            result = KAV_SCAN_ERROR;
            break;
        }
        *second++ = '\0';
        name = second;
        trim(&first);
        trim(&name);
        if (!parse_decimal(first, &expected_size)) {
            result = KAV_SCAN_ERROR;
            break;
        }
        if (expected_size == file_size &&
            memcmp(expected_digest, file_digest, 16) == 0) {
            if (*match_count == 0) {
                store_signature_name(signature_name, signature_name_size,
                                     name);
            }
            report_match(match_count);
        }
    }
    if (result == KAV_SCAN_ERROR) {
        fprintf(stderr, "%s:%lu: malformed HDB entry\n",
                database_name, reader.line_number);
    }
    free(line);
    CloseHandle(database);
    return result;
}

static void free_ndb_index(KavNdbIndex *index)
{
    if (index == NULL) {
        return;
    }
    free(index->entries);
    free(index->pattern_data);
    free(index->name_data);
    free(index->pair_heads);
    free(index->byte_heads);
    free(index);
}

static void free_ndb_indexes(void)
{
    KavNdbIndex *index;

    while (g_ndb_indexes != NULL) {
        index = g_ndb_indexes;
        g_ndb_indexes = index->next;
        free_ndb_index(index);
    }
}

void kav_free_clamav_cache(void)
{
    free_ndb_indexes();
}

static char *resize_ndb_bytes(char *buffer, unsigned long *capacity,
                              unsigned long required)
{
    char *resized;
    unsigned long new_capacity;

    if (required <= *capacity) {
        return buffer;
    }
    new_capacity = *capacity == 0 ? KAV_NDB_BUFFER_BLOCK : *capacity;
    while (new_capacity < required) {
        if (new_capacity > 0x7fffffffUL) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2UL;
    }
    resized = (char *)realloc(buffer, (size_t)new_capacity);
    if (resized == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    *capacity = new_capacity;
    return resized;
}

static int reserve_ndb_entries(KavNdbIndex *index, unsigned long required)
{
    KavNdbEntry *resized;
    unsigned long new_capacity;

    if (required <= index->entry_capacity) {
        return 1;
    }
    new_capacity = index->entry_capacity == 0
                       ? KAV_NDB_ENTRY_BLOCK : index->entry_capacity;
    while (new_capacity < required) {
        if (new_capacity > 0x7fffffffUL / 2UL) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2UL;
    }
    if (new_capacity > 0xffffffffUL / sizeof(*index->entries)) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
    resized = (KavNdbEntry *)realloc(
        index->entries, (size_t)new_capacity * sizeof(*index->entries));
    if (resized == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
    index->entries = resized;
    index->entry_capacity = new_capacity;
    return 1;
}

static int append_ndb_entry(KavNdbIndex *index, char *name,
                            unsigned long target_type, unsigned long offset,
                            int any_offset, const char *pattern_text)
{
    KavNdbEntry *entry;
    char *resized_buffer;
    unsigned long pattern_bytes;
    unsigned long name_length;
    unsigned long new_pattern_used;
    unsigned long new_name_used;
    unsigned int pattern_length;
    unsigned int index_byte;
    unsigned int first_single;
    unsigned int seed_offset;
    unsigned short seed;
    char high_char;
    char low_char;
    int high;
    int low;
    int found_pair;

    name_length = (unsigned long)strlen(name) + 1UL;
    if (name_length > 0xffffffffUL - index->name_used ||
        index->entry_count == 0xffffffffUL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return -1;
    }
    pattern_bytes = (unsigned long)strlen(pattern_text);
    if (pattern_bytes == 0 || (pattern_bytes & 1UL) != 0 ||
        pattern_bytes / 2UL > 0xffffffffUL / 2UL) {
        return 0;
    }
    pattern_length = (unsigned int)(pattern_bytes / 2UL);
    if (pattern_length >
        (0xffffffffUL - index->pattern_used) / 2UL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return -1;
    }
    new_pattern_used = index->pattern_used + pattern_length * 2UL;
    new_name_used = index->name_used + name_length;
    if (index->pattern_capacity < new_pattern_used) {
        resized_buffer = resize_ndb_bytes(
            (char *)index->pattern_data, &index->pattern_capacity,
            new_pattern_used);
        if (resized_buffer == NULL) {
            return -1;
        }
        index->pattern_data = (unsigned char *)resized_buffer;
    }
    if (index->name_capacity < new_name_used) {
        resized_buffer = resize_ndb_bytes(index->name_data,
                                          &index->name_capacity,
                                          new_name_used);
        if (resized_buffer == NULL) {
            return -1;
        }
        index->name_data = resized_buffer;
    }
    if (!reserve_ndb_entries(index, index->entry_count + 1UL)) {
        return -1;
    }

    found_pair = 0;
    first_single = 0;
    for (index_byte = 0; index_byte < pattern_length; ++index_byte) {
        high_char = pattern_text[index_byte * 2U];
        low_char = pattern_text[index_byte * 2U + 1U];
        if (high_char == '?' && low_char == '?') {
            index->pattern_data[index->pattern_used + index_byte] = 0;
            index->pattern_data[index->pattern_used + pattern_length +
                                index_byte] = 0;
            continue;
        }
        high = hex_value(high_char);
        low = hex_value(low_char);
        if (high < 0 || low < 0) {
            return 0;
        }
        index->pattern_data[index->pattern_used + index_byte] =
            (unsigned char)((high << 4) | low);
        index->pattern_data[index->pattern_used + pattern_length +
                            index_byte] = 0xff;
        if (first_single == 0) {
            first_single = index_byte + 1U;
        }
        if (!found_pair && index_byte != 0 &&
            index->pattern_data[index->pattern_used + pattern_length +
                                index_byte - 1U] == 0xff) {
            found_pair = 1;
            seed_offset = index_byte - 1U;
            seed = (unsigned short)(
                ((unsigned short)index->pattern_data[
                     index->pattern_used + seed_offset] << 8) |
                index->pattern_data[index->pattern_used + index_byte]);
        }
    }

    memcpy(index->name_data + index->name_used, name, name_length);
    entry = &index->entries[index->entry_count];
    memset(entry, 0, sizeof(*entry));
    entry->pattern_offset = index->pattern_used;
    entry->name_offset = index->name_used;
    entry->offset = offset;
    entry->pattern_length = pattern_length;
    entry->target_type = (unsigned char)target_type;
    entry->any_offset = (unsigned char)(any_offset != 0);
    if (found_pair) {
        unsigned long bucket;

        entry->seed_length = 2;
        entry->seed_offset = seed_offset;
        entry->seed = seed;
        bucket = (unsigned long)seed;
        entry->next = index->pair_heads[bucket];
        index->pair_heads[bucket] = index->entry_count + 1UL;
    } else if (first_single != 0) {
        unsigned long bucket;

        entry->seed_length = 1;
        entry->seed_offset = first_single - 1U;
        entry->seed = index->pattern_data[
            index->pattern_used + entry->seed_offset];
        bucket = (unsigned long)entry->seed;
        entry->next = index->byte_heads[bucket];
        index->byte_heads[bucket] = index->entry_count + 1UL;
    } else {
        entry->seed_length = 0;
        entry->next = index->no_seed_head;
        index->no_seed_head = index->entry_count + 1UL;
    }
    if (target_type == 1) {
        index->has_pe_entries = 1;
    } else {
        index->has_non_pe_entries = 1;
    }
    if (pattern_length > index->max_pattern_length) {
        index->max_pattern_length = pattern_length;
    }
    index->pattern_used = new_pattern_used;
    index->name_used = new_name_used;
    ++index->entry_count;
    return 1;
}

static int load_ndb_index(const char *database_name,
                          KavScanProgressCallback callback, void *context,
                          KavNdbIndex **loaded_index)
{
    KavNdbIndex *index;
    HANDLE database;
    KavLineReader reader;
    char *line;
    size_t line_capacity;
    int status;
    int result;
    DWORD error;

    for (index = g_ndb_indexes; index != NULL; index = index->next) {
        if (lstrcmpiA(index->path, database_name) == 0) {
            *loaded_index = index;
            return KAV_SCAN_OK;
        }
    }
    index = (KavNdbIndex *)calloc(1, sizeof(*index));
    if (index == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        kav_set_database_error(database_name, "allocating NDB index failed",
                               ERROR_NOT_ENOUGH_MEMORY);
        return KAV_SCAN_ERROR;
    }
    lstrcpynA(index->path, database_name, MAX_PATH);
    index->pair_heads = (unsigned long *)calloc(
        KAV_NDB_PAIR_BUCKETS, sizeof(*index->pair_heads));
    index->byte_heads = (unsigned long *)calloc(
        KAV_NDB_BYTE_BUCKETS, sizeof(*index->byte_heads));
    if (index->pair_heads == NULL || index->byte_heads == NULL) {
        free_ndb_index(index);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        kav_set_database_error(database_name,
                               "allocating NDB lookup tables failed",
                               ERROR_NOT_ENOUGH_MEMORY);
        return KAV_SCAN_ERROR;
    }
    database = open_read(database_name);
    if (database == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        free_ndb_index(index);
        SetLastError(error);
        return KAV_SCAN_ERROR;
    }
    if (!handle_size(database, database_name, &reader.total_size)) {
        error = GetLastError();
        CloseHandle(database);
        free_ndb_index(index);
        SetLastError(error);
        return KAV_SCAN_ERROR;
    }
    reader.file = database;
    reader.position = 0;
    reader.available = 0;
    reader.bytes_read = 0;
    reader.line_number = 0;
    reader.scan_file = database_name;
    reader.progress_status = "Lade KAVEXT...";
    reader.callback = callback;
    reader.context = context;
    line = NULL;
    line_capacity = 0;
    error = ERROR_INVALID_DATA;
    result = KAV_SCAN_OK;
    for (;;) {
        char *name;
        char *target_text;
        char *offset_text;
        char *pattern_text;
        char *field;
        unsigned long target_type;
        unsigned long offset;
        int any_offset;
        int added;

        status = reader_line(&reader, &line, &line_capacity);
        if (status == 0) {
            break;
        }
        if (status == KAV_READ_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (status < 0) {
            ++reader.line_number;
            error = GetLastError();
            fprintf(stderr, "%s:%lu: database line could not be read%s\n",
                    database_name, reader.line_number,
                    status == KAV_READ_NO_MEMORY
                        ? ": not enough memory"
                        : (status == KAV_READ_TOO_LONG
                               ? ": line exceeds 64 KB" : ""));
            kav_set_database_error(database_name,
                                   "NDB line read or allocation failed",
                                   error);
            result = KAV_SCAN_ERROR;
            break;
        }
        name = line;
        trim(&name);
        if (*name == '\0' || *name == '#') {
            continue;
        }
        field = strchr(name, ':');
        if (field == NULL) {
            result = KAV_SCAN_ERROR;
            break;
        }
        *field++ = '\0';
        target_text = field;
        field = strchr(target_text, ':');
        if (field == NULL) {
            result = KAV_SCAN_ERROR;
            break;
        }
        *field++ = '\0';
        offset_text = field;
        field = strchr(offset_text, ':');
        if (field == NULL) {
            result = KAV_SCAN_ERROR;
            break;
        }
        *field++ = '\0';
        pattern_text = field;
        field = strchr(pattern_text, ':');
        if (field != NULL) {
            if (index->unsupported_rows < 0xffffffffUL) {
                ++index->unsupported_rows;
            }
            continue;
        }
        trim(&target_text);
        trim(&offset_text);
        trim(&pattern_text);
        if (!parse_decimal(target_text, &target_type)) {
            result = KAV_SCAN_ERROR;
            break;
        }
        if (target_type != 0 && target_type != 1) {
            if (index->unsupported_rows < 0xffffffffUL) {
                ++index->unsupported_rows;
            }
            continue;
        }
        if (strcmp(offset_text, "*") == 0) {
            any_offset = 1;
            offset = 0;
        } else if (!parse_decimal(offset_text, &offset) ||
                   offset > 0x7fffffffUL) {
            if (index->unsupported_rows < 0xffffffffUL) {
                ++index->unsupported_rows;
            }
            continue;
        } else {
            any_offset = 0;
        }
        added = append_ndb_entry(index, name, target_type, offset,
                                 any_offset, pattern_text);
        if (added < 0) {
            error = GetLastError();
            result = KAV_SCAN_ERROR;
            break;
        }
        if (added == 0 &&
            index->unsupported_rows < 0xffffffffUL) {
            ++index->unsupported_rows;
        }
    }
    free(line);
    CloseHandle(database);
    if (result != KAV_SCAN_OK) {
        if (result == KAV_SCAN_ERROR) {
            fprintf(stderr, "%s:%lu: malformed or unsupported NDB entry\n",
                    database_name, reader.line_number);
            kav_set_database_error(database_name,
                                   "malformed or unsupported NDB entry",
                                   error);
        }
        free_ndb_index(index);
        if (result == KAV_SCAN_ERROR) {
            SetLastError(error);
        }
        return result;
    }
    if (index->unsupported_rows != 0) {
        fprintf(stderr, "%s: skipped %lu unsupported NDB row(s)\n",
                database_name, index->unsupported_rows);
    }
    index->next = g_ndb_indexes;
    g_ndb_indexes = index;
    *loaded_index = index;
    return KAV_SCAN_OK;
}

static int ndb_candidate_matches(const KavNdbIndex *index,
                                unsigned long entry_number,
                                const unsigned char *buffer,
                                unsigned long buffer_base,
                                unsigned long buffer_length,
                                unsigned long seed_position,
                                int pe_file)
{
    const KavNdbEntry *entry;
    unsigned long start;
    unsigned long file_end;
    unsigned long local_start;
    const unsigned char *pattern;
    const unsigned char *mask;

    entry = &index->entries[entry_number];
    if (entry->target_type == 1 && !pe_file) {
        return 0;
    }
    if (seed_position < entry->seed_offset) {
        return 0;
    }
    start = seed_position - entry->seed_offset;
    if (!entry->any_offset && start != entry->offset) {
        return 0;
    }
    file_end = buffer_base + buffer_length;
    if (start < buffer_base || start > file_end ||
        entry->pattern_length > file_end - start) {
        return 0;
    }
    local_start = start - buffer_base;
    pattern = index->pattern_data + entry->pattern_offset;
    mask = pattern + entry->pattern_length;
    return pattern_matches(buffer + local_start, pattern, mask,
                           entry->pattern_length);
}

static void ndb_record_match(const KavNdbIndex *index,
                             unsigned long entry_number,
                             unsigned char *matched_entries,
                             int *match_count, char *signature_name,
                             unsigned int signature_name_size)
{
    if (matched_entries[entry_number]) {
        return;
    }
    matched_entries[entry_number] = 1;
    if (*match_count == 0) {
        store_signature_name(signature_name, signature_name_size,
                             index->name_data +
                                 index->entries[entry_number].name_offset);
    }
    report_match(match_count);
}

static int scan_ndb_index(const char *file_name, const KavNdbIndex *index,
                          int *match_count, char *signature_name,
                          unsigned int signature_name_size,
                          KavScanProgressCallback callback, void *context)
{
    HANDLE file;
    unsigned char *buffer;
    unsigned char *matched_entries;
    unsigned long buffer_capacity;
    unsigned long buffer_base;
    unsigned long buffer_length;
    unsigned long next_seed_position;
    unsigned long process_limit;
    unsigned long seed_position;
    unsigned long local_position;
    unsigned long candidate;
    unsigned long bucket;
    unsigned long file_size;
    unsigned long bytes_read;
    unsigned long advance;
    unsigned int pair_key;
    DWORD count;
    DWORD error;
    int eof;
    int pe_file;
    int status;

    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    if (index->entry_count == 0) {
        return KAV_SCAN_OK;
    }
    file = open_read(file_name);
    if (file == INVALID_HANDLE_VALUE) {
        return KAV_SCAN_ERROR;
    }
    if (!handle_size(file, file_name, &file_size)) {
        error = GetLastError();
        CloseHandle(file);
        SetLastError(error);
        return KAV_SCAN_ERROR;
    }
    pe_file = 0;
    if (index->has_pe_entries) {
        pe_file = file_is_pe(file_name);
        if (pe_file < 0) {
            error = GetLastError();
            CloseHandle(file);
            SetLastError(error);
            return KAV_SCAN_ERROR;
        }
    }
    if (!pe_file && !index->has_non_pe_entries) {
        CloseHandle(file);
        return KAV_SCAN_OK;
    }
    if (index->max_pattern_length >
        (0xffffffffUL - KAV_IO_SIZE - 1UL) / 2UL) {
        CloseHandle(file);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return KAV_SCAN_ERROR;
    }
    buffer_capacity = KAV_IO_SIZE +
                      (unsigned long)index->max_pattern_length * 2UL + 1UL;
    buffer = (unsigned char *)malloc((size_t)buffer_capacity);
    matched_entries = (unsigned char *)calloc(
        (size_t)index->entry_count, sizeof(*matched_entries));
    if (buffer == NULL || matched_entries == NULL) {
        error = ERROR_NOT_ENOUGH_MEMORY;
        free(buffer);
        free(matched_entries);
        CloseHandle(file);
        SetLastError(error);
        return KAV_SCAN_ERROR;
    }

    for (candidate = index->no_seed_head; candidate != 0;
         candidate = index->entries[candidate - 1UL].next) {
        const KavNdbEntry *entry;
        unsigned long number;
        unsigned long start;

        number = candidate - 1UL;
        entry = &index->entries[number];
        if (entry->target_type == 1 && !pe_file) {
            continue;
        }
        start = entry->any_offset ? 0UL : entry->offset;
        if (start <= file_size &&
            entry->pattern_length <= file_size - start) {
            ndb_record_match(index, number, matched_entries, match_count,
                             signature_name, signature_name_size);
        }
    }

    buffer_base = 0;
    buffer_length = 0;
    next_seed_position = 0;
    bytes_read = 0;
    eof = 0;
    status = KAV_SCAN_OK;
    while (!eof || next_seed_position < buffer_base + buffer_length) {
        while (!eof && buffer_length < buffer_capacity) {
            if (!ReadFile(file, buffer + buffer_length,
                          (DWORD)(buffer_capacity - buffer_length),
                          &count, NULL)) {
                error = GetLastError();
                fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                        file_name, (unsigned long)error);
                status = KAV_SCAN_ERROR;
                goto scan_complete;
            }
            if (count == 0) {
                eof = 1;
                break;
            }
            buffer_length += count;
            bytes_read += count;
            if (report_progress(callback, context, "Scanne Dateien...",
                                file_name, bytes_read, file_size, 0,
                                (unsigned long)*match_count)) {
                status = KAV_SCAN_CANCELLED;
                goto scan_complete;
            }
        }
        process_limit = buffer_base + buffer_length;
        if (!eof && buffer_length >
                        KAV_IO_SIZE + index->max_pattern_length) {
            process_limit = buffer_base + KAV_IO_SIZE +
                            index->max_pattern_length;
        }
        while (next_seed_position < process_limit) {
            local_position = next_seed_position - buffer_base;
            if (index->pair_heads != NULL &&
                local_position + 1UL < buffer_length) {
                pair_key = ((unsigned int)buffer[local_position] << 8) |
                           buffer[local_position + 1UL];
                for (candidate = index->pair_heads[pair_key];
                     candidate != 0;
                     candidate = index->entries[candidate - 1UL].next) {
                    if (ndb_candidate_matches(index, candidate - 1UL,
                                              buffer, buffer_base,
                                              buffer_length,
                                              next_seed_position, pe_file)) {
                        ndb_record_match(index, candidate - 1UL,
                                         matched_entries, match_count,
                                         signature_name,
                                         signature_name_size);
                    }
                }
            }
            bucket = buffer[local_position];
            for (candidate = index->byte_heads[bucket]; candidate != 0;
                 candidate = index->entries[candidate - 1UL].next) {
                if (ndb_candidate_matches(index, candidate - 1UL, buffer,
                                          buffer_base, buffer_length,
                                          next_seed_position, pe_file)) {
                    ndb_record_match(index, candidate - 1UL,
                                     matched_entries, match_count,
                                     signature_name, signature_name_size);
                }
            }
            ++next_seed_position;
            if ((next_seed_position & 0x0fffUL) == 0 &&
                report_progress(callback, context, "Scanne Dateien...",
                                file_name, bytes_read, file_size, 0,
                                (unsigned long)*match_count)) {
                status = KAV_SCAN_CANCELLED;
                goto scan_complete;
            }
        }
        if (eof) {
            break;
        }
        advance = KAV_IO_SIZE;
        if (advance > buffer_length) {
            advance = buffer_length;
        }
        memmove(buffer, buffer + advance, buffer_length - advance);
        buffer_length -= advance;
        buffer_base += advance;
    }

scan_complete:
    if (status == KAV_SCAN_ERROR) {
        error = GetLastError();
    }
    CloseHandle(file);
    free(buffer);
    free(matched_entries);
    if (status == KAV_SCAN_ERROR) {
        SetLastError(error);
    }
    return status;
}

int kav_scan_ndb(const char *file_name, const char *database_name,
                 int *match_count, KavScanProgressCallback callback,
                 void *context)
{
    return kav_scan_ndb_named(file_name, database_name, match_count, NULL, 0,
                              callback, context);
}

int kav_scan_ndb_named(const char *file_name, const char *database_name,
                       int *match_count, char *signature_name,
                       unsigned int signature_name_size,
                       KavScanProgressCallback callback, void *context)
{
    KavNdbIndex *index;
    int result;

    if (file_name == NULL || database_name == NULL || match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    SetLastError(NO_ERROR);
    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    result = load_ndb_index(database_name, callback, context, &index);
    if (result != KAV_SCAN_OK) {
        return result;
    }
    return scan_ndb_index(file_name, index, match_count, signature_name,
                          signature_name_size, callback, context);
}

static int append_database_path(char output[MAX_PATH], const char *directory,
                                const char *name)
{
    size_t directory_length;
    size_t name_length;
    size_t separator_length;

    directory_length = strlen(directory);
    name_length = strlen(name);
    separator_length = directory_length != 0 &&
                       directory[directory_length - 1] != '\\' &&
                       directory[directory_length - 1] != '/' ? 1U : 0U;
    if (directory_length + separator_length + name_length >= MAX_PATH) {
        return 0;
    }
    memcpy(output, directory, directory_length);
    if (separator_length != 0) {
        output[directory_length++] = '\\';
    }
    memcpy(output + directory_length, name, name_length + 1U);
    return 1;
}

static int count_database_pattern(const char *directory,
                                  const char *pattern,
                                  unsigned long *signature_count,
                                  unsigned long *database_count,
                                  KavScanProgressCallback callback,
                                  void *context)
{
    WIN32_FIND_DATAA find_data;
    HANDLE search;
    HANDLE database;
    KavNdbIndex *ndb_index;
    KavLineReader reader;
    char search_path[MAX_PATH];
    char database_path[MAX_PATH];
    char *line;
    char *text;
    size_t line_capacity;
    DWORD find_error;
    DWORD error;
    unsigned long database_size;
    int status;
    int result;
    int is_ndb;

    is_ndb = strcmp(pattern, "*.ndb") == 0;
    if (!append_database_path(search_path, directory, pattern)) {
        kav_set_database_error(directory, "database search path is too long",
                               ERROR_BUFFER_OVERFLOW);
        return KAV_SCAN_ERROR;
    }
    search = FindFirstFileA(search_path, &find_data);
    if (search == INVALID_HANDLE_VALUE) {
        find_error = GetLastError();
        if (find_error == ERROR_FILE_NOT_FOUND ||
            find_error == ERROR_NO_MORE_FILES) {
            return KAV_SCAN_OK;
        }
        kav_set_database_error(search_path, "FindFirstFileA failed",
                               find_error);
        SetLastError(find_error);
        return KAV_SCAN_ERROR;
    }
    result = KAV_SCAN_OK;
    error = NO_ERROR;
    for (;;) {
        if ((find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
            (find_data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0) {
            if (!append_database_path(database_path, directory,
                                      find_data.cFileName)) {
                error = ERROR_BUFFER_OVERFLOW;
                kav_set_database_error(directory,
                                       "database file path is too long",
                                       error);
                result = KAV_SCAN_ERROR;
                break;
            }
            if (is_ndb) {
                result = load_ndb_index(database_path, callback, context,
                                        &ndb_index);
                if (result != KAV_SCAN_OK) {
                    if (result == KAV_SCAN_ERROR) {
                        error = GetLastError();
                    }
                    break;
                }
                if (*signature_count >
                    0xffffffffUL - ndb_index->entry_count) {
                    *signature_count = 0xffffffffUL;
                } else {
                    *signature_count += ndb_index->entry_count;
                }
                if (*database_count < 0xffffffffUL) {
                    ++(*database_count);
                }
                goto next_database;
            }
            database = open_read(database_path);
            if (database == INVALID_HANDLE_VALUE) {
                error = GetLastError();
                result = KAV_SCAN_ERROR;
                break;
            }
            if (!handle_size(database, database_path, &database_size)) {
                error = GetLastError();
                CloseHandle(database);
                SetLastError(error);
                result = KAV_SCAN_ERROR;
                break;
            }
            reader.file = database;
            reader.position = 0;
            reader.available = 0;
            reader.bytes_read = 0;
            reader.total_size = database_size;
            reader.line_number = 0;
            reader.scan_file = database_path;
            reader.progress_status = "Lade KAVEXT...";
            reader.callback = callback;
            reader.context = context;
            line = NULL;
            line_capacity = 0;
            for (;;) {
                status = reader_line(&reader, &line, &line_capacity);
                if (status == 0) {
                    break;
                }
                if (status == KAV_READ_CANCELLED) {
                    result = KAV_SCAN_CANCELLED;
                    break;
                }
                if (status < 0) {
                    error = GetLastError();
                    kav_set_database_error(database_path,
                                           "HDB line read or allocation failed",
                                           error);
                    result = KAV_SCAN_ERROR;
                    break;
                }
                text = line;
                trim(&text);
                if (*text != '\0' && *text != '#' &&
                    *signature_count < 0xffffffffUL) {
                    ++(*signature_count);
                }
            }
            free(line);
            CloseHandle(database);
            if (result != KAV_SCAN_OK) {
                break;
            }
            if (*database_count < 0xffffffffUL) {
                ++(*database_count);
            }
        }
next_database:
        if (!FindNextFileA(search, &find_data)) {
            find_error = GetLastError();
            if (find_error != ERROR_NO_MORE_FILES) {
                kav_set_database_error(search_path, "FindNextFileA failed",
                                       find_error);
                SetLastError(find_error);
                error = find_error;
                result = KAV_SCAN_ERROR;
            }
            break;
        }
    }
    FindClose(search);
    if (result == KAV_SCAN_ERROR) {
        SetLastError(error);
    }
    return result;
}

int kav_count_clamav_signatures(const char *database_directory,
                                unsigned long *signature_count,
                                KavScanProgressCallback callback,
                                void *context)
{
    unsigned long database_count;
    int result;

    if (database_directory == NULL || signature_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    kav_clear_database_error();
    *signature_count = 0;
    database_count = 0;
    result = count_database_pattern(database_directory, "*.hdb",
                                    signature_count, &database_count,
                                    callback, context);
    if (result != KAV_SCAN_OK) {
        return result;
    }
    result = count_database_pattern(database_directory, "*.ndb",
                                    signature_count, &database_count,
                                    callback, context);
    if (result != KAV_SCAN_OK) {
        return result;
    }
    if (database_count == 0) {
        kav_set_database_error(database_directory,
                               "no HDB or NDB signature files found",
                               ERROR_FILE_NOT_FOUND);
        return KAV_SCAN_ERROR;
    }
    return KAV_SCAN_OK;
}
