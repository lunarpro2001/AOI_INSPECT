#include "aoi.h"

// DLG 275 shows seventeen logical inspection layers. These are independent
// of the nine storage banks in the mask file.
static const struct {
    int id;
    Str name;
    COLORREF color;
} legend[] = {{1043, L"LPR", RGB(255, 64, 64)},
              {1041, L"PSR mask", RGB(64, 230, 96)},
              {1044, L"PSR mask II", RGB(64, 210, 255)},
              {1042, L"PSR ptn mask", RGB(90, 110, 255)},
              {1053, L"PSR ptn maskII", RGB(220, 120, 255)},
              {1046, L"Ext1", RGB(220, 200, 80)},
              {1047, L"Ext2", RGB(232, 162, 58)},
              {1048, L"Ext3", RGB(196, 224, 72)},
              {1049, L"Ext4", RGB(80, 224, 168)},
              {2629, L"Ext5", RGB(88, 184, 240)},
              {2630, L"Ext6", RGB(136, 136, 255)},
              {2631, L"Ext7", RGB(196, 122, 255)},
              {2632, L"Ext8", RGB(255, 122, 200)},
              {2633, L"Ext9", RGB(255, 132, 96)},
              {2634, L"Ext10", RGB(184, 184, 184)},
              {2635, L"Ext11", RGB(142, 214, 255)},
              {2636, L"Ext12", RGB(255, 224, 130)}};
enum { FIRST = 7500, ALL = 7517, NONE, PASS, FIT, LOAD };
static int row_y(Dialog *d, int row) {
    return 41 + row * (d->h - 106) / LEN(legend);
}
static Box pane(Dialog *d) {
    return (Box){10, 41, d->w - 214, d->h - 81};
}
static void reset(Dialog *d) {
    d->view.zoom = 1;
    d->view.ox = d->view.oy = 0;
}
static const Image *channel(Dialog *d) {
    int p = d->view.active, side = checked(d, 1965);
    if (side == app.side && app.img[p].data)
        return app.img + p;
    if (d->mode == side && d->layer == p && d->cam.data)
        return &d->cam;
    return NULL;
}
// An alternate side is private to this dialog. Opening the viewer never
// replaces the layer currently being edited, or invalidates the NG list.
static void load_channel(Dialog *d, bool request) {
    int p = d->view.active, side = checked(d, 1965);
    reset(d);
    if (!channel(d) && request)
        preview_start(d, side, p);
    InvalidateRect(d->hwnd, NULL, TRUE);
}
void viewer_init(Dialog *d) {
    d->view.active = clamp(V.active, 0, MAX_PASSES - 1);
    radio(d, app.side == 1 ? 1965 : 1964);
    CheckDlgButton(d->hwnd, 1022, BST_CHECKED);
    MoveWindow(GetDlgItem(d->hwnd, 1964), 10, 8, 96, 23, FALSE);
    MoveWindow(GetDlgItem(d->hwnd, 1965), 107, 8, 94, 23, FALSE);
    MoveWindow(GetDlgItem(d->hwnd, 1022), 204, 8, 156, 23, FALSE);
    HWND cb = widget(d, L"COMBOBOX", PASS, L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 365, 8, 100, 260);
    for (int p = 0; p < max_i(1, max_i(image_count(), R.passes)); p++) {
        wchar_t s[40];
        fmt(s, L"Pass %d", p);
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)s);
    }
    SendMessageW(cb, CB_SETCURSEL, d->view.active, 0);
    widget(d, L"BUTTON", LOAD, L"Load", WS_TABSTOP, 470, 7, 70, 25);
    widget(d, L"BUTTON", FIT, L"Fit", WS_TABSTOP, 544, 7, 56, 25);
    widget(d, L"BUTTON", IDCANCEL, L"Close", WS_TABSTOP, d->w - 90, 7, 80, 25);
    for (int i = 0; i < LEN(legend); i++) {
        widget(d, L"BUTTON", FIRST + i, legend[i].name, WS_TABSTOP | BS_AUTOCHECKBOX, d->w - 175, row_y(d, i),
               124, 22);
        CheckDlgButton(d->hwnd, FIRST + i, BST_CHECKED);
    }
    widget(d, L"BUTTON", ALL, L"All", WS_TABSTOP, d->w - 191, d->h - 59, 84, 24);
    widget(d, L"BUTTON", NONE, L"None", WS_TABSTOP, d->w - 98, d->h - 59, 84, 24);
    load_channel(d, false);
}
void viewer_click(Dialog *d, int id, int code) {
    if (id == PASS && code == CBN_SELCHANGE) {
        int chosen = (int)SendDlgItemMessageW(d->hwnd, PASS, CB_GETCURSEL, 0, 0);
        if ((unsigned)chosen < MAX_PASSES)
            d->view.active = chosen;
        load_channel(d, true);
    }
    if (code != BN_CLICKED || id == PASS)
        return;
    if (id == 1964 || id == 1965 || id == LOAD)
        load_channel(d, true);
    if (id == FIT)
        reset(d);
    if (id == ALL || id == NONE)
        for (int i = 0; i < LEN(legend); i++)
            CheckDlgButton(d->hwnd, FIRST + i, id == ALL ? BST_CHECKED : BST_UNCHECKED);
    InvalidateRect(d->hwnd, NULL, TRUE);
}
static Box visible(Dialog *d) {
    const Image *im = channel(d);
    int w = im ? im->w : max_i(1, R.vw / max_i(1, R.passes)), h = im ? im->h : max_i(1, R.vh);
    View *v = &d->view;
    double zv = v->zoom > 1.0 ? v->zoom : 1.0;
    int width = max_i(1, (int)(w / zv)), height = max_i(1, (int)(h / zv));
    v->ox = clamp(v->ox, 0, w - width);
    v->oy = clamp(v->oy, 0, h - height);
    return (Box){v->ox, v->oy, width, height};
}
bool viewer_input(Dialog *d, UINT msg, WPARAM wp, LPARAM lp) {
    View *v = &d->view;
    if (msg == WM_CAPTURECHANGED) {
        v->drag = 0;
        return false;
    }
    if (msg != WM_MOUSEWHEEL && msg != WM_LBUTTONDOWN && msg != WM_LBUTTONUP && msg != WM_MOUSEMOVE)
        return false;
    if (msg == WM_MOUSEMOVE && !v->drag)
        return false;
    POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
    if (msg == WM_MOUSEWHEEL)
        ScreenToClient(d->hwnd, &pt);
    Box b = pane(d);
    if (!v->drag && !inside(b, pt.x, pt.y))
        return false;
    Box src = visible(d);
    if (msg == WM_MOUSEWHEEL) {
        double nz = (v->zoom > 0.1 ? v->zoom : 1.0) * (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 2.0 : 0.5);
        v->zoom = nz < 1.0 ? 1.0 : (nz > 256.0 ? 256.0 : nz);
        Box next = visible(d);
        v->ox = src.x + MulDiv(pt.x - b.x, src.w - next.w, b.w);
        v->oy = src.y + MulDiv(pt.y - b.y, src.h - next.h, b.h);
    } else if (msg == WM_LBUTTONDOWN) {
        v->drag = 1;
        v->px = pt.x;
        v->py = pt.y;
        v->sx = src.x;
        v->sy = src.y;
        if (!app.test)
            SetCapture(d->hwnd);
    } else if (v->drag) {
        v->ox = v->sx - MulDiv(pt.x - v->px, src.w, b.w);
        v->oy = v->sy - MulDiv(pt.y - v->py, src.h, b.h);
        if (msg == WM_LBUTTONUP) {
            v->drag = 0;
            if (GetCapture() == d->hwnd)
                ReleaseCapture();
        }
    }
    visible(d);
    RECT rc = rect(b);
    rc.bottom = d->h;
    InvalidateRect(d->hwnd, &rc, FALSE);
    return true;
}

static int layer_index(int id) {
    for (int i = 0; i < LEN(legend); i++)
        if (id == legend[i].id)
            return i;
    return -1;
}
static int scale_coord(int x, int offset, int length, int dest) {
    return (int)clamp((int)(((int64_t)x - offset) * dest / length), -2000000, 2000000);
}
void viewer_draw(Dialog *d, HDC dc) {
    Box b = pane(d), src = visible(d);
    int side = checked(d, 1965), p = d->view.active, bank = bank_for(side, p);
    bool display = checked(d, 1022), enabled[LEN(legend)];
    int counts[LEN(legend)] = {0}, used = 0;
    for (int i = 0; i < LEN(legend); i++)
        enabled[i] = checked(d, FIRST + i);
    const Image *im = channel(d);
    SaveDC(dc);
    IntersectClipRect(dc, b.x, b.y, b.x + b.w, b.y + b.h);
    fill(dc, b, side ? RGB(32, 36, 40) : RGB(24, 24, 24));
    if (im)
        draw_image(dc, b, im, src);
    for (int i = 0; i < R.masks.n; i++) {
        const Object *o = R.masks.obj + i;
        if (o->removed || o->disabled || o->mode != 2 || o->bank != bank)
            continue;
        int layer = layer_index(o->layer);
        if (layer < 0)
            continue;
        counts[layer]++;
        if (!enabled[layer])
            continue;
        used++;
        Box q = o->box;
        if (q.x >= src.x + src.w || q.y >= src.y + src.h || q.x + q.w <= src.x || q.y + q.h <= src.y)
            continue;
        int x = b.x + scale_coord(q.x, src.x, src.w, b.w), y = b.y + scale_coord(q.y, src.y, src.h, b.h);
        int w = max_i(2, scale_coord(q.w, 0, src.w, b.w)), h = max_i(2, scale_coord(q.h, 0, src.h, b.h));
        COLORREF color = legend[layer].color;
        if (o->nspan && w > 4 && h > 3) {
            int last = -1;
            for (int j = 0; j < o->nspan; j++) {
                Span s = R.masks.spans[o->span + j];
                if (s.y < src.y || s.y >= src.y + src.h)
                    continue;
                int yy = b.y + scale_coord(s.y, src.y, src.h, b.h);
                if (yy == last && s.x0 == o->box.x + 2)
                    continue;
                last = yy;
                if ((yy - b.y) % 4)
                    continue;
                int x0 = b.x + scale_coord(s.x0, src.x, src.w, b.w);
                int x1 = b.x + scale_coord(s.x1 + 1, src.x, src.w, b.w);
                line(dc, x0, yy, max_i(x0 + 1, x1), yy, color);
            }
        }
        frame(dc, (Box){x, y, w, h}, color);
        if (display && w >= 60 && h >= 20) {
            Limits limits = thresholds(&R, side, o->layer, im ? im->demo_area.w != 0 : R.demo >= 0);
            wchar_t text[120];
            wchar_t low[12] = L"OFF", high[12] = L"OFF";
            if (!o->disabled && layer_enabled(&R, side, o->layer)) {
                if (limits.dark >= 0)
                    fmt(low, L"%d", limits.dark);
                if (limits.high <= 255)
                    fmt(high, L"%d", limits.high);
            }
            fmt(text, L"%ls  GV %ls / %ls", legend[layer].name, low, high);
            Box tag = {max_i(x + 1, b.x), max_i(y + 1, b.y), min_i(w - 2, 182), 18};
            fill(dc, tag, RGB(20, 22, 24));
            label(dc, tag, text, color, app.bold, DT_LEFT);
        }
    }
    RestoreDC(dc, -1);
    for (int i = 0; i < LEN(legend); i++) {
        int y = row_y(d, i);
        fill(dc, (Box){d->w - 193, y + 5, 12, 12}, enabled[i] ? legend[i].color : RGB(160, 160, 160));
        wchar_t n[20];
        fmt(n, L"%d", counts[i]);
        Box c = {d->w - 50, y, 40, 22};
        fill(dc, c, GetSysColor(COLOR_BTNFACE));
        if (display)
            label(dc, c, n, enabled[i] ? 0 : RGB(130, 130, 130), app.font, DT_RIGHT);
    }
    wchar_t info[160];
    fmt(info, L"%ls-%d   |   %d areas   |   %.2fX   |   %ls", prefix[side], p, used, d->view.zoom,
        im ? L"Wheel to zoom, drag to pan" : L"Mask view only. Load an image for this side.");
    Box footer = {10, d->h - 30, d->w - 20, 24};
    fill(dc, footer, GetSysColor(COLOR_BTNFACE));
    label(dc, footer, info, 0, app.font, DT_LEFT);
}
