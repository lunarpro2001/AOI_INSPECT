#include "aoi.h"
#include <string.h>

static const int layers[] = {1038, 1039, 1040, 1043, 1041, 1044, 1042, 1053, 1046, 1047, 1048, 1049, 2629,
                             2630, 2631, 2632, 2633, 2634, 2635, 2636, 2347, 2348, 1641, 1639, 2832};
static Str names[] = {L"Edge line",
                      L"SPM",
                      L"SPM II",
                      L"LPR",
                      L"PSR mask",
                      L"PSR mask II",
                      L"PSR ptn mask",
                      L"PSR ptn mask II",
                      L"E1",
                      L"E2",
                      L"E3",
                      L"E4",
                      L"E5",
                      L"E6",
                      L"E7",
                      L"E8",
                      L"E9",
                      L"E10",
                      L"E11",
                      L"E12",
                      L"ExtPM1",
                      L"ExtPM2",
                      L"Bump SPM",
                      L"Morpholog",
                      L"Morpholog Area"};
static const int pad[] = {2171, 2172, 2174, 2176, 2178, 2179, 2180, 2181, 2182, 2183,
                          2184, 2325, 2186, 2187, 2188, 2189, 2190, 2868, 2191, 2192};
static const int psr[] = {2194, 2195, 2196, 2197, 2198, 2199, 2200, 2201, 2202, 2203,
                          2204, 2326, 2205, 2206, 2207, 2208, 2209, 0,    2210, 2211};
static const int reinsp[] = {2173, 2175, 2177, 0, 2193, 2212, 0, 2214, 2215, 0,
                             0,    0,    0,    0, 0,    0,    0, 0,    2223, 2224};
static const int status_mode[] = {-1, -1, 0, 1, 2, 2, 2, 2, 9, 10, 3, 4, 6, 8, 11, 12, 13, 19, -1, -1};
static const int *columns[] = {pad, psr, reinsp};
static int panel_page(Dialog *d) {
    return 5000 + d->mode;
}
static bool matches(Dialog *d, Object *o) {
    return !o->removed && bank_side(o->bank) == app.side && o->mode == d->mode &&
           (d->mode != 2 || d->layer == o->layer || checked(d, 2611));
}
static void reset_selection(Dialog *d) {
    for (int i = 0; i < R.masks.n; i++)
        R.masks.obj[i].selected = false;
    d->all = false;
    d->view.roi = (Box){0};
    d->view.modifying = -1;
}
static void flags(Dialog *d) {
    if (d->id != 111)
        return;
    int total = 0, selected = 0;
    for (int i = 0; i < R.masks.n; i++) {
        Object *o = R.masks.obj + i;
        if (matches(d, o)) {
            total++;
            if (o->selected)
                selected++;
        }
    }
    bool active = d->view.roi.w > 0 && !d->all && (d->action == 0 || d->action == 3 || d->action == 4);
    bool prev = d->init;
    d->init = true;
    set_int(d, 1024, total);
    d->init = prev;
    EnableWindow(GetDlgItem(d->hwnd, 1017), selected && active && d->mode != 5);
    EnableWindow(GetDlgItem(d->hwnd, 1018), active && d->mode != 5 && d->mode != 1 && d->mode != 17);
    EnableWindow(GetDlgItem(d->hwnd, 1019), active && d->mode != 5);
    EnableWindow(GetDlgItem(d->hwnd, 1021), total > 0);
    if (d->mode == 15)
        EnableWindow(GetDlgItem(d->hwnd, 1039), total > 0);
    InvalidateRect(d->canvas, NULL, FALSE);
}
// Per-side geometric aids. The vendor position-record offsets are not
// specified, so the extra reference points live only in the sidecar.
static int marker_page(int dlg, int side) {
    return (dlg == 154 ? 5400 : 5410) + side;
}
static void save_markers(int dlg, int pass, Box b) {
    int page = marker_page(dlg, app.side);
    int count = 0;
    set_number(&R, page, 1, pass);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++) {
            if (y == 1 && (dlg == 147 || x == 1))
                continue;
            set_number(&R, page, 10 + count * 2, b.x + x * (b.w - 1) / 2);
            set_number(&R, page, 11 + count * 2, b.y + y * (b.h - 1) / 2);
            count++;
        }
    set_number(&R, page, 0, count);
}
void draw_markers(HDC dc, Dialog *d, int pass, Box pane, double scale) {
    int page = marker_page(d->id, app.side), count = number(&R, page, 0, 0);
    if (count != (d->id == 154 ? 8 : 6) || number(&R, page, 1, -1) != pass)
        return;
    for (int k = 0; k < count; k++) {
        int x = number(&R, page, 10 + 2 * k, -1), y = number(&R, page, 11 + 2 * k, -1);
        if (x < 0 || y < 0 || x >= app.img[pass].w || y >= app.img[pass].h)
            continue;
        x = pane.x + (int)((x - view_pox(&d->view, pass)) * scale);
        y = pane.y + (int)((y - view_poy(&d->view, pass)) * scale);
        fill(dc, (Box){x - 5, y, 11, 1}, RGB(255, 177, 0));
        fill(dc, (Box){x, y - 5, 1, 11}, RGB(255, 177, 0));
    }
}
void teach_status(Dialog *d) {
    for (int side = 0; side < 3; side++) {
        bool done[20] = {false};
        done[0] = R.opened && number(&R, marker_page(154, side), 0, 0) == 8;
        done[1] = R.opened && number(&R, marker_page(147, side), 0, R.sin[7]) == 6;
        done[18] = R.ipset_side[side];
        done[19] = R.opened && R.origin_side[side][0] >= 0 && R.origin_side[side][2] > R.origin_side[side][0] &&
                   R.origin_side[side][1] >= 0 && R.origin_side[side][3] <= R.vh &&
                   R.origin_side[side][3] > R.origin_side[side][1];
        for (int i = 0; i < R.masks.n; i++) {
            Object *o = &R.masks.obj[i];
            if (o->removed || bank_side(o->bank) != side)
                continue;
            for (int k = 2; k <= 17; k++)
                if (status_mode[k] == o->mode && (k < 5 || k > 7))
                    done[k] = true;
            if (o->mode == 2) {
                if (o->layer == 1038)
                    done[5] = true;
                else if (o->layer == 1039 || o->layer == 1040)
                    done[6] = true;
                else
                    done[7] = true;
            }
        }
        for (int i = 0; i < 20; i++) {
            int id = columns[side][i];
            if (!id)
                continue;
            HWND ch = GetDlgItem(d->hwnd, id);
            SetWindowLongPtrW(ch, GWLP_USERDATA, done[i]);
            InvalidateRect(ch, NULL, TRUE);
        }
    }
    // Converted has a separate slot. Match the supplied baseline's always-blue banner.
    SetWindowLongPtrW(GetDlgItem(d->hwnd, 2839), GWLP_USERDATA, 0);
    SetDlgItemTextW(d->hwnd, 2169, R.bot ? L"Top" : L"Pad");
    SetDlgItemTextW(d->hwnd, 2168, R.bot ? L"Bot" : L"PSR");
}
void teach_select(Dialog *d, int id) {
    (void)d;
    for (int s = 0; s < 3; s++)
        for (int j = 0; j < 20; j++)
            if (columns[s][j] == id) {
                if (j == 18) {
                    aoi_open_for_side(32874, s, -1);
                    return;
                }
                if (j == 0 || j == 1 || j == 19) {
                    aoi_open_for_side(j == 0 ? 32945 : j == 1 ? 32797 : 32818, s, -1);
                    return;
                }
                if (!app.loaded || s != app.side) {
                    aoi_open_for_side(32944, s, -1);
                    return;
                }
                Dialog *t = open_dialog(111, 32944);
                if (t) {
                    reset_selection(t);
                    t->action = 0;
                    t->mode = status_mode[j];
                    t->layer = j == 6 ? 1039 : j == 7 ? 1046 : 1038;
                    teach_panel(t);
                }
                return;
            }
}
static HWND btn(Dialog *d, int id, Str s, int x, int y, int w, int h, DWORD type) {
    HWND b = widget(d, L"BUTTON", id, s, WS_TABSTOP | type, x, y, w, h);
    if (type == BS_AUTOCHECKBOX)
        SendMessageW(b, BM_SETCHECK, number(&R, panel_page(d), id, id == 1228), 0);
    return b;
}
static HWND text(Dialog *d, int id, Str s, int x, int y, int w, int h) {
    return widget(d, L"STATIC", id, s, SS_CENTERIMAGE | SS_LEFT, x, y, w, h);
}
static void edit(Dialog *d, int id, int n, int x, int y, int w, int h) {
    HWND e = widget(d, L"EDIT", id, L"",
                    ES_AUTOHSCROLL | ES_CENTER | WS_TABSTOP | (id == 1024 ? ES_READONLY : 0), x, y, w, h);
    SendMessageW(e, EM_SETLIMITTEXT, 8, 0);
    set_int(d, id, number(&R, panel_page(d), id, n));
}
static LRESULT CALLBACK canvas_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR sub, DWORD_PTR ref) {
    (void)sub;
    Dialog *d = (Dialog *)ref;
    switch (msg) {
        case WM_PAINT:
        case WM_PRINTCLIENT: {
            PAINTSTRUCT ps;
            HDC dc = msg == WM_PAINT ? BeginPaint(hwnd, &ps) : (HDC)wp;
            RECT r;
            GetClientRect(hwnd, &r);
            Surface s = {0};
            surface_init(&s, r.right, r.bottom);
            teach_draw(d, s.dc);
            BitBlt(dc, 0, 0, s.w, s.h, s.dc, 0, 0, SRCCOPY);
            surface_free(&s);
            if (msg == WM_PAINT)
                EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(NULL, IDC_CROSS));
            return TRUE;
        case WM_MOUSEWHEEL: {
            POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            if (d->id == 180)
                ip_canvas_input(d, msg, pt.x, pt.y, GET_WHEEL_DELTA_WPARAM(wp));
            else
                canvas_input(d, msg, pt.x, pt.y, GET_WHEEL_DELTA_WPARAM(wp));
            return 0;
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MOUSEMOVE: {
            if (d->id == 180) {
                ip_canvas_input(d, msg, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
                return 0;
            }
            if (msg == WM_LBUTTONDOWN)
                d->all = false;
            canvas_input(d, msg, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            if (msg == WM_LBUTTONUP) {
                if (d->id == 111 && (d->mode == 5 || d->mode == 1 || d->mode == 17) && d->view.roi.w &&
                    (d->action == 4 || d->action == 3 || (!d->action && d->view.modifying < 0)))
                    commit_roi(d);
                flags(d);
            }
            if (msg == WM_MOUSEMOVE) {
                wchar_t s[120];
                fmt(s, L" X = %04d, Y = %05d, GV = %03d   %.2fX", d->view.mx, d->view.my, d->view.gv,
                    view_pzoom(&d->view, d->view.active));
                SetDlgItemTextW(d->hwnd, 7400, s);
                if (d->id == 111 && d->mode == 7) {
                    for (int z = 0; z < 4; z++) {
                        Dialog *zoom = find_dialog(ZOOM + 10 + z);
                        if (zoom)
                            InvalidateRect(zoom->hwnd, NULL, FALSE);
                    }
                }
            }
            return 0;
        }
        case WM_CAPTURECHANGED:
            d->view.drag = 0;
            break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void teach_draw(Dialog *d, HDC dc) {
    if (d->id == 180) {
        ip_draw_panes(dc, d);
        return;
    }
    RECT r;
    GetClientRect(d->canvas, &r);
    for (int i = 0; i < 3; i++)
        d->panes[i] = (Box){r.right * i / 3, 0, r.right * (i + 1) / 3 - r.right * i / 3, r.bottom};
    Box panes[3];
    memcpy(panes, d->panes, sizeof(panes));
    if (d->view.view) {
        panes[0].w = r.right;
        panes[1].w = panes[2].w = 0;
    }
    draw_panes(dc, panes, &d->view, d);
}
void teach_init(Dialog *d) {
    if (d->id == 180) {
        ip_init(d);
        if (d->canvas)
            SetWindowSubclass(d->canvas, canvas_proc, 2, (DWORD_PTR)d);
        return;
    }
    d->view = V;
    if (app.pending_pass >= 0 && app.pending_pass < R.passes) {
        d->view.active = app.pending_pass;
        d->view.view = app.pending_pass + 1;
    } else {
        d->view.view = 0;
    }
    app.pending_pass = -1;
    d->view.roi = (Box){0};
    d->view.modifying = -1;
    d->action = 0;
    d->layer = 1038;
    double ds = d->scale > 0.5 ? d->scale : 1.0;
    int pw = (int)lround(337 * ds);
    int w = max_i(200, d->w - (d->id == 111 ? pw : 12));
    d->canvas = widget(d, L"STATIC", 1006, L"", SS_NOTIFY, 6, 31, w, d->h - 59);
    SetWindowSubclass(d->canvas, canvas_proc, 2, (DWORD_PTR)d);
    teach_panel(d);
}
static void surface_controls(Dialog *d, int x, int y, int row) {
    btn(d, 2611, L"Display All", x, y, 105, row, BS_AUTOCHECKBOX);
    btn(d, 2610, L"Prevent dual mask", x + 115, y, 180, row, BS_AUTOCHECKBOX);
    y += row;
    widget(d, L"BUTTON", 1054, L"Mask mode", BS_GROUPBOX | WS_DISABLED, x - 3, y, 320, 10 * row + 8);
    y += row;
    for (int i = 0; i < 25; i++) {
        int col = i < 8 ? 0 : i < 13 ? 1 : i < 18 ? 2 : 3;
        int xx = x + 5 + (int[]){0, 114, 165, 216}[col];
        int yy = y + (i - (int[]){0, 8, 13, 18}[col]) * row;
        int width = (int[]){112, 50, 50, 93}[col];
        if (i >= 22) {
            xx = x + 5 + (i - 22) * 101;
            yy = y + 8 * row;
            width = 101;
        }
        btn(d, layers[i], names[i], xx, yy, width, row, BS_RADIOBUTTON);
    }
    radio(d, d->layer);
    y += 9 * row + 11;
    int ids[] = {1718, 1966, 1022, 1051, 1058, 1257, 1685, 1686, 1755, 1023, 1258, 1050};
    Str labels[] = {L"Paint EdgeLine", L"Use CAM image", L"Bright mask",      L"Tip cutting",
                    L"Tie-Bar",        L"Same GV",       L"Reserve skeleton", L"SR Edge Cutter",
                    L"Exp EdgeLine",   L"Strip level",   L"Erode from",       L"Box teach"};
    for (int i = 0; i < 12; i++)
        btn(d, ids[i], labels[i], x + i % 3 * 106, y + i / 3 * row, 106, row, BS_AUTOCHECKBOX);
    y += 4 * row + 2;
    btn(d, 1719, L"Auto Position", x, y, 97, row, BS_PUSHBUTTON);
    btn(d, 1720, L"Merge SR Cutter", x + 101, y, 117, row, BS_PUSHBUTTON);
    btn(d, 1756, L"Modify", x + 222, y, 91, row, BS_PUSHBUTTON);
    y += row + 2;
    for (int i = 0; i < 4; i++)
        btn(d, 1002 + i, (Str[]){L"BVH", L"BLVH", L"DVH", L"DLVH"}[i], x + 79 * i, y, 75, row, BS_PUSHBUTTON);
    y += row + 2;
    if (y + row < d->h - 68) {
        btn(d, 1352, L"Size check", x, y, 90, row, BS_AUTOCHECKBOX);
        edit(d, 1356, 1, x + 94, y, 42, row);
        edit(d, 1357, 999, x + 141, y, 44, row);
        btn(d, 1388, L"By size", x + 197, y, 107, row, BS_AUTOCHECKBOX);
    }
}

static void cam_controls(Dialog *d, int x, int y, int r) {
    y += 5;
    text(d, 1193, L"CAM data", x, y, 130, r);
    y += r;
    int ids[] = {1185, 1008, 1184, 1196};
    Str titles[] = {L"Load ptn data", L"Create ptn data", L"Load hole data", L"Create hole data"};
    for (int i = 0; i < 4; i++)
        btn(d, ids[i], titles[i], x + i % 2 * 159, y + i / 2 * (r + 2), 154, r, 0);
    y += 2 * r + 8;
    int edits[] = {1197, 1200, 1350, 1339, 1198, 1199, 1201, 1202},
        lab[] = {1206, 1209, 1351, 1338, 1207, 1208, 1210, 1211};
    Str labels[] = {L"Min length", L"CAM width", L"Threshold", L"Filter hole", L"R#", L"C#", L"W", L"H"};
    for (int i = 0; i < 8; i++) {
        int xx = x + 159 * (i % 2), yy = y + i / 2 * (r + 2);
        if (lab[i] == 1338)
            btn(d, 1338, labels[i], xx, yy, 84, r, BS_AUTOCHECKBOX);
        else
            text(d, lab[i], labels[i], xx, yy, 80, r);
        int v = i == 2 ? 128 : i == 6 ? app.img[d->view.active].w : i == 7 ? app.img[d->view.active].h : 1;
        edit(d, edits[i], v, xx + 84, yy, 67, r);
    }
    y += 4 * r + 14;
    text(d, 1223, L"CAM operation mode", x, y, 180, r);
    y += r;
    btn(d, 1219, L"1. Global scaling", x, y, 115, r, BS_RADIOBUTTON);
    btn(d, 1227, L"2. Set ROI", x + 115, y, 82, r, BS_RADIOBUTTON);
    btn(d, 1220, L"3. Local scaling", x + 198, y, 115, r, BS_RADIOBUTTON);
    radio(d, 1219);
    y += r + 6;
    int action[] = {1195, 1231, 1225, 1221, 1226, 1224, 1345, 1346};
    Str actions[] = {L"Save Cor. data", L"Match image",   L"Transpose", L"Horizontal flip",
                     L"Rotate CCW",     L"Vertical flip", L"ZoomDlg",   L"Set"};
    for (int i = 0; i < 8; i++)
        btn(d, action[i], actions[i], x + i % 2 * 159, y + i / 2 * (r + 3), 154, r, 0);
    btn(d, 1347, L"Create bmp", x, y + 4 * (r + 3), 313, r + 2, 0);
}
static void dynamic_controls(Dialog *d, int x, int y, int row) {
    const Template *t = lookup(111);
    const Mode *mode = modes + d->mode;
    int k = 0;
    for (int i = 0; mode->show[i]; i++) {
        int id = mode->show[i];
        if ((id >= 1025 && id <= 1033) || id == 1493 || id == 1691)
            continue;
        const Control *c = NULL;
        for (int j = 0; j < t->n; j++)
            if (controls[t->start + j].id == id) {
                c = controls + t->start + j;
                break;
            }
        if (!c || c->type == CT_GROUPBOX)
            continue;
        Str title = c->text;
        if (id == 1686)
            title = d->mode == 16 ? L"Slot NonExistence" : L"New Method";
        if (id == 1058)
            title = L"Dimension";
        if (id == 1755)
            title = L"PositionMode";
        if (id == 1718)
            title = d->mode == 3 ? L"SetViaHole" : L"SetTriggerBox";
        if (id == 1756)
            title = L"Modify Hole";
        if (id == 1673 && d->mode == 8)
            title = L"Adjust Hole";
        if (id >= 1159 && id <= 1162) {
            if (d->mode == 1)
                title = id == 1159 ? L"Lead I" : L"Lead II";
            if (d->mode == 9)
                title = (Str[]){L"Normal", L"LPR", L"PSR", L"Slot"}[id - 1159];
            if (d->mode == 19)
                title = id == 1159 ? L"Mask I" : L"Mask II";
        }
        if (id >= 1038 && id <= 1042) {
            if (d->mode == 5)
                title = (Str[]){L"Point", L"Circle", L"Fill", L"Line", L""}[id - 1038];
            if (d->mode == 10)
                title = (Str[]){L"Type A", L"Type B", L"Type C", L"Type D", L"Type E"}[id - 1038];
            if (d->mode == 15)
                title = id == 1038 ? L"Internal" : L"Customer";
        }
        int xx = x + k % 2 * 158, yy = y + k / 2 * (row + 2);
        if (c->type == CT_EDIT)
            edit(d, id, 0, xx, yy, 136, row);
        else if (c->type == CT_STATIC)
            text(d, id, title, xx, yy, 150, row);
        else
            btn(d, id, title, xx, yy, 153, row,
                c->type == CT_RADIO      ? BS_RADIOBUTTON
                : c->type == CT_CHECKBOX ? BS_AUTOCHECKBOX
                                         : 0);
        for (int z = 0; mode->disable[z]; z++)
            if (mode->disable[z] == id)
                EnableWindow(GetDlgItem(d->hwnd, id), FALSE);
        k++;
    }
    if (d->mode == 5 || d->mode == 10 || d->mode == 15)
        radio(d, 1038);
    if (d->mode == 15) {
        int top = y + 3 * (row + 2);
        btn(d, 7404, L"Read Data Matrix", x, top, 142, row, 0);
        btn(d, 7406, L"Check on inspection", x + 149, top, 163, row, BS_AUTOCHECKBOX);
        CheckDlgButton(d->hwnd, 7406, number(&R, 114, 1026, 0) ? BST_CHECKED : BST_UNCHECKED);
        widget(d, L"EDIT", 7405, L"", ES_READONLY | ES_AUTOHSCROLL | WS_TABSTOP, x, top + row + 8, 311,
               row + 2);
        widget(d, L"STATIC", -1,
               L"Draw around one symbol including its clear border. Select Read Data Matrix to preview. Press "
               L"Ok to teach this area.",
               SS_LEFT, x, top + 2 * row + 18, 311, 64);
    }
    if (GetDlgItem(d->hwnd, 1159))
        radio(d, 1159);
}
void teach_panel(Dialog *d) {
    d->init = true;
    HWND h = d->hwnd;
    for (HWND c = GetWindow(h, GW_CHILD); c;) {
        HWND next = GetWindow(c, GW_HWNDNEXT);
        if (c != d->canvas)
            DestroyWindow(c);
        c = next;
    }
    double ds = d->scale > 0.5 ? d->scale : 1.0;
    int panel_w = (int)lround(337 * ds);
    int w = max_i(200, d->w - (d->id == 111 ? panel_w : 12));
    int x = d->w - (int)lround(322 * ds);
    HWND readout = text(d, 7400, L" X = 0000, Y = 0000, GV = 000   1.00X", 7, 5, (int)lround(300 * ds), 21);
    SendMessageW(readout, WM_SETFONT, (WPARAM)app.mono, TRUE);
    btn(d, 1722, L"Swap Image", (int)lround(316 * ds), 5, (int)lround(96 * ds), 21, 0);
    if (d->id == 111 && d->nremoved)
        btn(d, 1764, L"Recover", d->w - 209, 4, 90, 21, 0);
    text(d, 7401,
         app.ko
             ? L"좌 드래그 : 그리기 | 휠 : 확대/축소(창별 독립) | Shift+좌/우 클릭 : 확대/축소 | Alt+휠 : 스크롤 | 우클릭 : 모드"
             : L"Drag: draw | Wheel: zoom (per-pane) | Shift+L/R click: zoom | Alt+wheel: scroll | Right-click: mode",
         7, d->h - 25, w, 20);
    if (d->id != 111) {
        btn(d, 1018, L"OK", d->w - 182, 4, 80, 23, BS_DEFPUSHBUTTON);
        btn(d, 1037, L"Cancel", d->w - 94, 4, 85, 23, 0);
        d->init = false;
        return;
    }
    int row = clamp((d->h - 106) / 27, 16, 26), y = 30;
    if (d->mode == 2) {
        btn(d, 2170, L"Paint mask", d->w - 111, 4, 100, 21, 0);
        if (w > 540) {
            btn(d, 2123, L"Erosion from 100GV", (int)lround(420 * ds), 5, (int)lround(145 * ds), 20, BS_AUTOCHECKBOX);
            edit(d, 2124, 1, (int)lround(570 * ds), 5, (int)lround(43 * ds), 20);
        }
    }
    HWND cb = widget(d, L"COMBOBOX", 1020, L"",
                     WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL, x, y,
                     313, 460);
    for (int i = 0; i < 20; i++)
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)modes[i].name);
    SendMessageW(cb, CB_SETCURSEL, d->mode, 0);
    y += 26;
    text(d, 7402, L"Teached objects :", x, y, 156, row);
    edit(d, 1024, 0, x + 197, y, 52, row);
    edit(d, 1052, 256, x + 255, y, 58, row);
    y += row + 2;
    const Mode *m = &modes[d->mode];
    for (int i = 0; i < 3 && *m->row[i]; i++) {
        text(d, 1025 + i, m->row[i], x, y, 149, row);
        edit(d, 1028 + i, d->mode == 5 ? (i ? 5 : 128) : i ? 0 : 50, x + 155, y, 92, row);
        text(d, 1031 + i, m->unit[i], x + 260, y, 50, row);
        y += row + 1;
    }
    btn(d, 1007, L"EBGV", x, y, 74, row, 0);
    btn(d, 1690, L"Min width", x + 85, y, 95, row, BS_AUTOCHECKBOX);
    edit(d, 1691, 0, x + 182, y, 40, row);
    btn(d, 1493, L"Fix line", x + 230, y, 83, row, BS_AUTOCHECKBOX);
    y += row + 2;
    btn(d, 1387, L"Draw reject", x, y, 145, row, BS_AUTOCHECKBOX);
    btn(d, 1228, L"Simple draw", x + 157, y, 152, row, BS_AUTOCHECKBOX);
    y += row + 4;
    if (d->mode == 2)
        surface_controls(d, x, y, row);
    else if (d->mode == 7)
        cam_controls(d, x, y, row);
    else
        dynamic_controls(d, x, y, row);
    int ids[] = {1017, 1763, 1018, 1019, 1055, 1021, 1721, 1037};
    Str captions[] = {L"Del", L"Sel all", L"Ok", L"Cancel", L"Save", L"Del all", L"T. table", L"Exit"};
    for (int i = 0; i < 8; i++)
        btn(d, ids[i], captions[i], x + i % 4 * 79, d->h - 60 + i / 4 * 28, 75, 25, 0);
    d->init = false;
    flags(d);
    InvalidateRect(h, NULL, TRUE);
}

static void remove_object(Dialog *d, int i, int replacement) {
    Object *o = &R.masks.obj[i];
    if (replacement >= 0 && replacement < R.masks.n) {
        R.masks.obj[replacement].disabled = o->disabled;
        R.masks.obj[replacement].reversed = o->reversed;
    }
    o->removed = true;
    o->selected = false;
    if (d->nremoved < LEN(d->removed)) {
        d->replacements[d->nremoved] = replacement;
        d->removed[d->nremoved++] = i;
    }
}
static void edit_image(Dialog *d, Box b) {
    Image *im = &app.img[d->view.roi_pass];
    // Snapshot native controls once. Large ROIs may span millions of pixels.
    int gv = clamp(field_int(d, 1028), 0, 255), size = clamp(field_int(d, 1029), 1, 1000);
    bool point = checked(d, 1038), circle = checked(d, 1039), diagonal = checked(d, 1041),
         replace = checked(d, 1257);
    int from = field_int(d, 1714), to = replace ? clamp(field_int(d, 1715), 0, 255) : gv;
    if (point)
        b.w = b.h = size;
    if (!im->data || b.x < 0 || b.y < 0 || b.x >= im->w || b.y >= im->h)
        return;
    int cx = b.x + b.w / 2, cy = b.y + b.h / 2, end = min_i(im->w, b.x + b.w);
    for (int y = b.y; y < min_i(im->h, b.y + b.h); y++) {
        u8 *row = im->data + (size_t)y * im->w;
        if (!circle && !diagonal && !replace) {
            memset(row + b.x, to, end - b.x);
            continue;
        }
        double dy = (y - cy) * 2. / b.h;
        for (int x = b.x; x < end; x++) {
            double dx = (x - cx) * 2. / b.w;
            if (circle && dx * dx + dy * dy > 1)
                continue;
            if (diagonal && fabs((x - b.x) * (double)b.h / b.w - (y - b.y)) > size)
                continue;
            if (!replace || row[x] == from)
                row[x] = (u8)to;
        }
    }
    if (!checked(d, 2861) || !image_op(im, 1006, checked(d, 2859) ? 5 : checked(d, 2860) ? 7 : 3, 0))
        image_stats(im);
    invalidate_results();
    status(L"Pixels updated in memory. Use Save image to export.");
}
// The check tools are read-only. In particular a click in an RLE hole
// must not silently create a new rectangle or convert a different mode.
static bool fence(const Object *o) {
    return o->mode == 2 && o->layer != 1038 && o->layer != 1039 && o->layer != 1040;
}
bool teach_visible(const Dialog *d, const Object *o, bool display_all) {
    if (d->action == 5)
        return o->mode == 2;
    if (d->action == 6)
        return o->mode == 4 || o->mode == 9;
    if (d->action == 7)
        return fence(o);
    return display_all || (o->mode == d->mode && (o->mode != 2 || o->layer == d->layer));
}
void teach_action_mode(Dialog *d, int action) {
    reset_selection(d);
    d->view.drag = 0;
    d->action = action;
    if (action == 8 || action == 9 || action == 11) {
        d->mode = action == 8 ? 9 : action == 9 ? 3 : 0;
        d->action = action == 9 ? 0 : 4;
        teach_panel(d);
    } else if (action == 10) {
        d->action = 0;
        open_dialog(175, 57646);
    }
    flags(d);
}
void teach_pick(Dialog *d, const Object *o) {
    bool init = d->init;
    d->init = true;
    if (o->mode == 2) {
        d->layer = o->layer;
        radio(d, d->layer);
    } else if (o->mode == 15) {
        radio(d, o->arg[0] ? 1039 : 1038);
        CheckDlgButton(d->hwnd, 1755, o->arg[1] ? BST_CHECKED : BST_UNCHECKED);
    } else {
        for (int k = 0; k < 3; k++)
            if (GetDlgItem(d->hwnd, 1028 + k))
                set_int(d, 1028 + k, o->arg[k]);
    }
    if (o->layer >= 1159 && o->layer <= 1162 && (o->mode == 1 || o->mode == 4 || o->mode == 9 || o->mode == 19))
        radio(d, o->layer);
    if (o->options & REGION_CONFIGURED) {
        if (o->mode == 4)
            CheckDlgButton(d->hwnd, 1148, (o->options & REGION_DARK) ? BST_CHECKED : BST_UNCHECKED);
        if (o->mode == 14)
            CheckDlgButton(d->hwnd, 1022, (o->options & REGION_BRIGHT) ? BST_CHECKED : BST_UNCHECKED);
        if (o->mode == 16) {
            CheckDlgButton(d->hwnd, 1686, (o->options & REGION_ABSENT) ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(d->hwnd, 1058, (o->options & REGION_DIMENSION) ? BST_CHECKED : BST_UNCHECKED);
        }
    }
    d->init = init;
}
// The source material does not expose a pairing table. Pair only within
// the current optical side and pass. Compare squared centre distances.
void teach_probe(Dialog *d, int pass, int x, int y) {
    reset_selection(d);
    wchar_t msg[200];
    int bank = bank_for(app.side, pass), hit = -1, count = 0;
    for (int i = 0; i < R.masks.n; i++) {
        Object *o = R.masks.obj + i;
        if (o->removed || o->disabled || o->bank != bank || !teach_visible(d, o, false) ||
            !mask_hit(&R.masks, o, x, y))
            continue;
        if (d->action != 6)
            o->selected = true;
        hit = i;
        count++;
    }
    if (d->action == 6) {
        int other = -1;
        if (hit >= 0) {
            Object *source = R.masks.obj + hit;
            source->selected = true;
            Box a = source->box;
            double best = 0;
            for (int i = 0; i < R.masks.n; i++) {
                Object *o = R.masks.obj + i;
                if (o->removed || o->disabled || o->bank != bank || o->mode != (source->mode == 4 ? 9 : 4))
                    continue;
                double dx = (double)o->box.x - a.x + (o->box.w - a.w) * .5;
                double dy = (double)o->box.y - a.y + (o->box.h - a.h) * .5;
                double dist = dx * dx + dy * dy;
                if (other < 0 || dist < best) {
                    best = dist;
                    other = i;
                }
            }
        }
        if (other >= 0) {
            R.masks.obj[other].selected = true;
            int pattern = R.masks.obj[hit].mode == 4 ? hit : other;
            fmt(msg, L"%ls-%d   |   Pattern #%d    +    nearest trigger #%d", prefix[app.side], pass,
                pattern + 1, (hit == pattern ? other : hit) + 1);
        } else
            fmt(msg, L"%ls-%d   |   %ls", prefix[app.side], pass,
                hit < 0 ? L"Select a pattern or a trigger." : L"No matching partner on this channel.");
    } else {
        fmt(msg, L"%ls-%d   |   X %d  Y %d   |   %ls   |   %ls  (%d)", prefix[app.side], pass, x, y,
            d->action == 7 ? L"Fence" : L"RLE", count ? L"Inside" : L"Outside", count);
    }
    SetDlgItemTextW(d->hwnd, 7401, msg);
    status(L"%ls", msg);
    flags(d);
}
void commit_roi(Dialog *d) {
    if (d->id == 111 && d->action != 0 && d->action != 3 && d->action != 4)
        return;
    View *v = d->id == 334 ? &V : &d->view;
    Box b = v->roi;
    int p = v->roi_pass;
    if (!app.loaded || b.w <= 0 || b.h <= 0 || p < 0 || p >= image_count() || !app.img[p].data) {
        status(L"Draw an ROI on a loaded image.");
        return;
    }
    if (d->id == 111 && d->mode == 5) {
        edit_image(d, b);
        reset_selection(d);
        flags(d);
        dialog_refresh();
        return;
    }
    if (d->id == 111 || d->id == 334) {
        int mode = d->id == 334 ? 2 : d->mode, layer = mode == 2 ? d->layer : 0;
        if (v->modifying >= 0 && (v->modifying >= R.masks.n || R.masks.obj[v->modifying].removed ||
                                  R.masks.obj[v->modifying].mode != mode ||
                                  R.masks.obj[v->modifying].bank != bank_for(app.side, p))) {
            status(L"Select an object on this channel before modifying it.");
            return;
        }
        int args[] = {field_int(d, 1028), field_int(d, 1029), field_int(d, 1030)};
        int options = 0;
        if (mode == 1 || mode == 4 || mode == 9 || mode == 19)
            for (int id = 1159; id <= 1162; id++)
                if (checked(d, id))
                    layer = id;
        if (mode == 4)
            options = REGION_CONFIGURED | (checked(d, 1148) ? REGION_DARK : 0);
        if (mode == 14) {
            if ((unsigned)args[0] > 255 || (unsigned)args[1] > 64 || (unsigned)args[2] > 64) {
                status(L"Zero Paint: use 0-255 GV and 0-64 px filter radii.");
                return;
            }
            options = REGION_CONFIGURED | (checked(d, 1022) ? REGION_BRIGHT : 0);
        }
        if (mode == 16) {
            options = REGION_CONFIGURED | (checked(d, 1686) ? REGION_ABSENT : 0) |
                      (checked(d, 1058) ? REGION_DIMENSION : 0);
            if ((options & REGION_DIMENSION) &&
                ((options & REGION_ABSENT) || !measure_slot(&R, app.img + p, app.side, b, args, args + 1))) {
                status(L"Dimension needs a visible slot. Clear Slot NonExistence and check StandardGV.");
                return;
            }
        }
        if (mode == 18 && (args[0] < 1 || args[0] > min_i(b.w, 1024))) {
            status(L"Set a positive column count up to 1024. Each column needs at least one pixel.");
            return;
        }
        if (mode == 15) {
            args[0] = checked(d, 1039);
            args[1] = checked(d, 1755);
            args[2] = 0;
        }
        if (d->id == 334) {
            int combo = sample(app.img + p, b.x + b.w / 2, b.y + b.h / 2) >= R.gv[0] ? 2647 : 2648;
            layer = layers[clamp((int)SendDlgItemMessageW(d->hwnd, combo, CB_GETCURSEL, 0, 0), 0, 7)];
            if (d->action == 3)
                for (int i = R.masks.n - 1; i >= 0; i--) {
                    Object *o = R.masks.obj + i;
                    if (!o->removed && o->bank == bank_for(app.side, p) && o->mode == 2 &&
                        inside(o->box, b.x, b.y)) {
                        v->modifying = i;
                        break;
                    }
                }
        }
        if (mode == 2 && (b.w < 6 || b.h < 6 || b.w > 32765 || b.h > 32764)) {
            status(L"Mask must be between 6 and 32764 pixels on each axis.");
            return;
        }
        if (mode == 2 && checked(d, 2610))
            for (int i = 0; i < R.masks.n; i++) {
                Object *o = R.masks.obj + i;
                if (o->removed || o->bank != bank_for(app.side, p) || o->mode != 2 || i == v->modifying)
                    continue;
                RECT a = rect(b), q = rect(o->box), overlap;
                if (IntersectRect(&overlap, &a, &q)) {
                    status(L"Prevent dual mask: overlapping mask.");
                    return;
                }
            }
        if (d->id == 111 && checked(d, 1690) && b.w < field_int(d, 1691)) {
            status(L"ROI below Min width.");
            return;
        }
        if (mode == 2 && checked(d, 1352)) {
            int low = field_int(d, 1356), high = field_int(d, 1357);
            if (min_i(b.w, b.h) < low || max_i(b.w, b.h) > high) {
                status(L"Mask outside configured size limits.");
                return;
            }
        }
        int added;
        if (mode == 2 && d->id == 111 &&
            (checked(d, 1966) || checked(d, 1022) || checked(d, 2123) || checked(d, 1258) ||
             checked(d, 1257))) {
            const Image *base = checked(d, 1966) ? &d->cam : &app.img[p];
            Image data = {0};
            if (!image_crop(&data, base, b)) {
                status(L"Load a matching bitmap before creating a mask.");
                return;
            }
            int threshold = checked(d, 2123) ? 100 : R.gv[0];
            if (checked(d, 1257)) {
                int gv = sample(&data, b.w / 2, b.h / 2);
                for (int j = 0; j < data.w * data.h; j++)
                    data.data[j] = data.data[j] == gv ? 255 : 0;
                threshold = 128;
            }
            if (checked(d, 2123) || checked(d, 1258)) {
                if (!image_op(&data, 3, threshold, 0) ||
                    !image_op(&data, 1, 2 * clamp(field_int(d, 2124), 1, 3) + 1, 0)) {
                    image_free(&data);
                    status(L"Mask erosion failed.");
                    return;
                }
                threshold = 128;
            }
            added = mask_bitmap(&R.masks, bank_for(app.side, p), layer, b, &data, threshold);
            image_free(&data);
        } else if (mode == 2 && v->modifying >= 0) {
            added = mask_remap(&R.masks, v->modifying, b, layer, args);
        } else
            added = mask_add(&R.masks, bank_for(app.side, p), mode, layer, b, args);
        if (added < 0) {
            status(L"Empty area or object limit reached.");
            return;
        }
        R.masks.obj[added].options = options;
        if ((mode == 0 || mode == 10 || mode == 13 || mode == 19) &&
            !teach_reference(&R.masks.obj[added], app.img + p)) {
            R.masks.n--;
            status(L"Teach a clear reference at least 5 x 5 pixels inside the image.");
            return;
        }
        if (v->modifying >= 0 && v->modifying < R.masks.n - 1)
            remove_object(d, v->modifying, added);
        v->modifying = -1;
        v->roi = (Box){0};
        R.dirty = true;
        inspection_changed();
        if (d->id == 111) {
            reset_selection(d);
            if (d->nremoved && !GetDlgItem(d->hwnd, 1764))
                teach_panel(d);
            else
                flags(d);
        }
        status(L"Committed %ls   |   %ls-%d   X %d  Y %d    %d × %d", modes[mode].name, prefix[app.side], p,
               b.x, b.y, b.w, b.h);
    } else {
        int x = b.x + p * (R.vw / max_i(1, R.passes)), y = R.vh - b.y;
        if (d->id == 147 || d->id == 154) {
            if (b.w < 3 || b.h < 3) {
                status(L"Select a calibration area at least 3 × 3 pixels.");
                return;
            }
            save_markers(d->id, p, b);
        }
        int sd = clamp(d->side, 0, 2);
        if (d->id == 147) {
            R.pitch_side[sd][0] = b.w;
            R.pitch_side[sd][1] = b.h;
            if (sd == 0) {
                R.sin[5] = b.w;
                R.sin[6] = b.h;
            }
        }
        if (d->id == 154) {
            R.origin_side[sd][0] = x;
            R.origin_side[sd][1] = y - b.h;
            R.origin_side[sd][2] = x + b.w;
            R.origin_side[sd][3] = y;
            if (sd == 0) {
                R.sin[10] = x;
                R.sin[11] = y - b.h;
                R.sin[16] = x + b.w;
                R.sin[17] = y;
                R.sin[2] = b.h;
                R.sin[8] = x;
                R.sin[9] = y;
            }
        }
        if (d->id == 175) {
            R.origin_side[sd][0] = x;
            R.origin_side[sd][1] = y - b.h;
            R.origin_side[sd][2] = x + b.w;
            R.origin_side[sd][3] = y;
            if (sd == 0) {
                R.sin[10] = x;
                R.sin[11] = y - b.h;
                R.sin[16] = x + b.w;
                R.sin[17] = y;
                R.sin[2] = b.h;
            }
        }
        if (d->id == 372) {
            R.unit_side[sd][0] = x;
            R.unit_side[sd][1] = y;
            R.unit_side[sd][2] = x + b.w;
            R.unit_side[sd][3] = y - b.h;
            if (sd == 0) {
                R.unit[0] = x;
                R.unit[1] = y;
                R.unit[2] = x + b.w;
                R.unit[3] = y - b.h;
            }
        }
        geometry_side(&R, sd);
        R.dirty = true;
        inspection_changed();
        DestroyWindow(d->hwnd);
        status(L"Calibration [%ls] updated in memory.", side_names[sd]);
    }
    dialog_refresh();
    update_title();
}
static void cam_action(Dialog *d, int id) {
    Image *im = app.img + d->view.active;
    Path path = {0};
    if (id == 1184 || id == 1185) {
        if (pick_file(d->hwnd, path, false, L"CAM / bitmap\0*.ptn;*.hol;*.bmp;*.png;*.jpg\0All files\0*.*\0\0",
                      NULL, app.sandbox)) {
            if (image_load(&d->cam, path))
                status(L"Loaded %ls", path);
            else
                status(app.ko
                           ? (id == 1184 ? L"홀 데이터가 없습니다." : L"컨버팅된 Cam Image를 찾을 수 없습니다.")
                           : L"Cannot decode CAM bitmap.");
        }
    } else if (id == 1008 || id == 1196) {
        Box b = {0, 0, im->w, im->h};
        if (checked(d, 1227) && d->view.roi.w)
            b = d->view.roi;
        if (image_crop(&d->cam, im, b) && image_op(&d->cam, 3, field_int(d, 1350), 0)) {
            if (id == 1196) {
                for (int i = 0; i < d->cam.w * d->cam.h; i++)
                    d->cam.data[i] ^= 255;
                image_stats(&d->cam);
            }
            if (checked(d, 1338))
                image_op(&d->cam, 1, 2 * clamp(field_int(d, 1339), 1, 3) + 1, 0);
            status(app.ko ? L"Cam Image 생성 완료!" : L"CAM bitmap created.");
        }
    } else if (id == 1345) {
        V.active = d->view.active;
        V.mx = d->view.mx;
        V.my = d->view.my;
        for (int i = 0; i < 4; i++)
            open_dialog(ZOOM + 10 + i, 0);
    } else if (id == 1231)
        open_dialog(132, 0);
    else if (id == 1195) {
        fmt(path, L"%ls.cor", R.name);
        if (pick_file(d->hwnd, path, true, L"Correction data\0*.cor\0\0", L"cor", app.sandbox)) {
            status(cam_save_correction(d, path) ? L"Correction saved." : L"Check grid and region dimensions.");
        }
    } else if (!d->cam.data)
        status(L"Load or create CAM data first.");
    else if (id == 1347) {
        fmt(path, L"%ls-CAM.bmp", R.name);
        if (pick_file(d->hwnd, path, true, L"Bitmap\0*.bmp\0\0", L"bmp", app.sandbox))
            status(image_save(
                       &d->cam,
                       (Box){0, 0, min_i(d->cam.w, field_int(d, 1201)), min_i(d->cam.h, field_int(d, 1202))},
                       path)
                       ? L"CAM bitmap saved."
                       : L"Cannot write CAM bitmap.");
    } else if (id == 1346) {
        if (!cam_apply(d)) {
            status(L"Set a valid CAM region and output dimensions.");
            return;
        }
        R.converted = true;
        R.dirty = true;
        inspection_changed();
        flags(d);
    } else if (!image_op(&d->cam, id, 0, 0))
        status(L"CAM transform failed.");
    InvalidateRect(d->canvas, NULL, FALSE);
}
static bool confirm(Dialog *d, Str message) {
    return app.test || MessageBoxW(d->hwnd, message, L"Confirm", MB_YESNO | MB_ICONQUESTION) == IDYES;
}
bool teach_click(Dialog *d, int id, int code) {
    if (id == 1037) {
        if (d->id != 111 || confirm(d, L"Exit teach mode ?"))
            DestroyWindow(d->hwnd);
        return true;
    }
    if (id == 1722) {
        d->view.view = (d->view.view + 1) % (image_count() + 1);
        if (d->view.view)
            d->view.active = d->view.view - 1;
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if (id == 1018 || id == 1) {
        commit_roi(d);
        return true;
    }
    if (d->id != 111)
        return false;
    if (d->mode == 15 && id == 7404) {
        View *v = &d->view;
        wchar_t message[CODE_LENGTH];
        if ((unsigned)v->roi_pass >= (unsigned)image_count() ||
            !read_matrix(app.img + v->roi_pass, v->roi, message))
            COPY(message, L"No readable Data Matrix in selection.");
        SetDlgItemTextW(d->hwnd, 7405, message);
        status(L"Data Matrix   |   %ls", message);
        return true;
    }
    if (d->mode == 15 && id == 7406) {
        set_number(&R, 114, 1026, checked(d, 7406));
        Dialog *control = find_dialog(179);
        if (control && control->page == 114)
            CheckDlgButton(control->hwnd, 1026, checked(d, 7406) ? BST_CHECKED : BST_UNCHECKED);
        return true;
    }
    if (d->mode == 15 && id == 7405)
        return true;
    if (id == 1020 && code == CBN_SELCHANGE) {
        int mode = (int)SendDlgItemMessageW(d->hwnd, 1020, CB_GETCURSEL, 0, 0);
        if (mode < 0 || mode >= 20)
            return true;
        reset_selection(d);
        d->mode = mode;
        d->action = 0;
        teach_panel(d);
        return true;
    }
    if (code == EN_CHANGE) {
        if (id != 1024 && id != 1052)
            set_number(&R, panel_page(d), id, field_int(d, id));
        return true;
    }
    if (code != BN_CLICKED)
        return true;
    if (d->mode == 2)
        for (int k = 0; k < LEN(layers); k++)
            if (id == layers[k]) {
                reset_selection(d);
                d->layer = id;
                d->action = 0;
                radio(d, id);
                flags(d);
                return true;
            }
    if (id == 1019) {
        reset_selection(d);
        flags(d);
        return true;
    }
    if (id == 1763) {
        d->all = !d->all;
        d->view.roi = (Box){0};
        for (int i = 0; i < R.masks.n; i++)
            if (matches(d, R.masks.obj + i))
                R.masks.obj[i].selected = d->all;
        flags(d);
        return true;
    }
    if (id == 1017 || id == 1021) {
        if (id == 1021 && !confirm(d, L"Delete all taught objects in current mode ?"))
            return true;
        for (int i = 0; i < R.masks.n; i++) {
            Object *o = R.masks.obj + i;
            if (matches(d, o) && (id == 1021 || o->selected))
                remove_object(d, i, -1);
        }
        R.dirty = true;
        inspection_changed();
        reset_selection(d);
        teach_panel(d);
        dialog_refresh();
        return true;
    }
    if (id == 1764 && d->nremoved) {
        R.masks.obj[d->removed[--d->nremoved]].removed = false;
        int replaced = d->replacements[d->nremoved];
        if (replaced >= 0 && replaced < R.masks.n)
            R.masks.obj[replaced].removed = true;
        R.dirty = true;
        inspection_changed();
        teach_panel(d);
        dialog_refresh();
        return true;
    }
    if (id == 1055) {
        if (confirm(d, L"Save data files ?"))
            command(57603);
        return true;
    }
    if (id == 1721 || id == 2170) {
        open_dialog(id == 1721 ? 270 : 338, 0);
        return true;
    }
    if (id == 1007) {
        Image *im = app.img + d->view.active;
        int gv = (int)round(im->mean);
        if (d->view.roi.w) {
            Box b = d->view.roi;
            double sum = 0;
            for (int j = 0; j < b.h; j++)
                for (int k = 0; k < b.w; k++)
                    sum += sample(im, b.x + k, b.y + j);
            gv = (int)round(sum / ((double)b.w * b.h));
        }
        set_int(d, 1028, gv);
        status(L"EBGV  |  %d", gv);
        return true;
    }
    if (d->mode == 2 && id == 1051 && checked(d, id))
        open_dialog(331, id);
    if (d->mode == 7 && (id == 1219 || id == 1220 || id == 1227)) {
        radio(d, id);
        cam_action(d, 1345);
        return true;
    }
    if (d->mode == 7 && id != 1338 && id != 1690 && id != 1493 && id != 1387 && id != 1228) {
        cam_action(d, id);
        return true;
    }
    if (id == 1718 && (d->mode == 3 || d->mode == 8)) {
        teach_action_mode(d, 4);
        status(L"Drag the hole region, then press Ok.");
        return true;
    }
    if (id == 1719) {
        Box edge;
        if (measure_edges(app.img + d->view.active, &edge)) {
            d->view.roi = edge;
            d->view.roi_pass = d->view.active;
            flags(d);
        }
        return true;
    }
    if (id == 1720) {
        RECT merged = {0};
        int n = 0;
        for (int i = 0; i < R.masks.n; i++)
            if (matches(d, R.masks.obj + i) && R.masks.obj[i].selected) {
                RECT box = rect(R.masks.obj[i].box);
                UnionRect(&merged, &merged, &box);
                n++;
            }
        d->action = 4;
        if (n) {
            d->all = false;
            d->view.roi =
                (Box){merged.left, merged.top, merged.right - merged.left, merged.bottom - merged.top};
            d->view.roi_pass = d->view.active;
        }
        flags(d);
        return true;
    }
    if (id == 1756 || id == 1001) {
        teach_action_mode(d, 3);
        status(L"Modify: drag an existing box.");
        return true;
    }
    if (id >= 1002 && id <= 1005) {
        d->action = 4;
        d->layer = id;
        status(L"Draw a hole region.");
        return true;
    }
    HWND child = GetDlgItem(d->hwnd, id);
    if (child) {
        int type = GetWindowLongW(child, GWL_STYLE) & BS_TYPEMASK;
        if (type == BS_RADIOBUTTON)
            radio(d, id);
        if (type == BS_RADIOBUTTON || type == BS_AUTOCHECKBOX)
            set_number(&R, panel_page(d), id, checked(d, id));
        flags(d);
    }
    return true;
}

static LRESULT CALLBACK brush_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR sub, DWORD_PTR data) {
    (void)sub;
    Dialog *d = (Dialog *)data;
    RECT r;
    GetClientRect(hwnd, &r);
    Image *im = &d->cam;
    if (msg == WM_PAINT || msg == WM_PRINTCLIENT) {
        PAINTSTRUCT ps;
        HDC dc = msg == WM_PAINT ? BeginPaint(hwnd, &ps) : (HDC)wp;
        Surface s = {0};
        surface_init(&s, r.right, r.bottom);
        Box b = {0, 0, r.right, r.bottom};
        fill(s.dc, b, 0);
        if (im->data)
            draw_image(s.dc, b, im, (Box){0, 0, im->w, im->h});
        else
            label(s.dc, b, L"Select a region on a loaded image.", RGB(255, 255, 255), app.font, DT_CENTER);
        BitBlt(dc, 0, 0, r.right, r.bottom, s.dc, 0, 0, SRCCOPY);
        surface_free(&s);
        if (msg == WM_PAINT)
            EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_ERASEBKGND)
        return 1;
    if (msg == WM_SETCURSOR) {
        SetCursor(LoadCursorW(NULL, IDC_CROSS));
        return 1;
    }
    if (msg == WM_MOUSEWHEEL) {
        int n = clamp(field_int(d, 7301) + (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1), 1, 128);
        set_int(d, 7301, n);
        return 0;
    }
    if (im->data && (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN ||
                     (msg == WM_MOUSEMOVE && (wp & (MK_LBUTTON | MK_RBUTTON))))) {
        int x = MulDiv(GET_X_LPARAM(lp), im->w, r.right), y = MulDiv(GET_Y_LPARAM(lp), im->h, r.bottom);
        int radius = clamp(field_int(d, 7301), 1, 128);
        for (int j = max_i(0, y - radius); j <= min_i(y + radius, im->h - 1); j++)
            for (int i = max_i(0, x - radius); i <= min_i(im->w - 1, x + radius); i++)
                if ((i - x) * (i - x) + (j - y) * (j - y) <= radius * radius)
                    im->data[j * im->w + i] = (wp & MK_RBUTTON) ? 0 : 255;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void paint_editor_action(Dialog *d, int id) {
    Box b = d->view.roi;
    Image *im = &app.img[d->view.roi_pass];
    if (id == 2787) {
        if (image_crop(&d->cam, im, b)) {
            free(d->cam.small);
            d->cam.small = NULL;
        }
    } else if (id == 1043) {
        if (image_op(&d->cam, 3, clamp(field_int(d, 7302), 0, 255), 0)) {
            free(d->cam.small);
            d->cam.small = NULL;
        }
    } else if (id == 1044) {
        int index = mask_bitmap(&R.masks, bank_for(app.side, d->view.roi_pass), d->layer, b, &d->cam,
                                clamp(field_int(d, 7302), 1, 255));
        if (index < 0) {
            status(L"Mask is empty or exceeds the scan line limit.");
            return;
        }
        R.dirty = true;
        inspection_changed();
        status(L"Painted mask  |  %d runs", R.masks.obj[index].nspan);
        Dialog *t = find_dialog(111);
        if (t) {
            int previous = d->view.modifying;
            if (previous >= 0 && previous < index && !R.masks.obj[previous].removed &&
                R.masks.obj[previous].mode == 2) {
                remove_object(t, previous, index);
                teach_panel(t);
            }
            reset_selection(t);
            flags(t);
        }
        DestroyWindow(d->hwnd);
        dialog_refresh();
        return;
    }
    InvalidateRect(d->canvas, NULL, FALSE);
}
void paint_editor_init(Dialog *d) {
    Dialog *t = find_dialog(111);
    d->view = t ? t->view : V;
    d->layer = t ? t->layer : 1038;
    if (!d->view.roi.w) {
        d->view.roi_pass = d->view.active;
        Image *im = &app.img[d->view.active];
        int w = min_i(512, im->w), h = min_i(384, im->h);
        d->view.roi =
            (Box){clamp(d->view.mx - w / 2, 0, im->w - w), clamp(d->view.my - h / 2, 0, im->h - h), w, h};
    }
    int y = d->h - 42;
    d->canvas = widget(d, L"STATIC", 2786, L"", SS_NOTIFY, 10, 10, d->w - 20, d->h - 92);
    SetWindowSubclass(d->canvas, brush_proc, 3, (DWORD_PTR)d);
    text(d, 7300, L"Left: paint   Right: erase   Wheel: brush size", 10, y - 32, 240, 22);
    text(d, -1, L"Radius", 254, y - 32, 45, 22);
    edit(d, 7301, 4, 306, y - 32, 48, 22);
    text(d, -1, L"Threshold", 370, y - 32, 65, 22);
    edit(d, 7302, R.gv[0], 440, y - 32, 52, 22);
    btn(d, 2787, L"ReLoad", 12, y, 100, 27, 0);
    btn(d, 1043, L"Auto", 124, y, 100, 27, 0);
    btn(d, 1044, L"OK", d->w - 222, y, 100, 27, BS_DEFPUSHBUTTON);
    btn(d, 2, L"Cancel", d->w - 110, y, 100, 27, 0);
    paint_editor_action(d, 2787);
    int selected = d->view.modifying;
    if (d->cam.data && selected >= 0 && selected < R.masks.n) {
        Object *o = R.masks.obj + selected;
        Box b = d->view.roi;
        if (!o->removed && o->mode == 2 && o->bank == bank_for(app.side, d->view.roi_pass)) {
            d->layer = o->layer;
            memset(d->cam.data, 0, (size_t)b.w * b.h);
            for (int i = 0; i < (o->nspan ? o->nspan : b.h - 4); i++) {
                Span s = o->nspan ? R.masks.spans[o->span + i] : (Span){b.x + 2, b.x + b.w - 3, b.y + 2 + i};
                int x = max_i(0, s.x0 - b.x), x1 = min_i(b.w - 1, s.x1 - b.x), row = s.y - b.y;
                if (row >= 0 && row < b.h && x1 >= x)
                    memset(d->cam.data + row * b.w + x, 255, x1 - x + 1);
            }
        } else
            d->view.modifying = -1;
    }
}
