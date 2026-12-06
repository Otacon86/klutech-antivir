#include "kav.h"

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
        attributes = GetFileAttributesA("KAVEXT");
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            lstrcpyA(database_name, "KAVEXT");
        }
    }
    return kav_ui_run(instance, show_command,
                      database_name[0] == '\0' ? NULL : database_name);
}
