#include <string.h>
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <objbase.h>
#include "kav.h"

#define KAV_WINDOW_CLASS "KAVMainWindow"
#define KAV_SCAN_BUTTON 1001

static HWND g_window;
static HWND g_status;
static HWND g_current_file;
static HWND g_progress;
static HWND g_percent;
static HWND g_scan_button;
static HWND g_counts;
static HINSTANCE g_instance;
static int g_scan_active;
static int g_cancel_requested;
static unsigned long g_files_checked;
static unsigned long g_findings;
static unsigned int g_callback_count;
static int g_status_known;
static char g_last_status[64];
static char g_status_text[64];
static char g_count_text[80];
static char g_percent_text[16];

static LRESULT CALLBACK kav_window_proc(HWND window, UINT message,
                                        WPARAM wparam, LPARAM lparam);

static unsigned long add_count(unsigned long left, unsigned long right)
{
    if (left > 0xffffffffUL - right) {
        return 0xffffffffUL;
    }
    return left + right;
}

static unsigned int progress_percent(unsigned long current,
                                     unsigned long total)
{
    unsigned int percent;
    unsigned long quotient;
    unsigned long remainder;
    unsigned long threshold;

    if (total == 0) {
        return current == 0 ? 0U : 100U;
    }
    if (current >= total) {
        return 100U;
    }
    quotient = total / 100UL;
    remainder = total % 100UL;
    for (percent = 100U; percent > 0U; --percent) {
        threshold = quotient * percent +
                    (remainder * percent + 99UL) / 100UL;
        if (current >= threshold) {
            return percent;
        }
    }
    return 0U;
}

static int pump_messages(void)
{
    MSG message;

    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            g_cancel_requested = 1;
            PostQuitMessage((int)message.wParam);
            return 1;
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return g_cancel_requested;
}

static int scan_progress(const char *status, const char *file_name,
                         unsigned long current, unsigned long total,
                         unsigned long files_checked,
                         unsigned long matches, void *context)
{
    unsigned int percent;
    int status_changed;

    (void)context;
    status_changed = !g_status_known || strcmp(g_last_status, status) != 0;
    if (status_changed) {
        lstrcpynA(g_last_status, status, sizeof(g_last_status));
        g_status_known = 1;
    }
    ++g_callback_count;
    if (!status_changed && g_callback_count != 1U &&
        (g_callback_count & 0x0fU) != 0) {
        return g_cancel_requested;
    }
    if (pump_messages() || !IsWindow(g_window)) {
        return 1;
    }

    percent = progress_percent(current, total);
    SetWindowTextA(g_status, status);
    SetWindowTextA(g_current_file, file_name);
    SendMessageA(g_progress, PBM_SETPOS, (WPARAM)percent, 0);
    wsprintfA(g_percent_text, "%u %%", percent);
    SetWindowTextA(g_percent, g_percent_text);
    wsprintfA(g_count_text, "Geprueft: %lu | Funde: %lu",
              add_count(g_files_checked, files_checked),
              add_count(g_findings, matches));
    SetWindowTextA(g_counts, g_count_text);
    UpdateWindow(g_status);
    UpdateWindow(g_current_file);
    UpdateWindow(g_progress);
    UpdateWindow(g_percent);
    UpdateWindow(g_counts);
    return g_cancel_requested;
}

static void update_counts(void)
{
    wsprintfA(g_count_text, "Geprueft: %lu | Funde: %lu",
              g_files_checked, g_findings);
    SetWindowTextA(g_counts, g_count_text);
}

static int select_path(HWND owner, const char *title, const char *filter,
                       char path[MAX_PATH])
{
    OPENFILENAMEA dialog;

    memset(&dialog, 0, sizeof(dialog));
    path[0] = '\0';
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrTitle = title;
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&dialog)) {
        return 1;
    }
    if (CommDlgExtendedError() != 0) {
        MessageBoxA(owner, "Dateiauswahl fehlgeschlagen.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
    }
    return 0;
}

static int select_directory(HWND owner, char path[MAX_PATH])
{
    BROWSEINFOA browse;
    LPITEMIDLIST item_list;

    memset(&browse, 0, sizeof(browse));
    path[0] = '\0';
    browse.hwndOwner = owner;
    browse.lpszTitle = "Laufwerk oder Verzeichnis auswaehlen";
    browse.ulFlags = BIF_RETURNONLYFSDIRS;
    item_list = SHBrowseForFolderA(&browse);
    if (item_list == NULL) {
        return 0;
    }
    if (!SHGetPathFromIDListA(item_list, path)) {
        CoTaskMemFree(item_list);
        MessageBoxA(owner, "Verzeichnispfad konnte nicht gelesen werden.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
        return 0;
    }
    CoTaskMemFree(item_list);
    return 1;
}

static void start_scan(void)
{
    static const char database_filter[] =
        "ClamAV-Datenbanken (*.hdb;*.ndb)\0*.hdb;*.ndb\0"
        "Alle Dateien (*.*)\0*.*\0\0";
    static char root_path[MAX_PATH];
    static char database_name[MAX_PATH];
    unsigned long files_checked;
    unsigned long matches;
    int result;

    if (!select_directory(g_window, root_path)) {
        return;
    }
    if (!select_path(g_window, "Signaturdatenbank auswaehlen",
                     database_filter, database_name)) {
        return;
    }

    g_cancel_requested = 0;
    g_scan_active = 1;
    g_callback_count = 0;
    g_status_known = 0;
    files_checked = 0;
    matches = 0;
    SetWindowTextA(g_status, "Lade Signaturen...");
    SetWindowTextA(g_current_file, root_path);
    SetWindowTextA(g_scan_button, "Abbrechen");
    SendMessageA(g_progress, PBM_SETPOS, 0, 0);
    SetWindowTextA(g_percent, "0 %");
    UpdateWindow(g_window);

    result = kav_scan_directory(root_path, database_name, &files_checked,
                                &matches, scan_progress, NULL);
    g_scan_active = 0;
    g_files_checked = add_count(g_files_checked, files_checked);
    g_findings = add_count(g_findings, (unsigned long)matches);
    if (!IsWindow(g_window)) {
        return;
    }

    SetWindowTextA(g_scan_button, "Scan starten");
    if (result == KAV_SCAN_OK) {
        wsprintfA(g_status_text, "Fertig - %lu Funde", matches);
        SetWindowTextA(g_status, g_status_text);
        SendMessageA(g_progress, PBM_SETPOS, 100, 0);
        SetWindowTextA(g_percent, "100 %");
    } else if (result == KAV_SCAN_CANCELLED) {
        SetWindowTextA(g_status, "Abgebrochen");
    } else {
        SetWindowTextA(g_status, "Scan fehlgeschlagen");
        MessageBoxA(g_window,
                    "Laufwerk, Verzeichnis oder Signaturdatenbank konnte "
                    "nicht vollstaendig geprueft werden.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
    }
    update_counts();
}

static HWND create_control(const char *class_name, const char *text,
                           DWORD style, int x, int y, int width, int height,
                           HMENU identifier)
{
    HWND control;

    control = CreateWindowExA(0, class_name, text,
                              WS_CHILD | WS_VISIBLE | style,
                              x, y, width, height, g_window, identifier,
                              g_instance, NULL);
    return control;
}

static int create_controls(void)
{
    HFONT font;

    g_status = create_control("STATIC",
                              "Bereit (" KAV_VERSION ")",
                              SS_LEFT, 8, 8, 304, 18, NULL);
    g_current_file = create_control("STATIC", "",
                                    SS_LEFT | SS_PATHELLIPSIS,
                                    8, 32, 304, 18, NULL);
    g_progress = create_control(PROGRESS_CLASSA, "",
                                0, 8, 58, 240, 18, NULL);
    g_percent = create_control("STATIC", "0 %",
                               SS_LEFT, 254, 58, 58, 18, NULL);
    g_scan_button = create_control("BUTTON", "Scan starten",
                                   BS_PUSHBUTTON, 8, 94, 96, 25,
                                   (HMENU)KAV_SCAN_BUTTON);
    g_counts = create_control("STATIC", "Geprueft: 0 | Funde: 0",
                              SS_LEFT, 112, 98, 200, 18, NULL);
    if (g_status == NULL || g_current_file == NULL ||
        g_progress == NULL || g_percent == NULL ||
        g_scan_button == NULL || g_counts == NULL) {
        return 0;
    }

    font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    SendMessageA(g_status, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_current_file, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_percent, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_scan_button, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_counts, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_progress, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageA(g_progress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessageA(g_progress, PBM_SETPOS, 0, 0);
    return 1;
}

static LRESULT CALLBACK kav_window_proc(HWND window, UINT message,
                                        WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_COMMAND:
        if (LOWORD(wparam) == KAV_SCAN_BUTTON &&
            HIWORD(wparam) == BN_CLICKED) {
            if (g_scan_active) {
                g_cancel_requested = 1;
                SetWindowTextA(g_status, "Abbrechen...");
            } else {
                start_scan();
            }
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        g_cancel_requested = 1;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

int kav_ui_run(HINSTANCE instance, int show_command)
{
    static const char window_title[] = KAV_APP_NAME " - " KAV_VERSION;
    WNDCLASSA window_class;
    RECT window_rect;
    HWND window;
    MSG message;
    int message_result;
    DWORD window_style;

    g_instance = instance;
    InitCommonControls();
    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = kav_window_proc;
    window_class.hInstance = instance;
    window_class.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    window_class.lpszClassName = KAV_WINDOW_CLASS;
    if (RegisterClassA(&window_class) == 0) {
        MessageBoxA(NULL, "Fensterklasse konnte nicht registriert werden.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
        return 1;
    }

    window_style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
                   WS_MINIMIZEBOX;
    SetRect(&window_rect, 0, 0, 320, 160);
    AdjustWindowRect(&window_rect, window_style, FALSE);
    window = CreateWindowExA(0, KAV_WINDOW_CLASS, window_title,
                             window_style, CW_USEDEFAULT, CW_USEDEFAULT,
                             window_rect.right - window_rect.left,
                             window_rect.bottom - window_rect.top,
                             NULL, NULL, instance, NULL);
    if (window == NULL) {
        MessageBoxA(NULL, "Hauptfenster konnte nicht erstellt werden.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
        return 1;
    }
    g_window = window;
    if (!create_controls()) {
        MessageBoxA(window, "Fenster-Steuerelemente konnten nicht erstellt werden.",
                    KAV_APP_NAME, MB_OK | MB_ICONERROR);
        DestroyWindow(window);
        return 1;
    }
    update_counts();
    ShowWindow(window, show_command);
    UpdateWindow(window);

    while ((message_result = GetMessageA(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return message_result == -1 ? 1 : (int)message.wParam;
}
