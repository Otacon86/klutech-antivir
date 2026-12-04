#include <stdio.h>
#include <string.h>
#include "kav.h"

#ifndef FILE_ATTRIBUTE_REPARSE_POINT
#define FILE_ATTRIBUTE_REPARSE_POINT 0x00000400UL
#endif

typedef struct KavTreeScanContext {
    const char *database_name;
    KavScanProgressCallback callback;
    void *callback_context;
    unsigned long total_files;
    unsigned long files_checked;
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

                file_matches = 0;
                file_result = kav_scan_file(child_path,
                                            context->database_name,
                                            &file_matches,
                                            tree_file_progress, context);
                if (file_result == KAV_SCAN_CANCELLED) {
                    result = KAV_SCAN_CANCELLED;
                    break;
                }
                if (context->files_checked != 0xffffffffUL) {
                    ++context->files_checked;
                } else {
                    context->had_errors = 1;
                }
                if (context->findings <=
                    0xffffffffUL - (unsigned long)file_matches) {
                    context->findings += (unsigned long)file_matches;
                } else {
                    context->findings = 0xffffffffUL;
                    context->had_errors = 1;
                }
                if (file_result != KAV_SCAN_OK) {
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

int kav_scan_file(const char *file_name, const char *database_name,
                  int *match_count, KavScanProgressCallback callback,
                  void *context)
{
    if (callback != NULL &&
        callback("Lade Signaturen...", file_name, 0, 0, 0, 0,
                 context) != 0) {
        return KAV_SCAN_CANCELLED;
    }
    if (has_extension(database_name, ".hdb")) {
        return kav_scan_hdb(file_name, database_name, match_count,
                            callback, context);
    }
    if (has_extension(database_name, ".ndb")) {
        return kav_scan_ndb(file_name, database_name, match_count,
                            callback, context);
    }

    fprintf(stderr, "%s: unsupported database extension (expected .hdb/.ndb)\n",
            database_name);
    return KAV_SCAN_ERROR;
}

int kav_scan_directory(const char *root_path, const char *database_name,
                       unsigned long *files_checked,
                       unsigned long *match_count,
                       KavScanProgressCallback callback, void *callback_context)
{
    KavTreeScanContext context;
    DWORD attributes;
    int result;

    if (files_checked == NULL || match_count == NULL) {
        return KAV_SCAN_ERROR;
    }
    *files_checked = 0;
    *match_count = 0;
    if (root_path == NULL || database_name == NULL ||
        (!has_extension(database_name, ".hdb") &&
         !has_extension(database_name, ".ndb"))) {
        return KAV_SCAN_ERROR;
    }
    attributes = GetFileAttributesA(root_path);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        return KAV_SCAN_ERROR;
    }

    context.database_name = database_name;
    context.callback = callback;
    context.callback_context = callback_context;
    context.total_files = 0;
    context.files_checked = 0;
    context.findings = 0;
    context.had_errors = 0;

    result = scan_directory_tree(&context, root_path, 1);
    if (result == KAV_SCAN_OK) {
        result = scan_directory_tree(&context, root_path, 0);
    }
    *files_checked = context.files_checked;
    *match_count = context.findings;
    if (result != KAV_SCAN_OK) {
        return result;
    }
    return context.had_errors ? KAV_SCAN_ERROR : KAV_SCAN_OK;
}
