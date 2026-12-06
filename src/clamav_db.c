#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "kav.h"

#define KAV_PATTERN_MAX (KAV_LINE_SIZE / 2)
#define KAV_READ_ERROR (-1)
#define KAV_READ_CANCELLED (-2)
#define KAV_READ_TOO_LONG (-3)
#define KAV_MATCH_ERROR (-1)
#define KAV_MATCH_CANCELLED (-2)

typedef struct KavLineReader {
    HANDLE file;
    unsigned char buffer[KAV_IO_SIZE];
    DWORD position;
    DWORD available;
    unsigned long bytes_read;
    unsigned long total_size;
    unsigned long line_number;
    const char *scan_file;
    KavScanProgressCallback callback;
    void *context;
} KavLineReader;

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
                            "Lade Signaturen...", reader->scan_file,
                            reader->bytes_read, reader->total_size, 0, 0)) {
            return KAV_READ_CANCELLED;
        }
    }
    *value = reader->buffer[reader->position++];
    return 1;
}

static int reader_line(KavLineReader *reader, char *line, unsigned int capacity)
{
    unsigned int length;
    int status;
    int too_long;
    unsigned char value;

    length = 0;
    too_long = 0;
    for (;;) {
        status = reader_byte(reader, &value);
        if (status < 0) {
            return status;
        }
        if (status == 0) {
            if (length == 0 && !too_long) {
                return 0;
            }
            break;
        }
        if (value == '\n') {
            break;
        }
        if (too_long) {
            continue;
        }
        if (length + 1 >= capacity) {
            too_long = 1;
            continue;
        }
        line[length++] = (char)value;
    }
    if (too_long) {
        ++reader->line_number;
        return KAV_READ_TOO_LONG;
    }
    if (length > 0 && line[length - 1] == '\r') {
        --length;
    }
    line[length] = '\0';
    ++reader->line_number;
    return 1;
}

static HANDLE open_read(const char *path)
{
    HANDLE file;

    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "%s: CreateFileA failed (error %lu)\n",
                path, (unsigned long)GetLastError());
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
        fprintf(stderr, "%s: GetFileSize failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        return 0;
    }
    if (high_size != 0) {
        fprintf(stderr, "%s: files larger than 4 GB are unsupported\n", path);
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
            fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                    path, (unsigned long)GetLastError());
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

static int parse_pattern(const char *text, unsigned char *pattern,
                         unsigned char *mask, unsigned int *pattern_length)
{
    unsigned int length;
    unsigned int index;

    length = (unsigned int)strlen(text);
    if (length == 0 || (length & 1U) != 0 ||
        length / 2U >= KAV_PATTERN_MAX) {
        return 0;
    }
    *pattern_length = length / 2U;
    for (index = 0; index < *pattern_length; ++index) {
        char high_char;
        char low_char;
        int high;
        int low;

        high_char = text[index * 2U];
        low_char = text[index * 2U + 1U];
        if (high_char == '?' && low_char == '?') {
            pattern[index] = 0;
            mask[index] = 0;
            continue;
        }
        high = hex_value(high_char);
        low = hex_value(low_char);
        if (high < 0 || low < 0) {
            return 0;
        }
        pattern[index] = (unsigned char)((high << 4) | low);
        mask[index] = 0xff;
    }
    return 1;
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

static int scan_at_offset(const char *path, unsigned long offset,
                          const unsigned char *pattern,
                          const unsigned char *mask,
                          unsigned int pattern_length)
{
    HANDLE file;
    DWORD move_result;
    DWORD count;
    unsigned char bytes[KAV_PATTERN_MAX];

    file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return -1;
    }
    move_result = SetFilePointer(file, (LONG)offset, NULL, FILE_BEGIN);
    if (move_result == INVALID_SET_FILE_POINTER &&
        GetLastError() != NO_ERROR) {
        fprintf(stderr, "%s: SetFilePointer failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    if (!ReadFile(file, bytes, pattern_length, &count, NULL)) {
        fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                path, (unsigned long)GetLastError());
        CloseHandle(file);
        return -1;
    }
    CloseHandle(file);
    return count == pattern_length &&
           pattern_matches(bytes, pattern, mask, pattern_length);
}

static int scan_any_offset(const char *path, const unsigned char *pattern,
                           const unsigned char *mask,
                           unsigned int pattern_length,
                           KavScanProgressCallback callback, void *context)
{
    HANDLE file;
    unsigned char buffer[KAV_IO_SIZE + KAV_PATTERN_MAX];
    unsigned int tail_length;
    unsigned int total_length;
    unsigned int keep_length;
    DWORD count;
    unsigned int index;
    unsigned long bytes_read;
    unsigned long file_size;
    int matched;

    file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return KAV_MATCH_ERROR;
    }
    if (!handle_size(file, path, &file_size)) {
        CloseHandle(file);
        return KAV_MATCH_ERROR;
    }
    tail_length = 0;
    bytes_read = 0;
    matched = 0;
    for (;;) {
        if (!ReadFile(file, buffer + tail_length, KAV_IO_SIZE, &count, NULL)) {
            fprintf(stderr, "%s: ReadFile failed (error %lu)\n",
                    path, (unsigned long)GetLastError());
            CloseHandle(file);
            return KAV_MATCH_ERROR;
        }
        if (count == 0) {
            break;
        }
        bytes_read += count;
        if (report_progress(callback, context, "Scanne Dateien...", path,
                            bytes_read, file_size, 0, 0)) {
            CloseHandle(file);
            return KAV_MATCH_CANCELLED;
        }
        for (index = 0;
             index + pattern_length <= tail_length + count; ++index) {
            if ((index & 0x7fU) == 0 &&
                report_progress(callback, context, "Scanne Dateien...",
                                path, bytes_read, file_size, 0, 0)) {
                CloseHandle(file);
                return KAV_MATCH_CANCELLED;
            }
            if (pattern_matches(buffer + index, pattern, mask,
                                pattern_length)) {
                matched = 1;
                break;
            }
        }
        if (matched) {
            break;
        }
        total_length = tail_length + count;
        keep_length = pattern_length - 1U;
        if (keep_length > total_length) {
            keep_length = total_length;
        }
        memmove(buffer, buffer + total_length - keep_length, keep_length);
        tail_length = keep_length;
    }
    CloseHandle(file);
    return matched;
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
    char line[KAV_LINE_SIZE];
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
    reader.callback = callback;
    reader.context = context;
    result = 0;
    for (;;) {
        char *first;
        char *second;
        char *name;
        unsigned long expected_size;

        status = reader_line(&reader, line, sizeof(line));
        if (status == 0) {
            break;
        }
        if (status == KAV_READ_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (status < 0) {
            fprintf(stderr, "%s:%lu: unreadable or overlong database line\n",
                    database_name,
                    reader.line_number +
                    (status == KAV_READ_TOO_LONG ? 0UL : 1UL));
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
    CloseHandle(database);
    return result;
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
    HANDLE database;
    KavLineReader reader;
    char line[KAV_LINE_SIZE];
    int status;
    int result;
    int pe_checked;
    int pe_file;
    unsigned long unsupported_rows;

    if (file_name == NULL || database_name == NULL || match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    *match_count = 0;
    if (signature_name != NULL && signature_name_size != 0) {
        signature_name[0] = '\0';
    }
    database = open_read(database_name);
    if (database == INVALID_HANDLE_VALUE) {
        return KAV_SCAN_ERROR;
    }
    if (!handle_size(database, database_name, &reader.total_size)) {
        CloseHandle(database);
        return KAV_SCAN_ERROR;
    }
    reader.file = database;
    reader.position = 0;
    reader.available = 0;
    reader.bytes_read = 0;
    reader.line_number = 0;
    reader.scan_file = file_name;
    reader.callback = callback;
    reader.context = context;
    result = 0;
    pe_checked = 0;
    pe_file = 0;
    unsupported_rows = 0;
    for (;;) {
        char *name;
        char *target_text;
        char *offset_text;
        char *pattern_text;
        char *field;
        unsigned long target_type;
        unsigned long offset;
        int any_offset;
        unsigned char pattern[KAV_PATTERN_MAX];
        unsigned char mask[KAV_PATTERN_MAX];
        unsigned int pattern_length;
        int matched;

        status = reader_line(&reader, line, sizeof(line));
        if (status == 0) {
            break;
        }
        if (status == KAV_READ_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (status == KAV_READ_TOO_LONG) {
            if (unsupported_rows < 0xffffffffUL) {
                ++unsupported_rows;
            }
            continue;
        }
        if (status < 0) {
            fprintf(stderr, "%s:%lu: unreadable or overlong database line\n",
                    database_name, reader.line_number + 1UL);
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
            if (unsupported_rows < 0xffffffffUL) {
                ++unsupported_rows;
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
            if (unsupported_rows < 0xffffffffUL) {
                ++unsupported_rows;
            }
            continue;
        }
        if (target_type == 1) {
            if (!pe_checked) {
                pe_file = file_is_pe(file_name);
                pe_checked = 1;
            }
            if (pe_file < 0) {
                result = KAV_SCAN_ERROR;
                break;
            }
            if (!pe_file) {
                continue;
            }
        }
        if (strcmp(offset_text, "*") == 0) {
            any_offset = 1;
            offset = 0;
        } else if (!parse_decimal(offset_text, &offset)) {
            if (unsupported_rows < 0xffffffffUL) {
                ++unsupported_rows;
            }
            continue;
        } else {
            any_offset = 0;
            if (offset > 0x7fffffffUL) {
                if (unsupported_rows < 0xffffffffUL) {
                    ++unsupported_rows;
                }
                continue;
            }
        }
        if (!parse_pattern(pattern_text, pattern, mask, &pattern_length)) {
            if (unsupported_rows < 0xffffffffUL) {
                ++unsupported_rows;
            }
            continue;
        }
        if (any_offset) {
            matched = scan_any_offset(file_name, pattern, mask,
                                      pattern_length, callback, context);
        } else {
            matched = scan_at_offset(file_name, offset, pattern, mask,
                                     pattern_length);
        }
        if (matched == KAV_MATCH_CANCELLED) {
            result = KAV_SCAN_CANCELLED;
            break;
        }
        if (matched < 0) {
            result = KAV_SCAN_ERROR;
            break;
        }
        if (matched) {
            if (*match_count == 0) {
                store_signature_name(signature_name, signature_name_size,
                                     name);
            }
            report_match(match_count);
        }
    }
    if (result == KAV_SCAN_ERROR) {
        fprintf(stderr, "%s:%lu: malformed or unsupported NDB entry\n",
                database_name, reader.line_number);
    } else if (result == KAV_SCAN_OK && unsupported_rows != 0) {
        fprintf(stderr, "%s: skipped %lu unsupported NDB row(s)\n",
                database_name, unsupported_rows);
    }
    CloseHandle(database);
    return result;
}
