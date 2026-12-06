#include "kav.h"

static int append_path(char output[MAX_PATH], const char *parent,
                       const char *name)
{
    size_t parent_length;
    size_t name_length;
    size_t separator_length;

    parent_length = strlen(parent);
    name_length = strlen(name);
    separator_length = parent_length != 0 &&
                       parent[parent_length - 1] != '\\' &&
                       parent[parent_length - 1] != '/' ? 1U : 0U;
    if (parent_length + separator_length + name_length >= MAX_PATH) {
        return 0;
    }
    memcpy(output, parent, parent_length);
    if (separator_length != 0) {
        output[parent_length++] = '\\';
    }
    memcpy(output + parent_length, name, name_length + 1U);
    return 1;
}

static int extended_directory(const char *parent,
                              char database_name[MAX_PATH])
{
    DWORD attributes;
    char database_directory[MAX_PATH];
    char database_file[MAX_PATH];
    int has_hdb;
    int has_ndb;

    if (!append_path(database_directory, parent, "VIRENDB")) {
        return 0;
    }
    attributes = GetFileAttributesA(database_directory);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return 0;
    }
    has_hdb = append_path(database_file, database_directory, "KAVEXT.HDB") &&
              GetFileAttributesA(database_file) != INVALID_FILE_ATTRIBUTES;
    has_ndb = append_path(database_file, database_directory, "KAVEXT.NDB") &&
              GetFileAttributesA(database_file) != INVALID_FILE_ATTRIBUTES;
    if (!has_hdb && !has_ndb) {
        return 0;
    }
    lstrcpynA(database_name, database_directory, MAX_PATH);
    return 1;
}

static int select_extended_database(char database_name[MAX_PATH])
{
    char executable[MAX_PATH];
    char application_directory[MAX_PATH];
    char parent_directory[MAX_PATH];
    char *separator;
    DWORD length;
    DWORD attributes;

    attributes = GetFileAttributesA("VIRENDB");
    if (attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        if (extended_directory("", database_name)) {
            return 1;
        }
    }
    length = GetModuleFileNameA(NULL, executable, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return 0;
    }
    executable[length] = '\0';
    separator = strrchr(executable, '\\');
    if (separator == NULL) {
        return 0;
    }
    if (separator == executable + 2 && executable[1] == ':') {
        separator[1] = '\0';
    } else {
        *separator = '\0';
    }
    lstrcpynA(application_directory, executable, MAX_PATH);
    if (extended_directory(application_directory, database_name)) {
        return 1;
    }
    lstrcpynA(parent_directory, application_directory, MAX_PATH);
    separator = strrchr(parent_directory, '\\');
    if (separator == NULL) {
        return 0;
    }
    if (separator == parent_directory + 2 && parent_directory[1] == ':') {
        separator[1] = '\0';
    } else {
        *separator = '\0';
    }
    return extended_directory(parent_directory, database_name);
}

static int parse_database_argument(const char *command_line,
                                   char database_name[MAX_PATH])
{
    const char *cursor;
    const char *start;
    size_t length;
    int quoted;

    database_name[0] = '\0';
    cursor = command_line;
    if (cursor == NULL) {
        return 1;
    }
    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }
    if (*cursor == '\0') {
        return 1;
    }
    quoted = *cursor == '"';
    if (quoted) {
        start = ++cursor;
        while (*cursor != '\0' && *cursor != '"') {
            ++cursor;
        }
        if (*cursor != '"') {
            return 0;
        }
        length = (size_t)(cursor - start);
        ++cursor;
    } else {
        start = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') {
            ++cursor;
        }
        length = (size_t)(cursor - start);
    }
    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }
    if (*cursor != '\0' || length == 0 || length >= MAX_PATH) {
        return 0;
    }
    memcpy(database_name, start, length);
    database_name[length] = '\0';
    return 1;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance,
                   LPSTR command_line, int show_command)
{
    char database_name[MAX_PATH];
    DWORD attributes;

    (void)previous_instance;
    if (!parse_database_argument(command_line, database_name)) {
        MessageBoxA(NULL, "Aufruf: KAVWIN [Signaturdatenbank]",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
        return 1;
    }
    if (database_name[0] == '\0') {
        select_extended_database(database_name);
    }
    return kav_ui_run(instance, show_command,
                      database_name[0] == '\0' ? NULL : database_name);
}
