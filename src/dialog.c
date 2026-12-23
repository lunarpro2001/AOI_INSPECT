#include "aoi.h"
#include <shlobj.h>
#include <string.h>

static const int queues[20] = {2217, 2219, 2221, 2223, 2225, 2227, 2229, 2231, 2233, 2235,
                               2237, 2239, 2241, 2243, 2245, 2247, 2265, 2268, 2271, 2273};
static const int sources[12] = {1189, 1190, 1191, 1192, 1049, 1050, 1051, 1052, 1053, 1054, 3811, 3812};
static const int targets[12] = {1193, 1194, 1195, 1196, 1055, 1056, 1057, 1058, 1059, 1060, 3817, 3818};
static const int guide[24] = {1163, 1168, 1164, 1169, 1165, 1170, 1166, 1171, 1167, 1172, 1173, 1174,
                              1175, 1176, 1177, 1178, 1179, 1180, 1181, 1182, 1183, 1184, 1185, 1186};
static const int sin_fields[7] = {1028, 1030, 1033, 1032, 1020, 1034, 1029};
static int sin_index(int i) {
    return i == 6 ? 76 : 1 + i;
}
static bool is_canvas(int id) {
    return id == 111 || id == 147 || id == 154 || id == 175 || id == 180 || id == 372;
}
static bool is_view(int id) {
    return id == 107 || id == 106 || id == 134 || id == 255;
}
static Dialog *ui_find_dialog(int id) {
    for (Dialog *d = app.dialogs; d; d = d->next)
        if (d->id == id)
            return d;
    return NULL;
}
static void ui_close_dialogs(void) {
    while (app.dialogs)
        DestroyWindow(app.dialogs->hwnd);
}
static void destroy_children(Dialog *d) {
    for (HWND child = GetWindow(d->hwnd, GW_CHILD); child;) {
        HWND next = GetWindow(child, GW_HWNDNEXT);
        if (child != d->tab && child != d->canvas)
            DestroyWindow(child);
        child = next;
    }
}
static HWND ui_widget(Dialog *d, Str cls, int id, Str text, DWORD style, int x, int y, int w, int h) {
    bool edit = !wcscmp(cls, L"EDIT"), list = !wcscmp(cls, L"LISTBOX");
    HWND child = CreateWindowExW(edit || list ? WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | WS_VISIBLE | style,
                                 x, y, w, h, d->hwnd, (HMENU)(INT_PTR)id, app.instance, NULL);
    if (child && ((style & BS_TYPEMASK) == BS_GROUPBOX) && !wcscmp(cls, L"BUTTON"))
        SetWindowPos(child, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (child)
        SendMessageW(child, WM_SETFONT, (WPARAM)(d->font ? d->font : app.font), TRUE);
    return child;
}
static int ui_field_int(Dialog *d, int id) {
    wchar_t buf[64] = {0};
    GetDlgItemTextW(d->hwnd, id, buf, LEN(buf));
    return clamp(_wtoi(buf), -1000000, 1000000);
}
static void ui_set_int(Dialog *d, int id, int n) {
    SetDlgItemInt(d->hwnd, id, (UINT)n, TRUE);
}
static bool ui_checked(Dialog *d, int id) {
    return IsDlgButtonChecked(d->hwnd, id) == BST_CHECKED;
}
static int radio_group(Dialog *d, int id) {
    switch (d->page) {
        case 150:
            return id >= 2318;
        case 292:
            for (int i = 0; i < 20; i++)
                if (queues[i] == id || queues[i] + 1 == id)
                    return i;
            break;
        case 235:
            for (int i = 0; i < 12; i++)
                if (sources[i] == id)
                    return 1;
            break;
        case 192:
            if (id == 1340 || id == 1341 || id == 2849)
                return 1;
            return 0;
        case 111:
            if (id >= 1159 && id <= 1162)
                return 1;
            if (id == 1219 || id == 1220 || id == 1227)
                return 2;
            if (id >= 2857 && id <= 2860)
                return 3;
            if (id == 1640 || id == 2328)
                return 4;
            break;
    }
    return 0;
}
static void ui_radio(Dialog *d, int id) {
    int group = radio_group(d, id);
    for (HWND ch = GetWindow(d->hwnd, GW_CHILD); ch; ch = GetWindow(ch, GW_HWNDNEXT)) {
        if ((GetWindowLongPtrW(ch, GWL_STYLE) & BS_TYPEMASK) != BS_RADIOBUTTON)
            continue;
        wchar_t cls[40];
        GetClassNameW(ch, cls, LEN(cls));
        if (_wcsicmp(cls, L"Button"))
            continue;
        int n = GetDlgCtrlID(ch);
        if (radio_group(d, n) == group)
            SendMessageW(ch, BM_SETCHECK, n == id ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}
static void extents(const Template *t, int *w, int *h, int *shift) {
    *w = t->w;
    *h = t->h;
    *shift = 0;
    for (int j = 0; j < t->n; j++) {
        const Control *c = &controls[t->start + j];
        if (t->id == 116 && c->id == 1022)
            continue;
        *w = max_i(*w, c->x + c->w + 5);
        *h = max_i(*h, c->y + (c->type == CT_COMBO ? 15 : c->h) + 5);
        *shift = max_i(*shift, -c->y);
    }
    *h += *shift;
}
static void combo_add(HWND cb, Str s) {
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)s);
}
static int default_value(int page, int id) {
    if (page == 114 && (id == 1000 || id == 1007 || id == 1010))
        return 1;
    if (page == 114 && id == 1096)
        return 24;
    if (page == 114 && id == 1095)
        return MAX_NG;
    if (page == 195 && (id == 1955 || id == 1547 || id == 1046 || id == 1023))
        return 1;
    if (page == 195 && id == 1337)
        return 92;
    if (page == 195 && (id == 1086 || id == 1159))
        return 256;
    if (page == 195 && id == 1344)
        return 200;
    if (page == 232 && id == 2295)
        return 2;
    if (page == 134 && id == 1022)
        return 1;
    if (page == 116 && id == 1173)
        return 1;
    if (page == 296 &&
        (id == 2287 || id == 2288 || (id >= 2274 && id <= 2280) || id == 1020 || id == 1021 || id == 1027))
        return 128;
    if (page == 360 && id == 2827)
        return 90;
    return tolerance_default(page, id);
}
static void create_control(Dialog *d, const Control *c, double sx, double sy, int left, int top) {
    int x = left + (int)round(max_i(0, c->x) * sx), y = top + (int)round(c->y * sy);
    int w = max_i(9, (int)round(c->w * sx)), h = max_i(12, (int)round(c->h * sy)), id = c->id;
    int page = d->page;
    Str text = c->text, cls = L"STATIC";
    DWORD style = 0;
    HWND child;
    wchar_t val[96];
    fmt(val, L"%d", default_value(page, id));
    if (page == 116 && id == 1022) {
        x = left + 8;
        y = top + (int)(sy * 152);
        w = 100;
    }
    if (page == 116 && ((id >= 1017 && id <= 1019) || (id >= 1025 && id <= 1027))) {
        cls = L"STATIC";
        style = SS_CENTER | SS_CENTERIMAGE;
        text = L".";
    } else
        switch (c->type) {
            case CT_GROUPBOX:
                cls = L"BUTTON";
                style = BS_GROUPBOX;
                break;
            case CT_CHECKBOX:
            case CT_RADIO:
            case CT_BUTTON:
                cls = L"BUTTON";
                style = WS_TABSTOP | (c->type == CT_CHECKBOX ? BS_AUTOCHECKBOX
                                      : c->type == CT_RADIO  ? BS_RADIOBUTTON
                                      : id == 1              ? BS_DEFPUSHBUTTON
                                                             : BS_PUSHBUTTON);
                if (c->type != CT_BUTTON)
                    h = max_i(15, h);
                break;
            case CT_EDIT: {
                cls = L"EDIT";
                bool multiline = c->h > 28;
                style = WS_TABSTOP | (multiline ? ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN
                                                : ES_AUTOHSCROLL | ES_CENTER);
                if (is_view(page))
                    style |= ES_READONLY;
                if (page == 327)
                    style |= ES_PASSWORD;
                bool blank =
                    page == 327 || page == 243 || page == 262 || page == 132 || is_view(page) || page == 143;
                text = page == 327 ? L"" : value(&R, page, id, blank ? L"" : val);
                h = max_i(16, h);
                break;
            }
            case CT_COMBO:
                cls = L"COMBOBOX";
                style = WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL;
                h = 220;
                break;
            case CT_LISTVIEW:
            case CT_LIST:
                cls = L"LISTBOX";
                style = WS_TABSTOP | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY;
                break;
            case CT_SPIN:
                cls = UPDOWN_CLASSW;
                style = UDS_ARROWKEYS | UDS_AUTOBUDDY | UDS_SETBUDDYINT;
                break;
            case CT_TAB:
                cls = WC_TABCONTROLW;
                style = WS_TABSTOP;
                break;
            default:
                style = (page == 272 ? SS_CENTER | SS_NOTIFY : SS_LEFT) | SS_CENTERIMAGE;
                if (*text && page != 272 && c->type == CT_STATIC) {
                    const Template *t = lookup(page);
                    for (int j = 0; j < t->n; j++) {
                        const Control *ck = controls + t->start + j;
                        if ((ck->type == CT_CHECKBOX || ck->type == CT_RADIO) && !*ck->text &&
                            ck->x >= c->x - 2 && ck->x <= c->x + 22 && ck->y >= c->y - 3 && ck->y <= c->y + 8) {
                            int pad = (int)round((ck->x - c->x + ck->w) * sx) + 3;
                            if (pad > 0 && pad < w - 10) {
                                x += pad;
                                w -= pad;
                            }
                            break;
                        }
                    }
                }
                if (page == 143 && (id == 1004 || id == 1005))
                    style = SS_OWNERDRAW;
                if (page == 169 && c->x == 161 && (c->y == 26 || c->y == 74) && !wcscmp(text, L"%"))
                    text = L"GV";
                if (page == 296 && id == 2281)
                    style = SS_OWNERDRAW;
                if (page == 100) {
                    if (!wcscmp(text, L"Button"))
                        text = L"AOI";
                    else if (c->y == 28)
                        text = L"Offline teach and optical inspection";
                    else if (c->y == 13)
                        text = L"AOI Inspection Studio";
                }
                if (page == 272 && R.bot && id == 2169)
                    text = L"Top";
                break;
        }
    child = widget(d, cls, id, text, style, x, y, w, h);
    if (!child)
        return;
    if (c->type == CT_COMBO) {
        if (page == 334) {
            Str names[] = {L"Edge line", L"SPM",         L"SPM II", L"LPR",
                           L"PSR mask",  L"PSR mask II", L"Fence",  L"ViaHole"};
            for (int i = 0; i < LEN(names); i++)
                combo_add(child, names[i]);
        } else
            for (int i = 0; i < 16; i++) {
                wchar_t item[12];
                fmt(item, L"%d", i);
                combo_add(child, item);
            }
        SendMessageW(child, CB_SETCURSEL, number(&R, page, id, 0), 0);
    }
    if (c->type == CT_CHECKBOX || c->type == CT_RADIO)
        SendMessageW(child, BM_SETCHECK, number(&R, page, id, default_value(page, id)) ? 1 : 0, 0);
    if (c->type == CT_EDIT && !is_view(page))
        SendMessageW(child, EM_SETLIMITTEXT, page == 262 ? 4096 : page == 243 ? 900 : 95, 0);
}
static void generic(Dialog *d, int left, int top, int width, int height) {
    const Template *t = lookup(d->page);
    if (!t)
        return;
    int w, h, shift;
    extents(t, &w, &h, &shift);
    double sx = (double)width / max_i(1, w), sy = (double)height / max_i(1, h);
    if (d->id == 179) {
        sx = fmin(2.25, sx);
        sy = fmin(1.8, sy);
    }
    top += (int)round(shift * sy);
    for (int pass = 0; pass < 3; pass++)
        for (int j = 0; j < t->n; j++) {
            const Control *c = controls + t->start + j;
            int layer = c->type == CT_GROUPBOX ? 0 : c->type == CT_STATIC ? 1 : 2;
            if (layer == pass)
                create_control(d, c, sx, sy, left, top);
        }
    tolerance_units(d, 0);
    if (!t->n) {
        widget(d, L"STATIC", -1, L"No controls in the supplied offline template.", SS_CENTER, 8, 15, width - 16,
               25);
        widget(d, L"BUTTON", 1, L"Close", BS_PUSHBUTTON | WS_TABSTOP, width / 2 - 40, height - 33, 80, 24);
    }
}
static void list_add(HWND box, Str text, int key) {
    LRESULT row = SendMessageW(box, LB_ADDSTRING, 0, (LPARAM)text);
    if (row >= 0)
        SendMessageW(box, LB_SETITEMDATA, row, key);
}
static int list_key(HWND list) {
    int i = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
    return i < 0 ? -1 : (int)SendMessageW(list, LB_GETITEMDATA, i, 0);
}
static void atlas_fill(Dialog *d) {
    wchar_t search[128], line[512];
    GetDlgItemTextW(d->hwnd, 7001, search, LEN(search));
    CharLowerBuffW(search, (DWORD)wcslen(search));
    HWND list = GetDlgItem(d->hwnd, 7002);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (int j = 0; j < 159; j++) {
        const Template *t = templates + j;
        fmt(line, L"  [%03d]    %ls       ·    %d × %d    (%d controls)", t->id, t->name, t->w, t->h, t->n);
        wchar_t key[512];
        COPY(key, line);
        CharLowerBuffW(key, (DWORD)wcslen(key));
        if (!*search || wcsstr(key, search))
            list_add(list, line, t->id);
    }
    SendMessageW(list, LB_SETCURSEL, 0, 0);
}
static void picker_dir(Path dir) {
    swprintf(dir, PATH_CAP, L"%ls\\Data\\ST%02d", app.work, app.station);
    Path branch;
    path_join(branch, dir, app.bot ? L"Bot" : L"Top");
    if (GetFileAttributesW(branch) != INVALID_FILE_ATTRIBUTES)
        copystr(dir, PATH_CAP, branch);
}
static void picker(Dialog *d) {
    Path dir;
    picker_dir(dir);
    int w = d->w;
    if (d->command == 57604) {
        widget(d, L"STATIC", -1, L"Save a new copy in Workspace\\Sandbox", SS_LEFT, 12, 12, w - 24, 20);
        widget(d, L"EDIT", 7001, R.name, ES_AUTOHSCROLL | WS_TABSTOP, 12, 39, w - 24, 24);
        widget(d, L"BUTTON", 1, L"Save", BS_DEFPUSHBUTTON | WS_TABSTOP, w - 190, 79, 80, 26);
        widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, w - 100, 79, 88, 26);
        return;
    }
    HWND edit = widget(d, L"EDIT", 7001, d->id == ATLAS ? L"" : dir,
                       ES_AUTOHSCROLL | WS_TABSTOP | (d->id == ATLAS ? 0 : ES_READONLY), 12, 12, w - 24, 24);
    HWND list = widget(d, L"LISTBOX", 7002, L"", WS_TABSTOP | LBS_NOTIFY | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                       12, 44, w - 24, d->h - 97);
    if (d->id == ATLAS) {
        SendMessageW(edit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Filter by ID or title...");
        atlas_fill(d);
    } else {
        Str desc[] = {L"2-Pass Standard Substrate", L"2-Pass High-Density Pad", L"3-Pass Multi-Block Array",
                      L"Recipe Only (No Images)"};
        for (int i = 0; i < 4; i++) {
            wchar_t s[256];
            fmt(s, L"  %ls.rcp      |    %ls     [Sample]", demos[i], desc[i]);
            list_add(list, s, i);
        }
        Path dirs[3] = {0};
        int ndirs = 0;
        COPY(dirs[ndirs++], dir);
        if (*app.ati_root) {
            fmt(dirs[ndirs], L"%ls\\Data\\M%dV2", app.ati_root, app.station);
            if (GetFileAttributesW(dirs[ndirs]) != INVALID_FILE_ATTRIBUTES)
                ndirs++;
            fmt(dirs[ndirs], L"%ls\\Data\\M%d", app.ati_root, app.station);
            if (ndirs < 3 && GetFileAttributesW(dirs[ndirs]) != INVALID_FILE_ATTRIBUTES)
                ndirs++;
        }
        for (int di = 0; di < ndirs; di++) {
            Path pattern;
            path_join(pattern, dirs[di], L"*");
            WIN32_FIND_DATAW fi;
            HANDLE h = FindFirstFileW(pattern, &fi);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (fi.cFileName[0] == L'.')
                        continue;
                    Path path;
                    if (fi.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                        fmt(path, L"%ls\\%ls\\%ls.ati", dirs[di], fi.cFileName, fi.cFileName);
                        if (!exists(path))
                            fmt(path, L"%ls\\%ls\\%ls.rcp", dirs[di], fi.cFileName, fi.cFileName);
                    } else
                        path_join(path, dirs[di], fi.cFileName);
                    Str dot = wcsrchr(path, L'.');
                    if (is_recipe_ext(dot) && exists(path))
                        list_add(list, path, 4);
                } while (FindNextFileW(h, &fi));
                FindClose(h);
            }
        }
        SendMessageW(list, LB_SETCURSEL, max_i(0, R.demo), 0);
        widget(d, L"BUTTON", 7003, L"Browse...", WS_TABSTOP, 12, d->h - 40, 100, 26);
        widget(d, L"BUTTON", 7004, L"Mode...", WS_TABSTOP, 120, d->h - 40, 80, 26);
    }
    widget(d, L"BUTTON", 1, L"Open", BS_DEFPUSHBUTTON | WS_TABSTOP, w - 190, d->h - 40, 80, 26);
    widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, w - 100, d->h - 40, 88, 26);
}

static void cover(Dialog *d) {
    int w = d->w - 60;
    wchar_t text[1600];
    fmt(text,
        L"AOI Inspection Studio     /     %ls\r\n\r\nST%02d   %ls       Mode-%lc       %ls       %ls\r\n\r\n"
        L"Model       %ls.rcp\r\nImage       %ls      %d passes     %d × %d\r\n"
        L"Geometry   %d blocks     %d rows × %d columns     pitch %d × %d\r\n"
        L"Results      %d defects      %d blocks      %d ms\r\n\r\n"
        L"Source      %ls\r\n\r\nSandbox   %ls",
        app.ko ? L"KO" : L"EN", R.machine, R.bot ? L"Bot" : L"Top", L'A' + R.optics, presets[app.preset],
        app.role, R.name, side_names[app.side], R.passes, R.vw, R.vh, R.sin[1], R.sin[4], R.sin[3], R.sin[5],
        R.sin[6], app.results.n, app.results.blocks, app.results.ms,
        R.demo >= 0 ? L"Built-in offline sample" : R.source, *R.save ? R.save : app.sandbox);
    widget(d, L"STATIC", 7101, text, SS_LEFT | SS_NOPREFIX, 30, 55, w, 262);
    widget(d, L"BUTTON", 7102, L"Open model...", WS_TABSTOP, 30, 330, 126, 26);
    widget(d, L"BUTTON", 7103, L"Load image...", WS_TABSTOP, 166, 330, 126, 26);
    widget(d, L"BUTTON", 7104, L"Teach image...", WS_TABSTOP, 302, 330, 126, 26);
    widget(d, L"BUTTON", 7105, L"Mode...", WS_TABSTOP, 438, 330, 96, 26);
    widget(d, L"BUTTON", 7106, L"Save to sandbox", WS_TABSTOP, 544, 330, 126, 26);
    widget(d, L"BUTTON", 7107, L"Extended parameters...", WS_TABSTOP, 30, 366, 178, 26);
    widget(d, L"BUTTON", 7108, L"Stitched overview (F4)", WS_TABSTOP, 218, 366, 178, 26);
    widget(
        d, L"STATIC", -1,
        L"Ctrl+O  Open      Ctrl+L  Load image      Ctrl+T  Teach      F5  One cycle      Ctrl+S  Save\r\n\r\n"
        L"Drag a rectangle to select an ROI. Scroll to move, Ctrl + wheel to zoom, middle-drag to pan.\r\n"
        L"Drop image files onto a channel or drop a .rcp to open a recipe. F1 opens the dialog index.",
        SS_LEFT, 30, 410, w, 94);
}
static void control_page(Dialog *d, int index) {
    d->init = true;
    bool visible = IsWindowVisible(d->hwnd);
    if (visible)
        SendMessageW(d->hwnd, WM_SETREDRAW, FALSE, 0);
    destroy_children(d);
    d->page = tabs[index].id;
    if (!index)
        cover(d);
    else
        generic(d, 12, 38, d->w - 24, d->h - 83);
    widget(d, L"BUTTON", 7200, L"Save", WS_TABSTOP, d->w / 2 - 105, d->h - 34, 96, 25);
    widget(d, L"BUTTON", 7201, L"Close", WS_TABSTOP, d->w / 2 + 8, d->h - 34, 96, 25);
    if (visible)
        SendMessageW(d->hwnd, WM_SETREDRAW, TRUE, 0);
    d->init = false;
    RedrawWindow(d->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE);
}
static void init_controls(Dialog *d) {
    int id = d->id;
    HWND h = d->hwnd;
    switch (id) {
        case 150:
            radio(d, 2297 + R.machine);
            radio(d, 2318 + R.bot);
            break;
        case 227:
            radio(d, app.side == 0 ? 1340 : app.side == 1 ? 1341 : 2849);
            SetDlgItemTextW(h, 1340, R.bot ? L"Top side" : L"Pad side");
            SetDlgItemTextW(h, 1341, R.bot ? L"Bot side" : L"PSR side");
            break;
        case 192:
            for (int i = 0; i < 12; i++)
                EnableWindow(GetDlgItem(h, sources[i]), i < R.passes);
            radio(d, 2833);
            radio(d, app.side == 0 ? 1340 : app.side == 1 ? 1341 : 2849);
            SetDlgItemTextW(h, 1340, R.bot ? L"Top" : L"Pad");
            SetDlgItemTextW(h, 1341, R.bot ? L"Bot" : L"PSR");
            break;
        case 292:
            for (int i = 0; i < 20; i++)
                radio(d, queues[i] + !!R.threads[i]);
            break;
        case 146:
            for (int j = 0; j < 7; j++)
                set_int(d, sin_fields[j], R.sin[sin_index(j)]);
            for (int j = 0; j < 12; j++) {
                int edit = j < 10 ? 1035 + j * 2 : 3813 + (j - 10) * 2;
                set_int(d, edit, number(&R, 146, edit, j < R.passes ? R.sin[4] : 0));
                set_int(d, edit + 1, R.sin[64 + j]);
            }
            break;
        case 178:
            for (int j = 0; j < 24; j++)
                set_int(d, guide[j], R.guide[j]);
            break;
        case 235:
            radio(d, sources[V.active]);
            radio(d, targets[(V.active + 1) % max_i(1, image_count())]);
            break;
        case 270:
            table_init(d);
            break;
        case 275:
            viewer_init(d);
            break;
        case 334:
            d->layer = 1038;
            break;
        case 331:
            radio(d, 2614 + clamp(number(&R, 331, 7001, 0), 0, 7));
            widget(d, L"BUTTON", 1, L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, 8, d->h - 29, d->w / 2 - 12, 22);
            widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, d->w / 2 + 2, d->h - 29, d->w / 2 - 10, 22);
            break;
        case 100: {
            HWND list = GetDlgItem(h, 2315);
            list_add(list, L" C17   /   Windows x64", 0);
            list_add(list, L" SDL2   /   Clay 0.14", 1);
            list_add(list, L" Windows Imaging Component", 2);
            list_add(list, L" 159 dialog templates   /   20 modes", 3);
            break;
        }
        case 262: {
            Str port = value(&R, 262, 9001, L"COM1");
            widget(d, L"EDIT", 9001, port, WS_TABSTOP | ES_AUTOHSCROLL, d->w - 102, d->h - 42, 87, 24);
            SendDlgItemMessageW(h, 9001, EM_SETLIMITTEXT, 15, 0);
            if (!serial_fields(d, false))
                status(L"Cannot read RS-232 settings.");
            break;
        }
        case 243:
            if (!*value(&R, 243, 1545, L""))
                SetDlgItemTextW(h, 1545, app.sandbox);
            break;
        case 327:
            SendDlgItemMessageW(h, 2589, EM_SETCUEBANNER, 1, (LPARAM)L"Password");
            break;
        case 143:
        case 296:
            break;
        default:
            break;
    }
}
static void refresh_one(Dialog *d) {
    HWND h = d->hwnd;
    if (d->canvas)
        InvalidateRect(d->canvas, NULL, FALSE);
    if (d->id == 107)
        SetDlgItemTextW(h, 1013, app.history);
    if (d->id == 134)
        SetDlgItemTextW(h, 1035, app.tcp_log);
    if (d->id == 272)
        teach_status(d);
    if (d->id == 255) {
        MEMORYSTATUSEX ms = {.dwLength = sizeof(ms)};
        GlobalMemoryStatusEx(&ms);
        wchar_t s[1800];
        SDL_RendererInfo ri = {0};
        SDL_GetRendererInfo(app.renderer, &ri);
        fmt(s,
            L"AOI Inspection Studio\r\nWindows x64   /   native C\r\nSDL2 renderer    %hs\r\nLayout    Clay "
            L"0.14\r\n"
            L"CPU cores    %d\r\nMemory    %llu MB free\r\n\r\n159 dialogs   11,465 controls\r\n82 menu "
            L"commands   33 tools\r\n"
            L"Active passes    %d\r\nImage    %d × %d\r\nMask objects    %d\r\nRLE spans    %d\r\n\r\n"
            L"Circulate buffer on teach    %ls\r\nIndependent multi-pass buffers    ON\r\n\r\nGeometry    "
            L"%ls\r\n\r\n%ls",
            ri.name, SDL_GetCPUCount(), ms.ullAvailPhys >> 20, R.passes, app.img[V.active].w,
            app.img[V.active].h, R.masks.n, R.masks.used,
            number(&R, 195, 1547, 1) ? L"ON (single pass)" : L"OFF",
            validate(&R, app.side) ? validate(&R, app.side) : L"OK", app.sandbox);
        SetDlgItemTextW(h, 1637, s);
    }
    if (d->id == 106 || d->id == 216) {
        HWND list = GetDlgItem(h, 1226);
        if (list)
            SendMessageW(list, LB_RESETCONTENT, 0, 0);
        wchar_t col1[15000] = {0}, col2[15000] = {0}, s[200];
        int totals[14] = {0};
        for (int i = 0; i < app.results.n; i++) {
            Defect ng = app.results.items[i];
            totals[ng.rank]++;
            if (d->id == 106 && i < 250) {
                fmt(s, L"%04d   %lc   %.34ls\r\n", i + 1, L'a' + ng.rank, defect_names[ng.rank]);
                wcscat(col1, s);
                fmt(s, L"%ls-%d    X %d  Y %d\r\n", prefix[app.results.side], ng.p, ng.box.x + 10,
                    ng.box.y + 10);
                wcscat(col2, s);
            }
        }
        if (d->id == 106) {
            SetDlgItemTextW(h, 1041, col1);
            SetDlgItemTextW(h, 1038, col2);
        } else {
            if (!app.results.valid) {
                list_add(list, L" Run an inspection to display statistics.", -1);
                return;
            }
            fmt(s, L" %ls   |   NG %d    Blocks %d    %d ms", side_names[app.results.side], app.results.n,
                app.results.blocks, app.results.ms);
            list_add(list, s, -1);
            for (int i = 0; i < image_count(); i++) {
                const Alignment *a = app.results.alignment + i;
                if (!a->hits)
                    continue;
                fmt(s, L" %ls-%d    %d/%d targets    Δ %+d, %+d px    %+.4f°    NCC %.3f", prefix[app.side], i,
                    a->hits, a->anchors, a->dx, a->dy, a->degrees, a->confidence);
                list_add(list, s, -1);
            }
            for (int i = 0; i < app.results.reads; i++) {
                const MatrixRead *m = app.results.codes + i;
                fmt(s, L" %ls-%d    %ls    %.145ls", prefix[app.side], m->pass,
                    m->customer ? L"Customer" : L"Internal", m->text);
                list_add(list, s, 14 + i);
            }
            for (int i = 0; i < 14; i++) {
                fmt(s, L" %lc     %5d      %ls", L'a' + i, totals[i], defect_names[i]);
                list_add(list, s, i);
            }
        }
    }
    if (d->id == 296)
        InvalidateRect(GetDlgItem(h, 2281), NULL, TRUE);
    if (d->id == 275 || d->id == PREVIEW || d->id == 230 || d->id >= ZOOM + 10)
        InvalidateRect(h, NULL, TRUE);
}
static void ui_dialog_refresh(void) {
    for (Dialog *d = app.dialogs; d; d = d->next)
        refresh_one(d);
    refresh();
}
static void paint_extra(Dialog *d, HDC dc) {
    if (d->id == STITCH)
        stitch_draw(d, dc);
    if (d->id == 275)
        viewer_draw(d, dc);
    if (d->id == PREVIEW) {
        StretchBlt(dc, 10, 10, d->w - 20, d->h - 54, app.surface.dc, 0, 0, app.surface.w, app.surface.h,
                   SRCCOPY);
    }
    if (d->id == 230 || d->id >= ZOOM + 10) {
        int i = d->id == 230 ? 0 : d->id - ZOOM - 10;
        Dialog *teach = find_dialog(111);
        bool cam = teach && teach->mode == 7 && d->id != 230;
        View *v = cam ? &teach->view : &V;
        Image *im = cam && teach->cam.data ? &teach->cam : app.img + v->active;
        int s = 128 >> i;
        if (im->data) {
            draw_image(dc, (Box){0, 0, d->w, d->h}, im, (Box){v->mx - s / 2, v->my - s / 2, s, s});
            int x = d->w / 2, y = d->h / 2;
            line(dc, x - 10, y, x + 10, y, RGB(255, 0, 0));
            line(dc, x, y - 10, x, y + 10, RGB(255, 0, 0));
        }
    }
}

static void owner_draw(Dialog *d, DRAWITEMSTRUCT *di) {
    if (d->id == 180 && di->CtlID == 7605) {
        ip_draw_loupe(d, di);
        return;
    }
    if (d->id == 111 && di->CtlID == 1020) {
        RECT rc = di->rcItem;
        int i = di->itemID < 20 ? (int)di->itemID : d->mode;
        bool blue = (di->itemState & (ODS_COMBOBOXEDIT | ODS_SELECTED)) != 0;
        Box b = {rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top};
        fill(di->hDC, b, blue ? RGB(0, 120, 215) : RGB(255, 255, 255));
        b.x += 5;
        b.w -= 5;
        label(di->hDC, b, modes[i].name, blue ? RGB(255, 255, 255) : 0, app.bold, DT_LEFT);
        return;
    }
    if (di->CtlID != 1004 && di->CtlID != 1005 && di->CtlID != 2281)
        return;
    HDC dc = di->hDC;
    int w = di->rcItem.right, h = di->rcItem.bottom;
    Box b = {0, 0, w, h};
    fill(dc, b, RGB(12, 12, 14));
    Image *im = di->CtlID == 1005 ? &d->cam : app.img + V.active;
    if (di->CtlID != 2281) {
        if (im->data)
            draw_image(dc, b, im, (Box){0, 0, im->w, min_i(im->w, im->h)});
        return;
    }
    if (d->cam.data)
        im = &d->cam;
    for (int i = 0; i < 6; i++)
        line(dc, 0, i * (h - 1) / 5, w, i * (h - 1) / 5, RGB(67, 67, 67));
    int ids[] = {2274, 2275, 2276, 2277, 2278, 2279, 2280, 1020, 1021, 1027};
    for (int side = 0; side < 2; side++)
        for (int k = 0; k < 5; k++) {
            int v = clamp(field_int(d, ids[k + side * 5]), 0, 255);
            int x = k * w / 5 + 10 + side * w / 11, y = h - v * (h - 12) / 255;
            fill(dc, (Box){x, y, w / 12, h - y}, side ? RGB(250, 165, 35) : RGB(30, 140, 210));
        }
    if (im->data)
        for (int x = 0; x < w; x++) {
            int gv = sample(im, x * im->w / w, clamp(V.my, 0, im->h - 1));
            SetPixelV(dc, x, h - 1 - gv * (h - 1) / 255, RGB(255, 255, 255));
        }
}
static bool picker_action(Dialog *d, int id, int code) {
    if (d->id == ATLAS && id == 7001 && code == EN_CHANGE) {
        atlas_fill(d);
        return true;
    }
    if (id == 7004) {
        open_dialog(OPTICS, 0);
        return true;
    }
    if (id != 1 && id != 7003 && !(id == 7002 && code == LBN_DBLCLK))
        return false;
    HWND list = GetDlgItem(d->hwnd, 7002);
    int key = list_key(list);
    if (d->id == ATLAS) {
        if (key > 0)
            open_dialog(key, 0);
        return true;
    }
    Path path = {0};
    if (d->command == 57604) {
        GetDlgItemTextW(d->hwnd, 7001, path, LEN(path));
        wchar_t *dot = wcsrchr(path, L'.');
        if (is_recipe_ext(dot))
            *dot = 0;
        if (*path && recipe_save(&R, path, 0)) {
            DestroyWindow(d->hwnd);
            status(L"Saved sandbox copy  |  %ls", R.save);
            update_title();
            menu_refresh();
        } else
            status(L"Invalid model name or save failed.");
        return true;
    }
    if (id == 7003) {
        Path dir;
        picker_dir(dir);
        if (!pick_file(d->hwnd, path, false, L"AOI / VisionWorks recipe (*.ati;*.rcp)\0*.ati;*.rcp\0\0", L"ati", dir))
            return true;
        key = 4;
    } else if (key == 4)
        SendMessageW(list, LB_GETTEXT, SendMessageW(list, LB_GETCURSEL, 0, 0), (LPARAM)path);
    if (key >= 0)
        change_model(*path ? path : NULL, key == 4 ? -1 : key, app.station, app.bot);
    return true;
}
static bool on_ok(Dialog *d) {
    int id = d->id;
    if (id == 150) {
        int machine = R.machine;
        for (int i = 0; i < 20; i++)
            if (checked(d, 2298 + i))
                machine = i + 1;
        app.station = machine;
        app.bot = checked(d, 2319);
        int cmd = d->command;
        DestroyWindow(d->hwnd);
        if (cmd == 57601 || cmd == 0)
            open_dialog(PICKER, cmd);
        else {
            R.machine = machine;
            R.bot = app.bot;
            R.ipset = 1;
            R.dirty = R.opened;
            if (cmd == 33004)
                open_dialog(143, cmd);
            else if (cmd == 33022 && app.loaded) {
                Dialog *t = open_dialog(111, cmd);
                if (t) {
                    t->mode = 7;
                    teach_panel(t);
                }
            }
            update_title();
            dialog_refresh();
        }
        return true;
    }
    if (id == 192) {
        int side = checked(d, 1341) ? 1 : checked(d, 2849) ? 2 : 0;
        int pass = -1;
        if (!checked(d, 2833)) {
            for (int i = 0; i < 12; i++)
                if (checked(d, sources[i])) {
                    pass = i;
                    break;
                }
        }
        int cmd = d->command;
        DestroyWindow(d->hwnd);
        aoi_open_for_side(cmd ? cmd : 32944, side, pass);
        return true;
    }
    if (id == 227) {
        int side = checked(d, 1341) ? 1 : checked(d, 2849) ? 2 : 0;
        int cmd = d->command;
        DestroyWindow(d->hwnd);
        if (cmd == 32874 || cmd == 33004 || cmd == 32818 || cmd == 33018)
            aoi_open_for_side(cmd, side, -1);
        else
            start_job(side, 0);
        return true;
    }
    if (id == EXTENSIONS && !extension_apply(d))
        return true;
    if (id == OPTICS) {
        R.optics = (int)SendDlgItemMessageW(d->hwnd, 7000, CB_GETCURSEL, 0, 0);
        wchar_t s[8];
        fmt(s, L"%d", R.optics);
        WritePrivateProfileStringW(L"Mode", L"Optics", s, app.settings);
        Path p;
        fmt(p, L"%ls\\Config\\Mode%lc\\default.set", app.root, L'A' + R.optics);
        size_t n;
        u8 *buf = read_bytes(p, &n, 92);
        if (buf && (n == 88 || n == 92)) {
            int group;
            memcpy(&group, buf + 48, 4);
            status(L"Mode-%lc  |  .set  %zu bytes   |   %d passes", L'A' + R.optics, n,
                   clamp(group, 0, 11) + 1);
        } else
            status(L"Mode-%lc  |  Offline defaults", L'A' + R.optics);
        free(buf);
        update_title();
    }
    if (id == 292) {
        for (int i = 0; i < 20; i++)
            R.threads[i] = checked(d, queues[i] + 1);
        R.dirty = true;
    }
    if (id == 178) {
        for (int i = 0; i < 24; i++)
            R.guide[i] = field_int(d, guide[i]);
        R.dirty = true;
    }
    if (id == 146) {
        int saved[77];
        memcpy(saved, R.sin, sizeof(saved));
        for (int i = 0; i < 7; i++)
            R.sin[sin_index(i)] = field_int(d, sin_fields[i]);
        for (int j = 0; j < 12; j++) {
            int edit = j < 10 ? 1035 + j * 2 : 3813 + (j - 10) * 2;
            R.sin[64 + j] = field_int(d, edit + 1);
        }
        R.sin[17] = R.sin[11] + R.sin[2];
        geometry(&R);
        Str error = validate(&R, app.side);
        if (error) {
            memcpy(R.sin, saved, sizeof(saved));
            geometry(&R);
            status(L"%ls", error);
            if (!app.test)
                MessageBoxW(d->hwnd, error, L"Strip information", MB_ICONWARNING);
            return true;
        }
        if (saved[76] != R.passes)
            clear_images();
        else if (memcmp(saved, R.sin, sizeof(saved)))
            inspection_changed();
        for (int j = 0; j < 12; j++) {
            int edit = j < 10 ? 1035 + j * 2 : 3813 + (j - 10) * 2;
            set_number(&R, 146, edit, field_int(d, edit));
        }
        R.dirty = true;
    }
    if (id == 235) {
        int src = -1, target = -1;
        for (int i = 0; i < 12; i++) {
            if (checked(d, sources[i]))
                src = i;
            if (checked(d, targets[i]))
                target = i;
        }
        if (src < 0 || target < 0 || src >= image_count() || target >= image_count() || !app.img[src].data) {
            status(L"Select available channels.");
            return true;
        }
        Image *im = app.img + src;
        if (image_crop(&app.img[target], im, (Box){0, 0, im->w, im->h})) {
            V.active = target;
            invalidate_results();
            status(L"Copied channel %d to channel %d", src, target);
        }
    }
    if (id == 327) {
        wchar_t pass[96], expected[96];
        GetDlgItemTextW(d->hwnd, 2589, pass, LEN(pass));
        bool sem = d->command == 33007;
        DWORD n =
            GetEnvironmentVariableW(sem ? L"AOI_SEM_PASSWORD" : L"AOI_ADMIN_PASSWORD", expected, LEN(expected));
        bool accepted = n > 0 && n < LEN(expected) && !wcscmp(pass, expected);
        SecureZeroMemory(pass, sizeof(pass));
        SecureZeroMemory(expected, sizeof(expected));
        if (!accepted) {
            SetDlgItemTextW(d->hwnd, 2589, L"");
            status(n ? L"Login failed."
                     : L"No local password configured. Set AOI_ADMIN_PASSWORD or AOI_SEM_PASSWORD.");
            if (!app.test)
                MessageBoxW(d->hwnd, app.status, L"LOGIN", MB_ICONWARNING);
            return true;
        }
        COPY(app.role, sem ? L"SEM" : L"Administrator");
        status(L"%ls logged in.", app.role);
        update_title();
    }
    if (id == 331)
        for (int j = 0; j < 8; j++)
            if (checked(d, 2614 + j)) {
                set_number(&R, 331, 7001, j);
                status(L"Tip cutting   |   Group %d", j + 1);
            }
    if (id == 132) {
        Path cor = {0}, file = {0};
        GetDlgItemTextW(d->hwnd, 1000, cor, PATH_CAP);
        GetDlgItemTextW(d->hwnd, 1002, file, PATH_CAP);
        Dialog *teach = find_dialog(111);
        if (!teach || teach->mode != 7) {
            status(L"Select CAM data in the teach window first.");
            return true;
        }
        if (!cam_match(teach, cor, file, checked(d, 1022))) {
            status(L"Check the AOI-COR file, its region bounds and the PSR image.");
            return true;
        }
        status(L"Loaded CAM correction and PSR image.");
    }
    if (id == 116) {
        const Template *t = lookup(116);
        for (int j = 0; j < t->n; j++) {
            const Control *c = &controls[t->start + j];
            if (c->type == CT_EDIT)
                set_number(&R, 116, c->id, field_int(d, c->id));
            if (c->type == CT_CHECKBOX)
                set_number(&R, 116, c->id, checked(d, c->id));
        }
        status(L"TCP settings applied. Use TCP > Reconnect to connect.");
    }
    DestroyWindow(d->hwnd);
    dialog_refresh();
    return true;
}
static void action_converter(Dialog *d, int id) {
    Path path = {0};
    Image *im = app.img + V.active;
    if (id == 1007 || id == 1008 || id == 1006) {
        if (!pick_file(d->hwnd, path, false, L"Images\0*.*\0\0", NULL, R.images))
            return;
        if (!image_load(id == 1008 ? &d->cam : im, path)) {
            status(L"Image decode failed.");
            return;
        }
        if (id != 1008) {
            app.loaded = true;
            invalidate_results();
        }
        if (id == 1006 && image_crop(&d->cam, im, (Box){0, 0, im->w, im->h})) {
            image_op(&d->cam, 1, 3, 0);
            image_op(&d->cam, 2, 3, 0);
        }
    }
    if (id == 1010) {
        image_free(im);
        app.loaded = app.img[0].data != NULL;
        invalidate_results();
    }
    if (id == 1011)
        image_free(&d->cam);
    if (id == 1042) {
        if (!im->data || !d->cam.data) {
            status(L"Load source and destination images.");
            return;
        }
        int n = R.masks.n, added = 0, previous = R.masks.used, bank = bank_for(app.side, V.active);
        for (int i = 0; i < n; i++) {
            Object o = R.masks.obj[i];
            if (o.removed || o.bank != bank)
                continue;
            Box b = o.box;
            int idx = -1;
            if (b.x >= 0 && b.y >= 0 && b.w > 0 && b.h > 0 && b.x <= im->w - b.w && b.y <= im->h - b.h) {
                int min_size = o.mode == 2 ? 6 : 1;
                b = (Box){MulDiv(b.x, d->cam.w, im->w), MulDiv(b.y, d->cam.h, im->h),
                          max_i(min_size, MulDiv(b.w, d->cam.w, im->w)),
                          max_i(min_size, MulDiv(b.h, d->cam.h, im->h))};
                b.w = min_i(b.w, d->cam.w - b.x);
                b.h = min_i(b.h, d->cam.h - b.y);
                idx = mask_remap(&R.masks, i, b, o.layer, o.arg);
            }
            if (idx < 0) {
                for (int j = n; j < R.masks.n; j++)
                    free(R.masks.obj[j].reference);
                R.masks.n = n;
                R.masks.used = previous;
                status(L"Conversion cancelled. Object %d has invalid dimensions or no pixels.", i + 1);
                return;
            }
            if (o.reference)
                teach_reference(R.masks.obj + idx, &d->cam);
            added++;
        }
        for (int i = 0; i < n; i++)
            if (R.masks.obj[i].bank == bank)
                R.masks.obj[i].removed = true;
        image_free(im);
        *im = d->cam;
        d->cam = (Image){0};
        R.converted = R.dirty = true;
        invalidate_results();
        status(L"Converted %d objects. Save to sandbox to keep changes.", added);
        dialog_refresh();
    }
    InvalidateRect(GetDlgItem(d->hwnd, 1004), NULL, TRUE);
    InvalidateRect(GetDlgItem(d->hwnd, 1005), NULL, TRUE);
    refresh();
}

static void sync_data(Dialog *d) {
    Path folder, path;
    GetDlgItemTextW(d->hwnd, 1545, folder, PATH_CAP);
    if (!R.opened || !*folder || GetFileAttributesW(folder) == INVALID_FILE_ATTRIBUTES) {
        status(L"Invalid buddy path.");
        return;
    }
    fmt(path, L"%ls\\%ls-%llu.studio", folder, R.name, GetTickCount64());
    if (!app.test &&
        MessageBoxW(d->hwnd, path, L"Export parameter snapshot?", MB_YESNO | MB_ICONQUESTION) == IDYES)
        status(config_io(&R, path, true, 1) ? L"Parameters exported  |  %ls" : L"Cannot write %ls", path);
}
static void clicked(Dialog *d, int id, int code, HWND child) {
    if (d->init || app.job)
        return;
    int page = d->page, dlg = d->id;
    HWND h = d->hwnd;
    if (id == IDCANCEL) {
        DestroyWindow(h);
        return;
    }
    if ((dlg == ATLAS || dlg == PICKER) && picker_action(d, id, code))
        return;
    if (dlg == 179) {
        if (id == 7108) {
            open_dialog(STITCH, 0);
            return;
        }
        if (id == 7107) {
            open_dialog(EXTENSIONS, 0);
            return;
        }
        if (id == 7201) {
            DestroyWindow(h);
            return;
        }
        if (id == 7200) {
            command(57603);
            return;
        }
        if (id >= 7102 && id <= 7106 && code == BN_CLICKED) {
            int cmds[] = {57601, 32909, 32913, 0, 57603};
            if (id == 7105)
                open_dialog(OPTICS, 0);
            else
                command(cmds[id - 7102]);
            return;
        }
    }
    if (dlg == 272 && id == 1962) {
        DestroyWindow(h);
        return;
    }
    if (dlg == 272 && id > 2000 && code == STN_CLICKED) {
        teach_select(d, id);
        return;
    }
    if (dlg == 270 && table_click(d, id, code))
        return;
    if (dlg == 338) {
        if (id == 2787 || id == 1043 || id == 1044)
            paint_editor_action(d, id);
        return;
    }
    if (dlg == 180 && ip_click(d, id, code))
        return;
    if (is_canvas(dlg) && teach_click(d, id, code))
        return;
    if (dlg == PREVIEW && id == 7210) {
        command(57607);
        return;
    }
    if (id == 1 && code == BN_CLICKED) {
        on_ok(d);
        return;
    }
    if (!child)
        return;
    wchar_t cls[48];
    GetClassNameW(child, cls, LEN(cls));
    bool edit = !_wcsicmp(cls, L"Edit"), combo = !_wcsicmp(cls, L"ComboBox");
    bool button = !_wcsicmp(cls, L"Button");
    int style = (int)GetWindowLongPtrW(child, GWL_STYLE) & BS_TYPEMASK;
    if (button && code == BN_CLICKED && style == BS_RADIOBUTTON)
        radio(d, id);
    if (dlg == STITCH) {
        stitch_action(d, id);
        return;
    }
    if (dlg == EXTENSIONS)
        return;
    if (dlg == 150 || dlg == 192 || dlg == 227 || dlg == 292 || dlg == 327 || dlg == 235 || dlg == 146 ||
        dlg == 178 || dlg == 116 || dlg == OPTICS)
        return;
    if (dlg == 331)
        return;
    if (dlg == 275) {
        viewer_click(d, id, code);
        return;
    }
    if (dlg == 216 && id == 1226 && code == LBN_DBLCLK) {
        int sel = (int)SendMessageW(child, LB_GETCURSEL, 0, 0);
        int rank = (int)SendMessageW(child, LB_GETITEMDATA, sel, 0);
        if (rank >= 14 && rank - 14 < app.results.reads) {
            const MatrixRead *symbol = app.results.codes + (rank - 14);
            V.active = symbol->pass;
            V.roi = symbol->box;
            V.roi_pass = symbol->pass;
            V.zoom = 1;
            V.view = V.ox = 0;
            V.oy = max_i(0, symbol->box.y - 32);
            status(L"Data Matrix   |   %ls", symbol->text);
            return;
        }
        if (rank < 0 || !app.results.n)
            return;
        for (int k = 1; k <= app.results.n; k++) {
            int i = (app.selected + k) % app.results.n;
            if (app.results.items[i].rank == rank) {
                focus_defect(i);
                return;
            }
        }
        status(L"No results in this class.");
        return;
    }
    if (dlg == 107 && id == 1035) {
        *app.history = 0;
        SetDlgItemTextW(h, 1013, L"");
        return;
    }
    if (dlg == 106 && id == 1035) {
        SetDlgItemTextW(h, 1038, L"");
        SetDlgItemTextW(h, 1041, L"");
        return;
    }
    if (dlg == 134) {
        if (id == 1036) {
            *app.tcp_log = 0;
            SetDlgItemTextW(h, 1035, L"");
        }
        if (id == 1042)
            link_open();
        if (id == 1022)
            set_number(&R, 134, 1022, checked(d, 1022));
        return;
    }
    if (dlg == 243 && id == 1042) {
        sync_data(d);
        return;
    }
    if (dlg == 262) {
        if (id == 1002) {
            DestroyWindow(h);
            return;
        }
        if (id == 1007 || id == 1008 || id == 1042) {
            if (id == 1007) {
                status(serial_fields(d, true) ? L"RS-232 settings saved in Sandbox."
                                              : L"Cannot save RS-232 settings.");
                return;
            }
            wchar_t port[16], text[4097];
            GetDlgItemTextW(h, 9001, port, LEN(port));
            GetDlgItemTextW(h, id == 1042 ? 1696 : 1695, text, LEN(text));
            serial_send(port, text, field_int(d, 2172));
        }
        return;
    }
    if (dlg == 360 && button && code == BN_CLICKED) {
        wchar_t angle[64];
        GetDlgItemTextW(h, 2827, angle, LEN(angle));
        start_transform(id,
                        id == 1007   ? _wtof(angle)
                        : id == 1006 ? 3
                                     : field_int(d, 2823),
                        field_int(d, 2824));
        return;
    }
    if (dlg == 334 && (id == 2649 || id == 2650)) {
        d->action = id == 2650 ? 4 : 3;
        app.show_mask = true;
        if (V.roi.w)
            commit_roi(d);
        else
            status(L"Draw a rectangle on a channel.");
        return;
    }
    if (dlg == 143 && button &&
        (id == 1006 || id == 1007 || id == 1008 || id == 1010 || id == 1011 || id == 1042)) {
        action_converter(d, id);
        return;
    }
    if (dlg == 132 && (id == 1003 || id == 1004)) {
        Path file = {0};
        if (pick_file(h, file, false, L"CAM files\0*.*\0\0", NULL, R.images))
            SetDlgItemTextW(h, id == 1003 ? 1000 : 1002, file);
        return;
    }
    if (dlg == 296) {
        if (code == BN_CLICKED && (id == 2283 || id == 2284)) {
            preview_start(d, id - 2283, V.active);
            return;
        }
        if (code == BN_CLICKED && (id == 2285 || id == 2286)) {
            illumination_reset(d, id - 2285);
            return;
        }
        InvalidateRect(GetDlgItem(h, 2281), NULL, TRUE);
    }
    if (d->page == 114 && id == 1026 && code == BN_CLICKED) {
        Dialog *teach = find_dialog(111);
        if (teach && teach->mode == 15)
            CheckDlgButton(teach->hwnd, 7406, checked(d, 1026) ? BST_CHECKED : BST_UNCHECKED);
    }
    if (button && code == BN_CLICKED) {
        int next = link_id(subdialogs, page, id);
        if (next) {
            open_dialog(next, id);
            return;
        }
        if (style == BS_AUTOCHECKBOX || style == BS_RADIOBUTTON) {
            if (style == BS_RADIOBUTTON) {
                const Template *t = lookup(page);
                if (t)
                    for (int i = 0; i < t->n; i++) {
                        const Control *c = controls + t->start + i;
                        if (c->type == CT_RADIO)
                            set_number(&R, page, c->id, checked(d, c->id));
                    }
            } else
                set_number(&R, page, id, checked(d, id));
            tolerance_units(d, id);
            if (page == 195 && id == 1547 && R.passes > 1)
                status(L"Multi-pass teach keeps all channel buffers independent.");
            refresh();
        } else {
            wchar_t txt[140];
            GetWindowTextW(child, txt, LEN(txt));
            if (wcsstr(txt, L"Close") || wcsstr(txt, L"Exit") || wcsstr(txt, L"Cancel"))
                DestroyWindow(h);
            else if (wcsstr(txt, L"Save"))
                command(57603);
            else
                status(L"%ls  |  No offline handler documented for %d / %d", txt, page, id);
        }
    } else if (edit && code == EN_CHANGE && !is_view(page) && dlg != PICKER && dlg != ATLAS && dlg != 132) {
        wchar_t s[96];
        GetWindowTextW(child, s, LEN(s));
        set_value(&R, page, id, s);
        refresh();
    } else if (combo && code == CBN_SELCHANGE)
        set_number(&R, page, id, (int)SendMessageW(child, CB_GETCURSEL, 0, 0));
}
static LRESULT CALLBACK dialog_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Dialog *d = (Dialog *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!d)
        return DefWindowProcW(hwnd, msg, wp, lp);
    if (d->id == 275 && !d->init && viewer_input(d, msg, wp, lp))
        return 0;
    switch (msg) {
        case WM_COMMAND:
            clicked(d, LOWORD(wp), HIWORD(wp), (HWND)lp);
            return 0;
        case WM_MOUSEWHEEL:
            if (d->id == STITCH) {
                d->scroll -= GET_WHEEL_DELTA_WPARAM(wp);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            break;
        case WM_NOTIFY: {
            NMHDR *n = (NMHDR *)lp;
            if (n->code == TCN_SELCHANGE && d->tab == n->hwndFrom)
                control_page(d, TabCtrl_GetCurSel(d->tab));
            return 0;
        }
        case WM_MEASUREITEM:
            if (d->id == 111 && wp == 1020) {
                double ds = d->scale > 0.5 ? d->scale : 1.0;
                ((MEASUREITEMSTRUCT *)lp)->itemHeight = (UINT)lround(20 * ds);
                return TRUE;
            }
            break;
        case WM_DRAWITEM:
            owner_draw(d, (DRAWITEMSTRUCT *)lp);
            return TRUE;
        case WM_CTLCOLORSTATIC:
            if (d->id == 272) {
                int id = GetDlgCtrlID((HWND)lp);
                int idx = (int)GetWindowLongPtrW((HWND)lp, GWLP_USERDATA);
                COLORREF color = (id >= 2168 && id <= 2170) ? RGB(0, 255, 255)
                                 : idx                      ? RGB(0, 255, 0)
                                                            : RGB(0, 0, 255);
                HDC dc = (HDC)wp;
                SetTextColor(dc, color == RGB(0, 0, 255) ? RGB(255, 255, 255) : 0);
                SetBkColor(dc, color);
                SetDCBrushColor(dc, color);
                return (LRESULT)GetStockObject(DC_BRUSH);
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            paint_extra(d, dc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO:
            if (is_canvas(d->id)) {
                MINMAXINFO *mmi = (MINMAXINFO *)lp;
                mmi->ptMinTrackSize.x = 760;
                mmi->ptMinTrackSize.y = 520;
                return 0;
            }
            break;
        case WM_DPICHANGED:
            if (!app.test) {
                int ndpi = HIWORD(wp);
                if (ndpi >= 72 && ndpi <= 384 && ndpi != d->dpi) {
                    d->dpi = ndpi;
                    d->scale = clamp((int)lround(ndpi * 100.0 / 96.0), 100, 225) / 100.0;
                    const Template *tpl = lookup(d->id);
                    int base = (tpl && tpl->n > 80) ? 12 : 14;
                    HFONT nf = CreateFontW(-(int)lround(base * d->scale), 0, 0, 0, 400, 0, 0, 0,
                                           DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Malgun Gothic");
                    if (nf) {
                        if (d->font)
                            DeleteObject(d->font);
                        d->font = nf;
                        for (HWND ch = GetWindow(hwnd, GW_CHILD); ch; ch = GetWindow(ch, GW_HWNDNEXT))
                            SendMessageW(ch, WM_SETFONT, (WPARAM)nf, TRUE);
                    }
                    if (d->id == 180)
                        ip_resize(d);
                    else if (d->id == 111)
                        teach_panel(d);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            return 0;
        case WM_SIZE:
            if (is_canvas(d->id) && wp != SIZE_MINIMIZED && !d->init) {
                int nw = LOWORD(lp), nh = HIWORD(lp);
                if (nw > 200 && nh > 180 && (nw != d->w || nh != d->h)) {
                    d->w = nw;
                    d->h = nh;
                    if (d->id == 180) {
                        ip_resize(d);
                    } else {
                        if (d->canvas) {
                            double ds = d->scale > 0.5 ? d->scale : 1.0;
                            int cw = max_i(200, d->w - (d->id == 111 ? (int)lround(337 * ds) : 14));
                            int ch = max_i(160, d->h - 62);
                            MoveWindow(d->canvas, 7, 30, cw, ch, TRUE);
                        }
                        if (d->id == 111)
                            teach_panel(d);
                    }
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            d->init = true;
            break;
        case WM_NCDESTROY: {
            Dialog **q = &app.dialogs;
            while (*q && *q != d)
                q = &(*q)->next;
            if (*q)
                *q = d->next;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            if (d->font)
                DeleteObject(d->font);
            if (d->id == 334)
                app.show_mask = false;
            image_free(&d->cam);
            free(d);
            refresh();
            break;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static Dialog *ui_open_dialog(int id, int cmd) {
    if (app.job)
        return NULL;
    if (id == STITCH && image_count() != R.passes) {
        status(L"Channel count must match recipe geometry.");
        return NULL;
    }
    if (id == STITCH && !app.loaded) {
        status(L"Load images before opening the stitched overview.");
        return NULL;
    }
    Dialog *old = find_dialog(id);
    if (old) {
        if (!app.test && !app.headless) {
            ShowWindow(old->hwnd, SW_RESTORE);
            SetForegroundWindow(old->hwnd);
        }
        return old;
    }
    const Template *t = lookup(id);
    Str title = t ? t->name : NULL;
    int w = 420, h = 300;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    if (app.test)
        work = (RECT){0, 0, 1600, 980};
    int maxw = work.right - work.left - 32, maxh = work.bottom - work.top - 54;
    if (t) {
        int shift;
        extents(t, &w, &h, &shift);
        w = max_i(200, (int)(w * 1.94));
        h = max_i(86, (int)(h * 1.84));
    }
    switch (id) {
        case PICKER:
            title = cmd == 57604 ? L"Save as" : L"Open recipe";
            w = 534;
            h = cmd == 57604 ? 120 : 285;
            break;
        case ATLAS:
            title = L"Dialog Template Index (159)";
            w = 580;
            h = 560;
            break;
        case STITCH:
            title = L"Stitched overview";
            w = 1010;
            h = 760;
            break;
        case EXTENSIONS:
            title = L"Extended parameters";
            w = 632;
            h = 558;
            break;
        case OPTICS:
            title = L"Optical mode";
            w = 320;
            h = 108;
            break;
        case PREVIEW:
            title = L"Print preview";
            w = 980;
            h = 620;
            break;
        case 111:
            w = 1440;
            h = 860;
            break;
        case 180:
            title = L"Identical point setting dialog";
            w = 1440;
            h = 860;
            break;
        case 179:
            w = 1080;
            h = 872;
            break;
        case 150:
            w = 282;
            h = 287;
            break;
        case 192:
            w = 340;
            h = 340;
            break;
        case 227:
            w = 380;
            h = 146;
            break;
        case 272:
            w = 347;
            h = 570;
            break;
        case 235:
            w = 470;
            h = 460;
            break;
        case 331:
            h += 30;
            break;
        case 338:
            w = 620;
            h = 530;
            break;
        case 275:
            w = 700;
            h = 645;
            break;
        case 230:
            w = 324;
            h = 244;
            break;
        case 147:
        case 154:
        case 175:
        case 372:
            w = 950;
            h = 720;
            break;
        default:
            if (id >= ZOOM + 10) {
                static const Str zoom_titles[] = {L"Zoom dlg-1", L"Zoom dlg-2", L"Zoom dlg-3", L"Zoom dlg-4"};
                if (id > ZOOM + 13)
                    return NULL;
                title = zoom_titles[id - ZOOM - 10];
                w = 244;
                h = 166;
            }
            break;
    }
    if (!title)
        return NULL;
    static ATOM atom;
    if (!atom) {
        WNDCLASSW wc = {.lpfnWndProc = dialog_proc,
                        .hInstance = app.instance,
                        .hCursor = LoadCursorW(NULL, IDC_ARROW),
                        .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1),
                        .lpszClassName = L"AOI.Native.Dialog"};
        atom = RegisterClassW(&wc);
    }
    Dialog *d = calloc(1, sizeof(*d));
    if (!d)
        return NULL;
    d->id = d->page = id;
    d->command = cmd;
    d->init = true;
    d->w = min_i(w, maxw);
    d->h = min_i(h, maxh);
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN | WS_POPUP;
    DWORD ex_style = WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;
    if (is_canvas(id)) {
        style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
        ex_style = WS_EX_CONTROLPARENT;
    }
    RECT rc = {0, 0, d->w, d->h}, main;
    AdjustWindowRectEx(&rc, style, FALSE, ex_style);
    GetWindowRect(app.hwnd, &main);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    int x = (main.left + main.right - w) / 2, y = (main.top + main.bottom - h) / 2;
    if (id == 272 || id == 334) {
        x = main.right - w - 10;
        y = main.top + 95;
    }
    if (id >= ZOOM + 10) {
        x = main.left + 20 + (id - ZOOM - 10) % 2 * (w + 4);
        y = main.top + 75 + (id - ZOOM - 10) / 2 * (h + 4);
    }
    wchar_t key[24], pos[64];
    fmt(key, L"%d", id);
    if (!app.test && GetPrivateProfileStringW(L"Windows", key, L"", pos, LEN(pos), app.settings))
        swscanf(pos, L"%d%d", &x, &y);
    x = clamp(x, work.left, work.right - w);
    y = clamp(y, work.top, work.bottom - h);
    wchar_t caption[320];
    if (t)
        fmt(caption, L"%ls  (ID %d)", title, id);
    else
        COPY(caption, title);
    int dlg_side = (id == 180 && cmd == 33022) ? 3 : clamp(app.side, 0, 2);
    Str sname = dlg_side == 3 ? L"CAM" : side_names[dlg_side];
    if (id == 111)
        fmt(caption, L"Teach window [%ls] — %ls%ls  (ID 111)", sname, R.name, R.ati_format ? L".ati" : L".rcp");
    else if (id == 180)
        fmt(caption, L"동일점(IP) 설정 [%ls] / Identical Point Setting — %ls%ls  (ID 180)", sname, R.name,
            R.ati_format ? L".ati" : L".rcp");
    else if (id == 147 || id == 154 || id == 175 || id == 372)
        fmt(caption, L"%ls [%ls]  (ID %d)", title, sname, id);
    else if (id == 192) {
        Str target = (cmd == 32797 || cmd == 32918) ? L"Unit pitch"
                     : (cmd == 32945 || cmd == 32917) ? L"Strip position"
                                                      : L"Teach image";
        fmt(caption, L"Select image — %ls  (ID 192)", target);
    } else if (id == 227) {
        Str target = (cmd == 32874) ? L"IP Setting"
                     : (cmd == 33004) ? L"IP Setting - Convert"
                     : (cmd == 32818) ? L"Set Origin Point"
                     : (cmd == 33018) ? L"Set Unit Origin"
                                      : L"Load image";
        fmt(caption, L"Select image side — %ls  (ID 227)", target);
    }
    d->side = dlg_side;
    d->hwnd = CreateWindowExW(ex_style, L"AOI.Native.Dialog", caption, style,
                              x, y, w, h, app.hwnd, NULL, app.instance, NULL);
    if (!d->hwnd) {
        free(d);
        return NULL;
    }
    SetWindowLongPtrW(d->hwnd, GWLP_USERDATA, (LONG_PTR)d);
    d->next = app.dialogs;
    app.dialogs = d;
    d->dpi = aoi_window_dpi(d->hwnd);
    d->scale = aoi_dialog_scale(d->hwnd);
    int font_pt = (t && t->n > 80) ? 12 : 14;
    if (id == 179 && d->h < 730)
        font_pt = 11;
    if (app.test)
        font_pt = (t && t->n > 80) ? 11 : 12;
    d->font = CreateFontW(-(int)lround(font_pt * d->scale), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                          CLEARTYPE_QUALITY, 0, app.test ? L"Tahoma" : L"Malgun Gothic");
    if (id == ATLAS || id == PICKER)
        picker(d);
    else if (id == STITCH)
        stitch_init(d);
    else if (id == EXTENSIONS)
        extension_page(d);
    else if (id == OPTICS) {
        HWND cb = widget(d, L"COMBOBOX", 7000, L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, 16, 292, 140);
        combo_add(cb, L"Mode-A    Standard");
        combo_add(cb, L"Mode-B    Height fusion");
        combo_add(cb, L"Mode-C    High resolution  2 µm");
        SendMessageW(cb, CB_SETCURSEL, R.optics, 0);
        widget(d, L"BUTTON", 1, L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, 116, 63, 90, 26);
        widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, 216, 63, 90, 26);
    } else if (id == PREVIEW) {
        widget(d, L"BUTTON", 7210, L"Print...", WS_TABSTOP, 12, d->h - 36, 100, 26);
        widget(d, L"BUTTON", 1, L"Close", WS_TABSTOP, d->w - 112, d->h - 36, 100, 26);
    } else if (id == 179) {
        d->tab = widget(d, WC_TABCONTROLW, 1174, L"", WS_TABSTOP | TCS_SINGLELINE, 6, 5, d->w - 12, 28);
        for (int i = 0; i < 10; i++) {
            TCITEMW item = {.mask = TCIF_TEXT, .pszText = (LPWSTR)tabs[i].name};
            TabCtrl_InsertItem(d->tab, i, &item);
        }
        control_page(d, 0);
    } else if (id == 338)
        paint_editor_init(d);
    else if (is_canvas(id))
        teach_init(d);
    else if (id != 230 && id < ATLAS) {
        generic(d, 3, 3, d->w - 6, d->h - 6 - (id == 331 ? 30 : 0));
        init_controls(d);
    }
    d->init = false;
    refresh_one(d);
    if (!app.test && !app.headless) {
        ShowWindow(d->hwnd, SW_SHOW);
        UpdateWindow(d->hwnd);
        HWND focus = GetNextDlgTabItem(d->hwnd, NULL, FALSE);
        if (focus)
            SetFocus(focus);
    }
    return d;
}
extern void aoi_draw_register_host(AoiHost *h);
void aoi_ui_register_host(void) {
    AoiHost *h = aoi_host_ptr();
    h->dialog_refresh = ui_dialog_refresh;
    h->open_dialog = ui_open_dialog;
    h->find_dialog = ui_find_dialog;
    h->close_dialogs = ui_close_dialogs;
    h->widget = ui_widget;
    h->field_int = ui_field_int;
    h->set_int = ui_set_int;
    h->checked = ui_checked;
    h->radio = ui_radio;
    aoi_draw_register_host(h);
}
