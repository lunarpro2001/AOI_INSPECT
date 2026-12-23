#include "aoi.h"
#include <psapi.h>
#include <sddl.h>
#include <string.h>
#include <ctype.h>

#define SHM_NAME L"Local\\AOIFrameSHM"
#define PIPE_NAME L"\\\\.\\pipe\\AOIControlPipe"
#pragma pack(push, 1)
typedef struct {
    int x0, y0, x1, y1, frame;
    char label[32];
} SharedDefect;
typedef struct {
    uint32_t magic, version, seq, pid;
    uint64_t hwnd;
    int ready, visible, machine, side, busy;
    DWORD gdi, user, handles;
    int count, state, has_frame, w, h, stride;
    uint32_t frame_seq;
    float working, private_mb;
    char model[512], title[256], event[256], defects_text[64];
    int blocks, insp_side, ms;
    uint32_t insp_seq;
    int channel, strip_w, strip_h, stored;
    char verdict[8], runner[32];
    SharedDefect defects[1024];
    u8 pixels[8192 * 2048];
} Shared;
#pragma pack(pop)
_Static_assert(sizeof(SharedDefect) == 52, "SHM defect packing");
static struct {
    HANDLE map, pipe;
    Shared *data;
    int len;
    bool connected;
    char line[16384];
    Uint64 next;
    const u8 *image;
    int start;
} ipc = {.pipe = INVALID_HANDLE_VALUE};

static void utf8(char *out, int n, Str text) {
    int len = (int)wcslen(text);
    out[0] = 0;
    if (len >= n)
        len = n - 1;
    while (len > 0) {
        int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, len, out, n - 1, NULL, NULL);
        if (size > 0) {
            out[size] = 0;
            break;
        }
        len--;
    }
}
static void publish(void) {
    Shared *s = ipc.data;
    if (!s)
        return;
    InterlockedIncrement((LONG *)&s->seq);
    s->ready = 1;
    s->visible = IsWindowVisible(app.hwnd);
    s->machine = R.machine;
    s->side = R.bot;
    s->busy = app.job != 0;
    HANDLE self = GetCurrentProcess();
    s->gdi = GetGuiResources(self, GR_GDIOBJECTS);
    s->user = GetGuiResources(self, GR_USEROBJECTS);
    GetProcessHandleCount(self, &s->handles);
    PROCESS_MEMORY_COUNTERS_EX mem = {.cb = sizeof(mem)};
    if (GetProcessMemoryInfo(self, (PROCESS_MEMORY_COUNTERS *)&mem, sizeof(mem))) {
        s->working = (float)mem.WorkingSetSize / 1048576;
        s->private_mb = (float)mem.PrivateUsage / 1048576;
    }
    wchar_t title[1600];
    GetWindowTextW(app.hwnd, title, LEN(title));
    utf8(s->title, LEN(s->title), title);
    Path model;
    if (*R.save || *R.source)
        fmt(model, L"%ls%ls", *R.save ? R.save : R.source, R.ati_format ? L".ati" : L".rcp");
    else
        fmt(model, L"%ls.rcp", R.name);
    utf8(s->model, LEN(s->model), model);
    utf8(s->event, LEN(s->event), app.status);
    Results *out = &app.results;
    s->state = app.job == 2 ? 1 : out->valid ? 2 : 0;
    s->count = out->n;
    s->blocks = out->blocks;
    s->ms = out->ms;
    s->insp_side = out->side == 2 ? 2 : 1 - out->side;
    s->insp_seq = app.insp_seq;
    s->channel = V.active;
    snprintf(s->defects_text, LEN(s->defects_text), "Defects : %d", out->n);
    strcpy(s->verdict, s->state == 1 ? "BUSY" : s->state == 2 ? (out->n ? "NG" : "OK") : "IDLE");
    strcpy(s->runner, "AOI offline");
    s->stored = min_i(out->n, 1024);
    for (int i = 0; i < s->stored; i++) {
        Defect *d = out->items + i;
        Box b = d->box;
        SharedDefect *item = &s->defects[i];
        *item = (SharedDefect){b.x, b.y, b.x + b.w - 1, b.y + b.h - 1, d->p};
        utf8(item->label, LEN(item->label), defect_names[d->rank]);
    }
    Image *im = app.img + V.active;
    s->has_frame = im->data != NULL;
    s->strip_w = im->w;
    s->strip_h = im->h;
    s->w = s->stride = min_i(im->w, 8192);
    s->h = min_i(im->h, 2048);
    int start = clamp(V.oy, 0, im->h - s->h);
    if (ipc.image != im->data || ipc.start != start || s->frame_seq != app.frame_seq) {
        for (int j = 0; j < s->h; j++)
            memcpy(s->pixels + j * s->w, im->data + (start + j) * im->w, s->w);
        ipc.image = im->data;
        ipc.start = start;
        s->frame_seq = app.frame_seq;
    }
    InterlockedIncrement((LONG *)&s->seq);
}
static bool io_ipc_open(void) {
    PSECURITY_DESCRIPTOR sd = NULL;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;GA;;;OW)", SDDL_REVISION_1, &sd, NULL))
        return false;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), sd, FALSE};
    ipc.map = CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, sizeof(Shared), SHM_NAME);
    if (!ipc.map || GetLastError() == ERROR_ALREADY_EXISTS) {
        LocalFree(sd);
        ipc_close();
        return false;
    }
    ipc.data = MapViewOfFile(ipc.map, FILE_MAP_WRITE, 0, 0, sizeof(Shared));
    ipc.pipe = CreateNamedPipeW(PIPE_NAME, PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_NOWAIT | PIPE_REJECT_REMOTE_CLIENTS,
                                1, 65536, 16384, 0, &sa);
    LocalFree(sd);
    if (!ipc.data || ipc.pipe == INVALID_HANDLE_VALUE) {
        ipc_close();
        return false;
    }
    ipc.data->magic = 0x414f4948;
    ipc.data->version = 2;
    ipc.data->pid = GetCurrentProcessId();
    ipc.data->hwnd = (uintptr_t)app.hwnd;
    publish();
    return true;
}
static void io_ipc_close(void) {
    if (ipc.data) {
        ipc.data->ready = 0;
        UnmapViewOfFile(ipc.data);
        ipc.data = NULL;
    }
    if (ipc.map) {
        CloseHandle(ipc.map);
        ipc.map = NULL;
    }
    if (ipc.pipe != INVALID_HANDLE_VALUE) {
        DisconnectNamedPipe(ipc.pipe);
        CloseHandle(ipc.pipe);
        ipc.pipe = INVALID_HANDLE_VALUE;
    }
}
typedef struct {
    const char *p;
    int depth;
    bool error;
} Json;
typedef struct {
    wchar_t method[80], path[1024], value[256], model[160];
    int id, machine, bot, side, image, dlg, control, cmd;
    bool show, side_named;
} Request;
static void space(Json *j) {
    while (isspace((unsigned char)*j->p))
        j->p++;
}
static bool consume(Json *j, char c) {
    space(j);
    if (*j->p != c)
        return false;
    j->p++;
    return true;
}
static unsigned hex4(Json *j) {
    unsigned v = 0;
    for (int k = 0; k < 4; k++) {
        int c = tolower((unsigned char)*j->p);
        if (!isxdigit(c)) {
            j->error = true;
            return 0;
        }
        v = v * 16 + (isdigit(c) ? c - '0' : c - 'a' + 10);
        j->p++;
    }
    return v;
}
// Decode a JSON string into UTF-16, validating paired surrogates and raw UTF-8.
static bool string(Json *j, wchar_t *out, int cap) {
    if (!consume(j, '"'))
        return false;
    int n = 0;
    while (*j->p && *j->p != '"') {
        if (n >= cap - 1 || (unsigned char)*j->p < 32)
            return false;
        if (*j->p == '\\') {
            char ch = *++j->p;
            if (!ch)
                return false;
            j->p++;
            if (ch == 'u') {
                unsigned u = hex4(j);
                if (!u || j->error || (u >= 0xdc00 && u <= 0xdfff))
                    return false;
                if (u >= 0xd800 && u <= 0xdbff) {
                    if (strncmp(j->p, "\\u", 2) || n >= cap - 2)
                        return false;
                    j->p += 2;
                    out[n++] = (wchar_t)u;
                    u = hex4(j);
                    if (u < 0xdc00 || u > 0xdfff)
                        return false;
                }
                out[n++] = (wchar_t)u;
            } else {
                const char *esc = "\"\\/bfnrt", *where = strchr(esc, ch);
                if (!where)
                    return false;
                out[n++] = L"\"\\/\b\f\n\r\t"[where - esc];
            }
        } else {
            const char *p = j->p;
            while ((unsigned char)*j->p >= 32 && *j->p != '\\' && *j->p != '"')
                j->p++;
            int len =
                MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p, (int)(j->p - p), out + n, cap - 1 - n);
            if (!len)
                return false;
            n += len;
        }
    }
    out[n] = 0;
    return consume(j, '"');
}
static bool parse(Json *j, Request *r) {
    if (++j->depth > 2 || !consume(j, '{'))
        return false;
    if (!consume(j, '}'))
        for (;;) {
            wchar_t key[80], v[1024];
            if (!string(j, key, LEN(key)) || !consume(j, ':'))
                return false;
            space(j);
            if (!wcscmp(key, L"params")) {
                if (!parse(j, r))
                    return false;
            } else {
                if (*j->p == '"') {
                    if (!string(j, v, LEN(v)))
                        return false;
                } else if (!strncmp(j->p, "true", 4)) {
                    COPY(v, L"1");
                    j->p += 4;
                } else if (!strncmp(j->p, "false", 5)) {
                    COPY(v, L"0");
                    j->p += 5;
                } else {
                    const char *a = j->p;
                    if (*j->p == '-')
                        j->p++;
                    if (!isdigit((unsigned char)*j->p))
                        return false;
                    while (isdigit((unsigned char)*j->p))
                        j->p++;
                    if (j->p - a > 10)
                        return false;
                    int n = MultiByteToWideChar(CP_UTF8, 0, a, (int)(j->p - a), v, LEN(v));
                    v[n] = 0;
                }
                int n = _wtoi(v);
#define KEY(x) (!wcscmp(key, L##x))
                if (KEY("name") || KEY("method") || KEY("command"))
                    COPY(r->method, v);
                else if (KEY("path"))
                    COPY(r->path, v);
                else if (KEY("value"))
                    COPY(r->value, v);
                else if (KEY("model"))
                    COPY(r->model, v);
                else if (KEY("id"))
                    r->id = n;
                else if (KEY("machine") || KEY("machine_id"))
                    r->machine = n;
                else if (KEY("bot") || KEY("side_id"))
                    r->bot = !!n;
                else if (KEY("side")) {
                    r->side_named = true;
                    if (!_wcsicmp(v, L"Pad"))
                        r->side = 0;
                    else if (!_wcsicmp(v, L"PSR"))
                        r->side = 1;
                    else if (!_wcsicmp(v, L"ReInsp"))
                        r->side = 2;
                    else {
                        if (wcslen(v) != 1 || v[0] < '0' || v[0] > '2')
                            return false;
                        r->side_named = false;
                        r->side = n;
                    }
                } else if (KEY("image_idx"))
                    r->image = n;
                else if (KEY("dlg") || KEY("dialog_id"))
                    r->dlg = n;
                else if (KEY("control") || KEY("control_id"))
                    r->control = n;
                else if (KEY("cmd") || KEY("command_id"))
                    r->cmd = n;
                else if (KEY("show") || KEY("visible") || KEY("open"))
                    r->show = !!n;
#undef KEY
            }
            if (consume(j, '}'))
                break;
            if (!consume(j, ','))
                return false;
        }
    j->depth--;
    return true;
}

static bool invoke(const Request *r, wchar_t result[1600]) {
    Str name = r->method;
    GetWindowTextW(app.hwnd, result, 1600);
    if (!wcscmp(name, L"ping"))
        return SendMessageTimeoutW(app.hwnd, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 300, NULL) != 0;
    if (!wcscmp(name, L"show_native")) {
        app.headless = !r->show;
        SDL_ShowCursor(SDL_ENABLE);
        if (r->show)
            SDL_ShowWindow(app.window);
        else
            SDL_HideWindow(app.window);
        return true;
    }
    if (!wcscmp(name, L"quit_engine")) {
        if (R.dirty && R.opened && !recipe_save(&R, NULL, 0))
            return false;
        app.quit = true;
        return true;
    }
    if (app.job || r->side < 0 || r->side > 2)
        return false;
    if (!wcscmp(name, L"open_model")) {
        if (r->machine < 1 || r->machine > 20 || R.dirty)
            return false;
        int demo = -1;
        if (!*r->path) {
            if (!*r->model)
                demo = 0;
            for (int i = 0; i < 4; i++)
                if (!_wcsicmp(r->model, demos[i]))
                    demo = i;
            if (demo < 0)
                return false;
        } else if (r->path[1] != L':' || r->path[2] != L'\\')
            return false;
        if (!change_model(r->path, demo, r->machine, r->bot))
            return false;
        GetWindowTextW(app.hwnd, result, 1600);
        return wcsstr(result, R.name) != NULL;
    }
    if (!wcscmp(name, L"load_image") || !wcscmp(name, L"trigger_insp")) {
        if (r->image < 0 || r->image >= R.passes)
            return false;
        bool inspect_now = !wcscmp(name, L"trigger_insp");
        int side = inspect_now && !r->side_named && r->side != 2 ? 1 - r->side : r->side;
        start_job(side, inspect_now);
        if (app.job) {
            app.edit_num = r->image;
            if (inspect_now && app.loaded && side == app.side)
                V.active = r->image;
        }
        return app.job != 0;
    }
    if (!wcscmp(name, L"trigger_teach")) {
        if (!app.loaded)
            return false;
        if (r->show)
            return open_dialog(111, 32944) != NULL;
        Dialog *d = find_dialog(111);
        if (d)
            DestroyWindow(d->hwnd);
        return true;
    }
    if (!wcscmp(name, L"read_dlg_values") || !wcscmp(name, L"write_dlg_value")) {
        if (!lookup(r->dlg) || r->dlg == 327 || r->control < 1 || r->control >= 9000)
            return false;
        Dialog *d = find_dialog(r->dlg);
        if (!d)
            d = open_dialog(r->dlg, 0);
        if (!d)
            return false;
        HWND child = GetDlgItem(d->hwnd, r->control);
        if (!child)
            return false;
        wchar_t cls[80];
        GetClassNameW(child, cls, LEN(cls));
        bool check = !_wcsicmp(cls, L"BUTTON"), combo = !_wcsicmp(cls, L"COMBOBOX");
        if (!wcscmp(name, L"write_dlg_value")) {
            if (combo) {
                if (SendMessageW(child, CB_SETCURSEL, _wtoi(r->value), 0) == CB_ERR)
                    return false;
                SendMessageW(d->hwnd, WM_COMMAND, MAKEWPARAM(r->control, CBN_SELCHANGE), (LPARAM)child);
                child = GetDlgItem(d->hwnd, r->control);
            } else if (check) {
                int type = GetWindowLongW(child, GWL_STYLE) & BS_TYPEMASK;
                if (type != BS_AUTOCHECKBOX && type != BS_RADIOBUTTON)
                    return false;
                if (checked(d, r->control) != !!_wtoi(r->value))
                    SendMessageW(child, BM_CLICK, 0, 0);
            } else if (!_wcsicmp(cls, L"EDIT") && !(GetWindowLongW(child, GWL_STYLE) & ES_READONLY) &&
                       !wcspbrk(r->value, L"\r\n"))
                SetWindowTextW(child, r->value);
            else
                return false;
        }
        if (check)
            swprintf(result, 1600, L"%d", checked(d, r->control));
        else if (combo)
            swprintf(result, 1600, L"%d", (int)SendMessageW(child, CB_GETCURSEL, 0, 0));
        else
            GetWindowTextW(child, result, 1600);
        return true;
    }
    if (!wcscmp(name, L"click_menu")) {
        bool valid = false;
        for (int i = 0; menu_items[i].level >= 0; i++)
            if (menu_items[i].id == r->cmd)
                valid = true;
        for (int i = 0; toolbar[i].id != -2; i++)
            if (toolbar[i].id == r->cmd)
                valid = true;
        if (!valid || r->cmd <= 0)
            return false;
        PostMessageW(app.hwnd, WM_COMMAND, r->cmd, 0);
        return true;
    }
    if (!wcscmp(name, L"save_recipe")) {
        if (!recipe_save(&R, NULL, 0))
            return false;
        swprintf(result, 1600, L"%ls%ls", R.save, R.ati_format ? L".ati" : L".rcp");
        menu_refresh();
        update_title();
        return true;
    }
    if (!wcscmp(name, L"parity_check")) {
        int eng_def = -1;
        wchar_t msg[1024] = {0};
        bool ok = engine_bridge_run_parity(&R, app.side, &eng_def, msg, LEN(msg));
        swprintf(result, 1600, L"aoistudio=%d engine=%d %ls", app.results.n, eng_def, msg);
        return ok;
    }
    if (!wcscmp(name, L"wheel_at")) {
        int delta = r->cmd != 0 ? r->cmd : 120;
        Dialog *teach = find_dialog(111);
        if (teach && teach->canvas) {
            canvas_input(teach, WM_MOUSEWHEEL, r->dlg, r->control, delta);
            swprintf(result, 1600, L"teach_zoom=%.2fX p0=%.2f p1=%.2f",
                     view_pzoom(&teach->view, teach->view.active),
                     view_pzoom(&teach->view, 0), view_pzoom(&teach->view, 1));
        } else {
            pointer_event(WM_MOUSEWHEEL, r->dlg, r->control, delta);
            swprintf(result, 1600, L"zoom=%.2fX p0=%.2f p1=%.2f",
                     view_pzoom(&V, V.active), view_pzoom(&V, 0), view_pzoom(&V, 1));
        }
        return true;
    }
    if (!wcscmp(name, L"pane_zooms")) {
        Dialog *teach = find_dialog(111);
        View *v = teach ? &teach->view : &V;
        swprintf(result, 1600, L"active=%d p0=%.3f p1=%.3f p2=%.3f", v->active,
                 view_pzoom(v, 0), view_pzoom(v, 1), view_pzoom(v, 2));
        return true;
    }
    if (!wcscmp(name, L"open_ip_setting")) {
        int sd = r->side_named ? clamp(r->side, 0, 2) : clamp(app.side, 0, 2);
        aoi_open_for_side(32874, sd, -1);
        Dialog *ip = find_dialog(180);
        if (!ip) {
            swprintf(result, 1600, L"loading side=%d", sd);
            return app.job != 0;
        }
        swprintf(result, 1600, L"dlg=180 side=%d ipset=%d y0=%d ncc=%.3f dx=%d dy=%d", ip->side,
                 R.ipset_side[ip->side], R.ipd_side[ip->side][3], ip->ip_ncc,
                 R.passes > 1 ? R.dx[1] : 0, R.passes > 1 ? R.dy[1] : 0);
        return true;
    }
    if (!wcscmp(name, L"open_cmd")) {
        if (r->cmd <= 0)
            return false;
        command(r->cmd);
        int open_id = find_dialog(192) ? 192 : find_dialog(227) ? 227 : find_dialog(180) ? 180 : find_dialog(111) ? 111 : 0;
        swprintf(result, 1600, L"cmd=%d opened=%d", r->cmd, open_id);
        return true;
    }
    if (!wcscmp(name, L"dlg_click")) {
        Dialog *d = find_dialog(r->dlg);
        if (!d)
            return false;
        HWND ch = GetDlgItem(d->hwnd, r->control);
        if (!ch)
            return false;
        SendMessageW(ch, BM_CLICK, 0, 0);
        swprintf(result, 1600, L"clicked dlg=%d ctrl=%d busy=%d", r->dlg, r->control, app.job != 0);
        return true;
    }
    if (!wcscmp(name, L"ip_info")) {
        Dialog *ip = find_dialog(180);
        if (!ip)
            return false;
        swprintf(result, 1600, L"side=%d y0=%d y1=%d ncc=%.3f dx=%d dy=%d", ip->side,
                 R.ipd_side[ip->side][3], R.ipd_side[ip->side][5], ip->ip_ncc,
                 R.passes > 1 ? R.dx[1] : 0, R.passes > 1 ? R.dy[1] : 0);
        return true;
    }
    if (!wcscmp(name, L"close_dlgs")) {
        close_dialogs();
        swprintf(result, 1600, L"closed");
        return true;
    }
    if (!wcscmp(name, L"refine_ip")) {
        Dialog *ip = find_dialog(180);
        if (!ip)
            return false;
        SendMessageW(ip->hwnd, WM_COMMAND, MAKEWPARAM(7601, BN_CLICKED), (LPARAM)GetDlgItem(ip->hwnd, 7601));
        swprintf(result, 1600, L"ncc=%.3f", ip->ip_ncc);
        return true;
    }
    if (!wcscmp(name, L"apply_ip")) {
        Dialog *ip = find_dialog(180);
        if (!ip)
            return false;
        SendMessageW(ip->hwnd, WM_COMMAND, MAKEWPARAM(1, BN_CLICKED), (LPARAM)GetDlgItem(ip->hwnd, 1));
        swprintf(result, 1600, L"ipset=%d dx=%d dy=%d", R.ipset,
                 R.passes > 1 ? R.dx[1] : 0, R.passes > 1 ? R.dy[1] : 0);
        return R.ipset != 0;
    }
    return false;
}
static void respond(void) {
    Json j = {ipc.line};
    Request r = {.show = true, .machine = R.machine, .bot = R.bot};
    wchar_t text[1600] = {0};
    bool valid = parse(&j, &r);
    space(&j);
    bool ok = valid && !*j.p && !j.error && invoke(&r, text);
    if (!ok)
        copystr(text, 1600, app.job ? L"busy" : L"invalid request or unavailable state");
    char raw[6800], escaped[14600], buf[15000];
    utf8(raw, LEN(raw), text);
    int n = 0;
    for (char *p = raw; *p; p++) {
        if (*p == '"' || *p == '\\')
            escaped[n++] = '\\';
        escaped[n++] = (unsigned char)*p < 32 ? ' ' : *p;
    }
    escaped[n] = 0;
    publish();
    int len = snprintf(
        buf, LEN(buf), "{\"jsonrpc\":\"2.0\",\"id\":%d,\"ok\":%s,\"%s\":\"%s\",\"busy\":%d,\"defects\":%d}\n",
        r.id, ok ? "true" : "false", ok ? "result" : "error", escaped, app.job != 0, app.results.n);
    DWORD sent = 0;
    if (!WriteFile(ipc.pipe, buf, len, &sent, NULL) || sent != (DWORD)len)
        ipc.connected = false;
}
static void io_ipc_poll(void) {
    if (!ipc.data)
        return;
    Uint64 now = SDL_GetTicks64();
    if (now >= ipc.next) {
        publish();
        ipc.next = now + 50;
    }
    if (!ipc.connected) {
        if (!ConnectNamedPipe(ipc.pipe, NULL)) {
            DWORD e = GetLastError();
            if (e == ERROR_NO_DATA)
                DisconnectNamedPipe(ipc.pipe);
            if (e != ERROR_PIPE_CONNECTED)
                return;
        }
        ipc.connected = true;
        ipc.len = 0;
    }
    char chunk[2048];
    DWORD read = 0;
    if (!ReadFile(ipc.pipe, chunk, sizeof(chunk), &read, NULL)) {
        if (GetLastError() != ERROR_NO_DATA)
            ipc.connected = false;
    } else
        for (DWORD i = 0; i < read; i++) {
            if (chunk[i] == '\n') {
                ipc.line[ipc.len] = 0;
                respond();
                ipc.len = 0;
            } else if (ipc.len < LEN(ipc.line) - 1 && chunk[i])
                ipc.line[ipc.len++] = chunk[i];
            else {
                ipc.connected = false;
                break;
            }
        }
    if (!ipc.connected)
        DisconnectNamedPipe(ipc.pipe);
}
extern void aoi_link_register_host(AoiHost *h);
extern void aoi_bridge_register_host(AoiHost *h);
void aoi_io_register_host(void) {
    AoiHost *h = aoi_host_ptr();
    h->ipc_open = io_ipc_open;
    h->ipc_close = io_ipc_close;
    h->ipc_poll = io_ipc_poll;
    aoi_link_register_host(h);
    aoi_bridge_register_host(h);
}
