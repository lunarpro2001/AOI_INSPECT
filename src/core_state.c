#define AOI_DEFINE_APP
#include "aoi.h"
#include <stdarg.h>
#include <string.h>

static App g_app;
static AoiHost g_host;

AOI_CORE_API App *aoi_app_ptr(void) {
    return &g_app;
}
AOI_CORE_API AoiHost *aoi_host_ptr(void) {
    return &g_host;
}
#define app g_app

typedef UINT(WINAPI *GetDpiForWindowFn)(HWND);

AOI_CORE_API int aoi_window_dpi(HWND hwnd) {
    static GetDpiForWindowFn fn;
    static bool looked_up;
    if (!looked_up) {
        HMODULE u32 = GetModuleHandleW(L"user32.dll");
        if (u32)
            fn = (GetDpiForWindowFn)(void *)GetProcAddress(u32, "GetDpiForWindow");
        looked_up = true;
    }
    if (fn && hwnd) {
        UINT dpi = fn(hwnd);
        if (dpi >= 72 && dpi <= 384)
            return (int)dpi;
    }
    HDC dc = GetDC(hwnd);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc)
        ReleaseDC(hwnd, dc);
    return (dpi >= 72 && dpi <= 384) ? dpi : 96;
}
AOI_CORE_API double aoi_calc_scale(HWND hwnd, int client_w, int client_h) {
    if (app.test)
        return 1.0;
    double dpi_s = aoi_window_dpi(hwnd) / 96.0;
    double res_s = 1.0;
    if (client_w >= 2400 && client_h >= 1200)
        res_s = 1.30;
    else if (client_w >= 1900 && client_h >= 1000)
        res_s = 1.15;
    double s = dpi_s > res_s ? dpi_s : res_s;
    if (s < 1.0)
        s = 1.0;
    if (s > 2.25)
        s = 2.25;
    return s;
}
AOI_CORE_API double aoi_dialog_scale(HWND hwnd) {
    if (app.test)
        return 1.0;
    double s = aoi_window_dpi(hwnd) / 96.0;
    if (s < 1.0)
        s = 1.0;
    if (s > 2.25)
        s = 2.25;
    return s;
}
AOI_CORE_API int ui_px(int px) {
    double s = app.ui_scale > 0.5 ? app.ui_scale : 1.0;
    int v = (int)lround(px * s);
    return px > 0 && v < 1 ? 1 : v;
}

void refresh(void) {
    if (g_host.refresh)
        g_host.refresh();
    else
        app.dirty = true;
}
void command(int id) {
    if (g_host.command)
        g_host.command(id);
}
bool pick_file(HWND owner, Path path, bool save, Str filter, Str ext, Str dir) {
    return g_host.pick_file ? g_host.pick_file(owner, path, save, filter, ext, dir) : false;
}
void update_title(void) {
    if (g_host.update_title)
        g_host.update_title();
}
void invalidate_results(void) {
    if (g_host.invalidate_results)
        g_host.invalidate_results();
}
void inspection_changed(void) {
    if (g_host.inspection_changed)
        g_host.inspection_changed();
}
void clear_images(void) {
    if (g_host.clear_images)
        g_host.clear_images();
}
void start_job(int side, int inspect_now) {
    if (g_host.start_job)
        g_host.start_job(side, inspect_now);
}
void start_transform(int op, double parameter, int dy) {
    if (g_host.start_transform)
        g_host.start_transform(op, parameter, dy);
}
void finish_job(void) {
    if (g_host.finish_job)
        g_host.finish_job();
}
bool confirm_change(void) {
    return g_host.confirm_change ? g_host.confirm_change() : true;
}
bool change_model(Str file, int demo, int station, int bot) {
    return g_host.change_model ? g_host.change_model(file, demo, station, bot) : false;
}
void close_model(void) {
    if (g_host.close_model)
        g_host.close_model();
}
bool import_files(Str const *paths, int count, int first) {
    return g_host.import_files ? g_host.import_files(paths, count, first) : false;
}
void ui_rebuild_fonts(void) {
    if (g_host.ui_rebuild_fonts)
        g_host.ui_rebuild_fonts();
}
void aoi_set_after_load(int cmd) {
    if (g_host.set_after_load)
        g_host.set_after_load(cmd);
}
void aoi_open_for_side(int target_cmd, int side, int pass) {
    if (g_host.open_for_side)
        g_host.open_for_side(target_cmd, side, pass);
}

void dialog_refresh(void) {
    if (g_host.dialog_refresh)
        g_host.dialog_refresh();
}
Dialog *open_dialog(int id, int cmd) {
    return g_host.open_dialog ? g_host.open_dialog(id, cmd) : NULL;
}
Dialog *find_dialog(int id) {
    return g_host.find_dialog ? g_host.find_dialog(id) : NULL;
}
void close_dialogs(void) {
    if (g_host.close_dialogs)
        g_host.close_dialogs();
}
void paint_main(void) {
    if (g_host.paint_main)
        g_host.paint_main();
}
void focus_defect(int index) {
    if (g_host.focus_defect)
        g_host.focus_defect(index);
}
void surface_init(Surface *s, int w, int h) {
    if (g_host.surface_init)
        g_host.surface_init(s, w, h);
}
void surface_free(Surface *s) {
    if (g_host.surface_free)
        g_host.surface_free(s);
}
HWND widget(Dialog *d, Str cls, int id, Str text, DWORD style, int x, int y, int w, int h) {
    return g_host.widget ? g_host.widget(d, cls, id, text, style, x, y, w, h) : NULL;
}
int field_int(Dialog *d, int id) {
    return g_host.field_int ? g_host.field_int(d, id) : 0;
}
void set_int(Dialog *d, int id, int n) {
    if (g_host.set_int)
        g_host.set_int(d, id, n);
}
bool checked(Dialog *d, int id) {
    return g_host.checked ? g_host.checked(d, id) : false;
}
void radio(Dialog *d, int id) {
    if (g_host.radio)
        g_host.radio(d, id);
}
bool canvas_input(Dialog *d, UINT msg, int x, int y, int delta) {
    return g_host.canvas_input ? g_host.canvas_input(d, msg, x, y, delta) : false;
}
void pointer_event(UINT msg, int x, int y, int delta) {
    if (g_host.pointer_event)
        g_host.pointer_event(msg, x, y, delta);
}

void link_open(void) {
    if (g_host.link_open)
        g_host.link_open();
}
void link_close(void) {
    if (g_host.link_close)
        g_host.link_close();
}
void link_poll(void) {
    if (g_host.link_poll)
        g_host.link_poll();
}
bool link_send(int id) {
    return g_host.link_send ? g_host.link_send(id) : false;
}
bool ipc_open(void) {
    return g_host.ipc_open ? g_host.ipc_open() : false;
}
void ipc_close(void) {
    if (g_host.ipc_close)
        g_host.ipc_close();
}
void ipc_poll(void) {
    if (g_host.ipc_poll)
        g_host.ipc_poll();
}
bool engine_bridge_ping(wchar_t *out_title, int cap) {
    return g_host.engine_bridge_ping ? g_host.engine_bridge_ping(out_title, cap) : false;
}
bool engine_bridge_run_parity(const Recipe *r, int side, int *out_defects, wchar_t *out_msg, int cap) {
    return g_host.engine_bridge_run_parity
               ? g_host.engine_bridge_run_parity(r, side, out_defects, out_msg, cap)
               : false;
}
bool serial_fields(Dialog *d, bool save) {
    return g_host.serial_fields ? g_host.serial_fields(d, save) : false;
}
void serial_send(Str port, Str text, int delay) {
    if (g_host.serial_send)
        g_host.serial_send(port, text, delay);
}

void status(Str format, ...) {
    va_list ap;
    va_start(ap, format);
    vswprintf(app.status, LEN(app.status), format, ap);
    app.status[LEN(app.status) - 1] = 0;
    va_end(ap);
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t msg[580];
    fmt(msg, L"[%02d:%02d:%02d] %ls\r\n", t.wHour, t.wMinute, t.wSecond, app.status);
    size_t n = wcslen(app.history);
    if (n + wcslen(msg) >= LEN(app.history)) {
        wchar_t *p = wcschr(app.history + 8000, L'\n');
        if (p)
            memmove(app.history, p + 1, (wcslen(p + 1) + 1) * sizeof(wchar_t));
        else
            *app.history = 0;
    }
    wcscat(app.history, msg);
    if (*app.work) {
        Path path;
        fmt(path, L"%ls\\History\\%04d-%02d-%02d.log", app.work, t.wYear, t.wMonth, t.wDay);
        FILE *f = _wfopen(path, L"at, ccs=UTF-8");
        if (f) {
            fwprintf(f, L"%.*ls\n", (int)wcslen(msg) - 2, msg);
            fclose(f);
        }
    }
    Dialog *teach = find_dialog(111);
    if (teach && !teach->init)
        SetDlgItemTextW(teach->hwnd, 7401, app.status);
    Dialog *d = find_dialog(107);
    if (d)
        SetDlgItemTextW(d->hwnd, 1013, app.history);
    refresh();
}
