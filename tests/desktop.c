// Exercise the real message pump and native controls on a private, never switched desktop.
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <tlhelp32.h>

static DWORD pid;
static HDESK desk;
static HWND found;
static const wchar_t *needle;
static BOOL CALLBACK match(HWND hwnd, LPARAM param) {
    (void)param;
    DWORD owner = 0;
    GetWindowThreadProcessId(hwnd, &owner);
    if (owner == pid && IsWindowVisible(hwnd)) {
        wchar_t title[600];
        GetWindowTextW(hwnd, title, 600);
        if (wcsstr(title, needle)) {
            found = hwnd;
            return FALSE;
        }
    }
    return TRUE;
}
static HWND window(const wchar_t *name) {
    for (int i = 0; i < 80; i++) {
        found = NULL;
        needle = name;
        EnumDesktopWindows(desk, match, 0);
        if (found)
            return found;
        Sleep(50);
    }
    return NULL;
}
static BOOL send_message(HWND win, UINT msg, WPARAM wp, LPARAM lp) {
    DWORD_PTR result = 0;
    return !!SendMessageTimeoutW(win, msg, wp, lp, SMTO_ABORTIFHUNG | SMTO_BLOCK, 5000, &result);
}
// Capture only our window on the isolated test desktop. No desktop DC is copied.
static BOOL capture(HWND window, const wchar_t *file) {
    RECT rc;
    GetWindowRect(window, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
        return FALSE;
    BITMAPINFO bi = {.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    DWORD bytes = w * h * 4;
    BITMAPFILEHEADER head = {.bfType = 0x4d42, .bfOffBits = sizeof(head) + sizeof(BITMAPINFOHEADER)};
    head.bfSize = head.bfOffBits + bytes;
    HDC dc = CreateCompatibleDC(NULL);
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ old = SelectObject(dc, bmp);
    BOOL ok = bmp && PrintWindow(window, dc, 0);
    GdiFlush();
    BOOL nonempty = FALSE;
    for (int i = 0; ok && i < w * h; i += 191)
        if (((DWORD *)bits)[i] & 0xffffff) {
            nonempty = TRUE;
            break;
        }
    ok = ok && nonempty;
    if (ok) {
        FILE *f = _wfopen(file, L"wb");
        ok = f && fwrite(&head, 1, sizeof(head), f) == sizeof(head) &&
             fwrite(&bi.bmiHeader, 1, sizeof(BITMAPINFOHEADER), f) == sizeof(BITMAPINFOHEADER) &&
             fwrite(bits, 1, bytes, f) == bytes;
        if (f)
            fclose(f);
    }
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    return ok;
}
static int scan_imports(void) {
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    MODULEENTRY32W info = {.dwSize = sizeof(info)};
    int sdl = 0, blocked = 0;
    if (Module32FirstW(h, &info))
        do {
            _wcslwr(info.szModule);
            if (!wcscmp(info.szModule, L"sdl2.dll"))
                sdl = 1;
            if (wcsstr(info.szModule, L"webview") || wcsstr(info.szModule, L"libcef") ||
                wcsstr(info.szModule, L"mshtml") || wcsstr(info.szModule, L"webengine") ||
                wcsstr(info.szModule, L"electron")) {
                fwprintf(stderr, L"Unexpected module: %ls\n", info.szModule);
                blocked++;
            }
        } while (Module32NextW(h, &info));
    CloseHandle(h);
    return sdl && !blocked;
}
#define CHECK(expr)                                                                                            \
    do {                                                                                                       \
        if (!(expr)) {                                                                                         \
            fprintf(stderr, "Desktop test failed at %d: %s, error %lu\n", __LINE__, #expr, GetLastError());    \
            goto done;                                                                                         \
        }                                                                                                      \
    } while (0)
int wmain(int argc, wchar_t **argv) {
    if (argc != 2)
        return 2;
    int result = 1;
    wchar_t name[80], folder[1024];
    swprintf(name, 80, L"AOI-Regression-%lu", GetCurrentProcessId());
    GetCurrentDirectoryW(900, folder);
    wcscat(folder, L"\\self-test\\desktop");
    SetEnvironmentVariableW(L"AOI_WORKSPACE", folder);
    desk = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desk || !SetThreadDesktop(desk))
        return 3;
    STARTUPINFOW si = {.cb = sizeof(si), .lpDesktop = name};
    PROCESS_INFORMATION process = {0};
    CHECK(CreateProcessW(argv[1], NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &process));
    pid = process.dwProcessId;
    HWND main = window(L"AOI Inspection Studio 300");
    CHECK(main != NULL);
    CHECK(GetMenuItemCount(GetMenu(main)) == 7);
    CHECK(send_message(main, WM_COMMAND, 57601, 0));
    HWND select = window(L"(ID 150)");
    CHECK(select != NULL);
    CHECK(send_message(GetDlgItem(select, 2301), BM_CLICK, 0, 0));
    CHECK(IsDlgButtonChecked(select, 2301) == BST_CHECKED);
    CHECK(send_message(GetDlgItem(select, 1), BM_CLICK, 0, 0));
    HWND picker = window(L"Open recipe");
    CHECK(picker);
    CHECK(send_message(GetDlgItem(picker, 7002), LB_SETCURSEL, 2, 0));
    CHECK(send_message(GetDlgItem(picker, 1), BM_CLICK, 0, 0));
    CHECK(window(L"MODEL-C03") != NULL);
    CHECK(send_message(main, WM_COMMAND, 32968, 0));
    HWND side = window(L"(ID 227)");
    CHECK(side);
    CHECK(send_message(GetDlgItem(side, 1341), BM_CLICK, 0, 0));
    CHECK(send_message(GetDlgItem(side, 1), BM_CLICK, 0, 0));
    for (int i = 0; i < 60; i++) {
        Sleep(75);
        CHECK(send_message(main, WM_COMMAND, 32913, 0));
        needle = L"(ID 192)";
        found = NULL;
        EnumDesktopWindows(desk, match, 0);
        if (found)
            break;
    }
    HWND sel_img = found;
    CHECK(sel_img);
    CHECK(send_message(GetDlgItem(sel_img, 1), BM_CLICK, 0, 0));
    found = NULL;
    for (int i = 0; i < 60; i++) {
        Sleep(75);
        needle = L"(ID 111)";
        found = NULL;
        EnumDesktopWindows(desk, match, 0);
        if (found)
            break;
    }
    HWND teach = found;
    CHECK(teach);
    HWND combo = GetDlgItem(teach, 1020);
    CHECK(combo);
    CHECK(send_message(combo, CB_SETCURSEL, 2, 0));
    CHECK(send_message(teach, WM_COMMAND, MAKEWPARAM(1020, CBN_SELCHANGE), (LPARAM)combo));
    CHECK(IsWindowVisible(GetDlgItem(teach, 2611)));
    CHECK(!GetDlgItem(teach, 1193));
    CHECK(SendMessageW(GetDlgItem(teach, 1020), CB_GETCURSEL, 0, 0) == 2);
    wchar_t mode[80] = {0};
    CHECK(send_message(GetDlgItem(teach, 1020), WM_GETTEXT, 80, (LPARAM)mode));
    CHECK(!wcscmp(mode, L"Surface"));
    CHECK(capture(teach, L"self-test\\desktop-teach.bmp"));
    HWND canvas = GetDlgItem(teach, 1006);
    CHECK(canvas);
    CHECK(send_message(canvas, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(50, 190)));
    CHECK(send_message(canvas, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(105, 230)));
    CHECK(send_message(canvas, WM_LBUTTONUP, 0, MAKELPARAM(105, 230)));
    CHECK(IsWindowEnabled(GetDlgItem(teach, 1018)));
    CHECK(send_message(GetDlgItem(teach, 1018), BM_CLICK, 0, 0));
    wchar_t count[40] = {0};
    HWND counter = GetDlgItem(teach, 1024);
    CHECK(counter);
    CHECK(send_message(counter, WM_GETTEXT, 40, (LPARAM)count));
    CHECK(_wtoi(count) == 1);
    CHECK(send_message(teach, WM_CLOSE, 0, 0));
    CHECK(send_message(main, WM_COMMAND, 57603, 0));
    CHECK(window(L"Sandbox") != NULL);
    CHECK(send_message(main, WM_COMMAND, 32943, 0));
    Sleep(500);
    CHECK(send_message(main, WM_KEYDOWN, VK_F12, 0));
    CHECK(scan_imports());
    CHECK(send_message(main, WM_CLOSE, 0, 0));
    CHECK(WaitForSingleObject(process.hProcess, 5000) == WAIT_OBJECT_0);
    DWORD status;
    CHECK(GetExitCodeProcess(process.hProcess, &status) && status == 0);
    result = 0;
done:
    if (process.hProcess) {
        if (result) {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 5000);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    CloseDesktop(desk);
    return result;
}
