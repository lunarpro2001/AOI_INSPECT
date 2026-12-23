#include "aoi.h"
#include <string.h>
#include <math.h>

// DLG 180 — Identical Point Setting (동일점(IP) 설정)
// Verified against original VisionWorks CIPSettingDlg (0x140157d10, resource DLG 180).
// "IP" stands for Identical Point (overlap same-point alignment between adjacent
// line-scan passes stored in .ipd), NOT TCP/IP network settings.

enum {
    ID_IP_PAIR = 7600,
    ID_IP_REFINE = 7601,
    ID_IP_STITCH = 7602,
    ID_IP_METRICS = 7603,
    ID_IP_GLOBAL = 7604,
    ID_IP_LOUPE = 7605,
    ID_IP_HINT = 7606,
    ID_IP_FIT = 7607,
    ID_IP_ZOOM_A = 7608,
    ID_IP_ZOOM_B = 7609,
    ID_IP_HDR = 7610,
    ID_IP_SUB = 7611,
    ID_IP_GRP_A = 7612,
    ID_IP_GRP_B = 7613,
    ID_IP_LX_A = 1175,
    ID_IP_LY_A = 1176,
    ID_IP_LX_B = 1177,
    ID_IP_LY_B = 1178,
    ID_IP_LBL_XA = 7620,
    ID_IP_LBL_YA = 7621,
    ID_IP_LBL_XB = 7622,
    ID_IP_LBL_YB = 7623,
    ID_IP_LBL_LOUPE = 7624,
};

static int pass_width_ip(void) {
    return max_i(1, R.vw / max_i(1, R.passes));
}
static double ip_mag(Box pane, const Image *im, double zoom) {
    return (double)pane.w * (zoom > 0.1 ? zoom : 1.0) / max_i(1, im && im->w ? im->w : pass_width_ip());
}
static void ip_get_points(const Dialog *d, int *ax, int *ay, int *bx, int *by) {
    int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
    int pw = pass_width_ip();
    int p0 = p, p1 = min_i(R.passes - 1, p + 1);
    int raw_ax = d->ip_work[p0 * 4 + 2];
    int raw_ay = d->ip_work[p0 * 4 + 3];
    int raw_bx = d->ip_work[p1 * 4 + 0];
    int raw_by = d->ip_work[p1 * 4 + 1];
    *ax = raw_ax > 0 ? clamp(raw_ax - p0 * pw, 0, max_i(0, pw - 1)) : clamp(pw * 85 / 100, 0, pw - 1);
    *ay = raw_ay > 0 ? clamp(raw_ay, 0, max_i(0, R.vh - 1)) : clamp(R.vh / 8, 0, max_i(0, R.vh - 1));
    *bx = raw_bx > 0 ? clamp(raw_bx - p1 * pw, 0, max_i(0, pw - 1)) : clamp(pw * 6 / 100, 0, pw - 1);
    *by = raw_by > 0 ? clamp(raw_by, 0, max_i(0, R.vh - 1)) : *ay;
}
static double patch_ncc(const Image *a, int ax, int ay, const Image *b, int bx, int by, int half,
                        double *out_mae) {
    if (!a || !b || !a->data || !b->data) {
        if (out_mae)
            *out_mae = -1.0;
        return 0.0;
    }
    int n = 0;
    double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0, sad = 0;
    int step = half >= 24 ? 2 : 1;
    for (int dy = -half; dy <= half; dy += step) {
        int ya = ay + dy, yb = by + dy;
        if (ya < 0 || ya >= a->h || yb < 0 || yb >= b->h)
            continue;
        for (int dx = -half; dx <= half; dx += step) {
            int xa = ax + dx, xb = bx + dx;
            if (xa < 0 || xa >= a->w || xb < 0 || xb >= b->w)
                continue;
            double va = a->data[(size_t)ya * a->w + xa];
            double vb = b->data[(size_t)yb * b->w + xb];
            sa += va;
            sb += vb;
            saa += va * va;
            sbb += vb * vb;
            sab += va * vb;
            sad += fabs(va - vb);
            n++;
        }
    }
    if (n < 16) {
        if (out_mae)
            *out_mae = -1.0;
        return 0.0;
    }
    if (out_mae)
        *out_mae = sad / n;
    double num = sab - (sa * sb) / n;
    double da = saa - (sa * sa) / n;
    double db = sbb - (sb * sb) / n;
    double den = sqrt(da * db);
    return den > 1e-6 ? clamp((int)lround((num / den) * 1000.0), -1000, 1000) / 1000.0 : 0.0;
}
static void ip_layout_panes(Dialog *d) {
    double ds = d->scale > 0.5 ? d->scale : 1.0;
    int panel_w = (int)lround(360 * ds);
    int pad = (int)lround(8 * ds);
    int top = (int)lround(32 * ds);
    int bottom = (int)lround(10 * ds);
    int cw = max_i(240, d->w - panel_w - pad * 3);
    int ch = max_i(180, d->h - top - bottom);
    int half = (cw - pad) / 2;
    d->panes[0] = (Box){0, 0, half, ch};
    d->panes[1] = (Box){half + pad, 0, cw - half - pad, ch};
    d->panes[2] = (Box){0, 0, 0, 0};
    if (d->canvas)
        MoveWindow(d->canvas, pad, top, cw, ch, TRUE);
}
static void ip_focus_points(Dialog *d) {
    int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
    int p0 = p, p1 = min_i(R.passes - 1, p + 1);
    int ax, ay, bx, by;
    ip_get_points(d, &ax, &ay, &bx, &by);
    const Image *im0 = app.img + p0;
    const Image *im1 = app.img + p1;
    double z0 = view_pzoom(&d->view, 0), z1 = view_pzoom(&d->view, 1);
    if (d->panes[0].w > 0 && im0->data) {
        double m0 = ip_mag(d->panes[0], im0, z0);
        int ox = clamp(ax - (int)(d->panes[0].w / (2.0 * m0)), 0, max_i(0, im0->w - (int)(d->panes[0].w / m0)));
        int oy = clamp(ay - (int)(d->panes[0].h / (2.0 * m0)), 0, max_i(0, im0->h - (int)(d->panes[0].h / m0)));
        view_set_pane(&d->view, 0, z0, ox, oy);
    }
    if (d->panes[1].w > 0 && im1->data) {
        double m1 = ip_mag(d->panes[1], im1, z1);
        int ox = clamp(bx - (int)(d->panes[1].w / (2.0 * m1)), 0, max_i(0, im1->w - (int)(d->panes[1].w / m1)));
        int oy = clamp(by - (int)(d->panes[1].h / (2.0 * m1)), 0, max_i(0, im1->h - (int)(d->panes[1].h / m1)));
        view_set_pane(&d->view, 1, z1, ox, oy);
    }
}
void ip_sync_fields(Dialog *d) {
    if (!d || d->id != 180)
        return;
    int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
    int p0 = p, p1 = min_i(R.passes - 1, p + 1);
    int pw = pass_width_ip();
    int ax, ay, bx, by;
    ip_get_points(d, &ax, &ay, &bx, &by);
    bool prev = d->init;
    d->init = true;
    set_int(d, ID_IP_LX_A, ax);
    set_int(d, ID_IP_LY_A, ay);
    set_int(d, ID_IP_LX_B, bx);
    set_int(d, ID_IP_LY_B, by);
    d->init = prev;
    int ga = p0 * pw + ax, gb = p1 * pw + bx;
    int dx = ax - bx;
    int dy = ay - by;
    int overlap = max_i(0, pw - dx);
    double mae = -1.0;
    double ncc = patch_ncc(app.img + p0, ax, ay, app.img + p1, bx, by, 32, &mae);
    d->ip_ncc = ncc;
    wchar_t buf[320];
    Str side_tag = d->side == 3 ? L"CAM" : side_names[clamp(d->side, 0, 2)];
    int pref_idx = clamp(d->side, 0, 2);
    fmt(buf, L"Global %ls .ipd:\r\n  Pass %d R: (%d, %d)\r\n  Pass %d L: (%d, %d)", side_tag, p0, ga, ay, p1, gb, by);
    SetDlgItemTextW(d->hwnd, ID_IP_GLOBAL, buf);
    fmt(buf, L"Step ΔX = %d px   ΔY = %+d px\r\nOverlap = %d px\r\nNCC = %.3f    MAE = %.2f", dx, dy, overlap,
        ncc, mae < 0 ? 0.0 : mae);
    SetDlgItemTextW(d->hwnd, ID_IP_METRICS, buf);
    fmt(buf, L"Image %d (Right Edge) — %ls-%d", p0, prefix[pref_idx], p0);
    SetDlgItemTextW(d->hwnd, ID_IP_GRP_A, buf);
    fmt(buf, L"Image %d (Left Edge) — %ls-%d", p1, prefix[pref_idx], p1);
    SetDlgItemTextW(d->hwnd, ID_IP_GRP_B, buf);
    HWND loupe = GetDlgItem(d->hwnd, ID_IP_LOUPE);
    if (loupe)
        InvalidateRect(loupe, NULL, FALSE);
    if (d->canvas)
        InvalidateRect(d->canvas, NULL, FALSE);
}
static void ip_mv(HWND parent, int id, int x, int yy, int w, int h) {
    HWND ch = GetDlgItem(parent, id);
    if (ch)
        MoveWindow(ch, x, yy, w, h, TRUE);
}
static void ip_place_controls(Dialog *d) {
    double ds = d->scale > 0.5 ? d->scale : 1.0;
    int panel_w = (int)lround(360 * ds);
    int pad = (int)lround(8 * ds);
    int x0 = d->w - panel_w - pad;
    int cw = panel_w;
    int y = (int)lround(10 * ds);
    int lh = (int)lround(20 * ds);
    int eh = (int)lround(24 * ds);
    int bh = (int)lround(28 * ds);
    int gap = (int)lround(6 * ds);
    HWND hw = d->hwnd;
    ip_mv(hw, ID_IP_FIT, pad, (int)lround(4 * ds), (int)lround(62 * ds), (int)lround(24 * ds));
    ip_mv(hw, ID_IP_ZOOM_A, pad + (int)lround(70 * ds), (int)lround(4 * ds), (int)lround(130 * ds),
          (int)lround(24 * ds));
    ip_mv(hw, ID_IP_ZOOM_B, pad + (int)lround(208 * ds), (int)lround(4 * ds), (int)lround(130 * ds),
          (int)lround(24 * ds));

    ip_mv(hw, ID_IP_HDR, x0, y, cw, (int)lround(22 * ds));
    y += (int)lround(22 * ds);
    ip_mv(hw, ID_IP_SUB, x0, y, cw, (int)lround(20 * ds));
    y += (int)lround(24 * ds);
    ip_mv(hw, ID_IP_PAIR, x0, y, cw, (int)lround(28 * ds));
    y += (int)lround(34 * ds);

    int gh = (int)lround(56 * ds);
    int ew = (cw - (int)lround(76 * ds)) / 2;
    ip_mv(hw, ID_IP_GRP_A, x0, y, cw, gh);
    ip_mv(hw, ID_IP_LBL_XA, x0 + pad, y + (int)lround(24 * ds), (int)lround(22 * ds), eh);
    ip_mv(hw, ID_IP_LX_A, x0 + pad + (int)lround(24 * ds), y + (int)lround(22 * ds), ew, eh);
    ip_mv(hw, ID_IP_LBL_YA, x0 + pad + (int)lround(34 * ds) + ew, y + (int)lround(24 * ds), (int)lround(22 * ds), eh);
    ip_mv(hw, ID_IP_LY_A, x0 + pad + (int)lround(58 * ds) + ew, y + (int)lround(22 * ds), ew, eh);
    y += gh + gap;

    ip_mv(hw, ID_IP_GRP_B, x0, y, cw, gh);
    ip_mv(hw, ID_IP_LBL_XB, x0 + pad, y + (int)lround(24 * ds), (int)lround(22 * ds), eh);
    ip_mv(hw, ID_IP_LX_B, x0 + pad + (int)lround(24 * ds), y + (int)lround(22 * ds), ew, eh);
    ip_mv(hw, ID_IP_LBL_YB, x0 + pad + (int)lround(34 * ds) + ew, y + (int)lround(24 * ds), (int)lround(22 * ds), eh);
    ip_mv(hw, ID_IP_LY_B, x0 + pad + (int)lround(58 * ds) + ew, y + (int)lround(22 * ds), ew, eh);
    y += gh + gap;

    ip_mv(hw, ID_IP_GLOBAL, x0, y, cw, (int)lround(56 * ds));
    y += (int)lround(64 * ds);
    ip_mv(hw, ID_IP_METRICS, x0, y, cw, (int)lround(60 * ds));
    y += (int)lround(68 * ds);

    ip_mv(hw, ID_IP_LBL_LOUPE, x0, y, cw, lh);
    y += lh + 2;
    int loupe_h = max_i((int)lround(120 * ds), d->h - y - (int)lround(128 * ds));
    ip_mv(hw, ID_IP_LOUPE, x0, y, cw, min_i((int)lround(220 * ds), loupe_h));
    y += min_i((int)lround(220 * ds), loupe_h) + gap;

    int bw2 = (cw - gap) / 2;
    int btn_y = d->h - bh * 2 - gap * 2 - (int)lround(42 * ds);
    if (y > btn_y)
        btn_y = y;
    ip_mv(hw, ID_IP_REFINE, x0, btn_y, bw2, bh);
    ip_mv(hw, ID_IP_STITCH, x0 + bw2 + gap, btn_y, cw - bw2 - gap, bh);
    ip_mv(hw, ID_IP_HINT, x0, btn_y + bh + 4, cw, (int)lround(36 * ds));
    ip_mv(hw, 1, x0, d->h - bh - pad, bw2, bh);
    ip_mv(hw, 2, x0 + bw2 + gap, d->h - bh - pad, cw - bw2 - gap, bh);
}
void ip_init(Dialog *d) {
    int sd = clamp(d->side, 0, 3);
    memcpy(d->ip_work, R.ipd_side[sd], sizeof(d->ip_work));
    d->ip_pair = 0;
    view_reset(&d->view);
    d->view.active = 0;
    ip_layout_panes(d);
    double ds = d->scale > 0.5 ? d->scale : 1.0;
    d->canvas = widget(d, L"STATIC", 7599, L"", SS_NOTIFY,
                       (int)lround(8 * ds), (int)lround(32 * ds), d->panes[1].x + d->panes[1].w,
                       d->panes[0].h);
    SetWindowLongPtrW(d->canvas, GWLP_USERDATA, (LONG_PTR)d);

    widget(d, L"BUTTON", ID_IP_FIT, L"Fit 1X", WS_TABSTOP, 0, 0, 60, 24);
    widget(d, L"BUTTON", ID_IP_ZOOM_A, L"Focus A (4X)", WS_TABSTOP, 0, 0, 120, 24);
    widget(d, L"BUTTON", ID_IP_ZOOM_B, L"Focus B (4X)", WS_TABSTOP, 0, 0, 120, 24);

    Str side_tag = clamp(d->side, 0, 3) == 3 ? L"CAM" : side_names[clamp(d->side, 0, 2)];
    wchar_t hdr_buf[128];
    fmt(hdr_buf, app.ko ? L"동일점(IP) 설정 [%ls] — Identical Point" : L"Identical Point Setting [%ls]",
        side_tag);
    widget(d, L"STATIC", ID_IP_HDR, hdr_buf, SS_LEFT, 0, 0, 200, 22);
    widget(d, L"STATIC", ID_IP_SUB, L"Adjacent pass overlap calibration (.ipd, not network IP)", SS_LEFT, 0,
           0, 200, 20);
    HWND cb = widget(d, L"COMBOBOX", ID_IP_PAIR, L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0, 0, 200, 160);
    int pairs = max_i(1, R.passes - 1);
    for (int p = 0; p < pairs; p++) {
        wchar_t label[64];
        if (R.passes > 1)
            fmt(label, L"Seam %d:  %ls-%d  ↔  %ls-%d", p + 1, prefix[app.side], p, prefix[app.side], p + 1);
        else
            COPY(label, L"Single pass (no overlap seam)");
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)label);
    }
    SendMessageW(cb, CB_SETCURSEL, 0, 0);
    EnableWindow(cb, R.passes > 1);

    widget(d, L"BUTTON", ID_IP_GRP_A, L"Image 0 (Right Edge)", BS_GROUPBOX, 0, 0, 200, 56);
    widget(d, L"STATIC", ID_IP_LBL_XA, L"x:", SS_RIGHT | SS_CENTERIMAGE, 0, 0, 20, 22);
    widget(d, L"EDIT", ID_IP_LX_A, L"0", ES_NUMBER | WS_TABSTOP, 0, 0, 70, 22);
    widget(d, L"STATIC", ID_IP_LBL_YA, L"y:", SS_RIGHT | SS_CENTERIMAGE, 0, 0, 20, 22);
    widget(d, L"EDIT", ID_IP_LY_A, L"0", ES_NUMBER | WS_TABSTOP, 0, 0, 70, 22);

    widget(d, L"BUTTON", ID_IP_GRP_B, L"Image 1 (Left Edge)", BS_GROUPBOX, 0, 0, 200, 56);
    widget(d, L"STATIC", ID_IP_LBL_XB, L"x:", SS_RIGHT | SS_CENTERIMAGE, 0, 0, 20, 22);
    widget(d, L"EDIT", ID_IP_LX_B, L"0", ES_NUMBER | WS_TABSTOP, 0, 0, 70, 22);
    widget(d, L"STATIC", ID_IP_LBL_YB, L"y:", SS_RIGHT | SS_CENTERIMAGE, 0, 0, 20, 22);
    widget(d, L"EDIT", ID_IP_LY_B, L"0", ES_NUMBER | WS_TABSTOP, 0, 0, 70, 22);

    widget(d, L"STATIC", ID_IP_GLOBAL, L"", SS_LEFT, 0, 0, 200, 54);
    widget(d, L"STATIC", ID_IP_METRICS, L"", SS_LEFT, 0, 0, 200, 56);
    widget(d, L"STATIC", ID_IP_LBL_LOUPE, L"Seam 50/50 Blend Loupe (Cyan=A / Red=B)", SS_LEFT, 0, 0, 200, 20);
    widget(d, L"STATIC", ID_IP_LOUPE, L"", SS_OWNERDRAW | WS_BORDER, 0, 0, 200, 150);

    widget(d, L"BUTTON", ID_IP_REFINE, L"Auto Refine (NCC)", WS_TABSTOP, 0, 0, 120, 28);
    widget(d, L"BUTTON", ID_IP_STITCH, L"Stitched Preview", WS_TABSTOP, 0, 0, 120, 28);
    widget(d, L"STATIC", ID_IP_HINT,
           L"Left-click pane: pick point  |  Wheel: independent zoom\r\nRight/Mid drag: pan that pane only",
           SS_LEFT, 0, 0, 200, 36);
    widget(d, L"BUTTON", 1, L"Apply && Save IP", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 0, 120, 28);
    widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, 0, 0, 120, 28);

    // Start focused at 3X on each overlap point so the operator sees the copper feature immediately.
    view_set_pane(&d->view, 0, 3.0, 0, 0);
    view_set_pane(&d->view, 1, 3.0, 0, 0);
    ip_place_controls(d);
    ip_focus_points(d);
    ip_sync_fields(d);
}
void ip_resize(Dialog *d) {
    ip_layout_panes(d);
    ip_place_controls(d);
    ip_sync_fields(d);
}
bool ip_set_point(Dialog *d, int which, int lx, int iy) {
    if (!d || d->id != 180 || R.passes < 2)
        return false;
    int p = clamp(d->ip_pair, 0, R.passes - 2);
    int pw = pass_width_ip();
    int p0 = p, p1 = p + 1;
    lx = clamp(lx, 0, max_i(0, pw - 1));
    iy = clamp(iy, 0, max_i(0, R.vh - 1));
    if (which == 0) {
        d->ip_work[p0 * 4 + 2] = p0 * pw + lx;
        d->ip_work[p0 * 4 + 3] = iy;
    } else {
        d->ip_work[p1 * 4 + 0] = p1 * pw + lx;
        d->ip_work[p1 * 4 + 1] = iy;
    }
    ip_sync_fields(d);
    return true;
}
double ip_refine(Dialog *d) {
    if (!d || d->id != 180 || R.passes < 2)
        return 0.0;
    int p = clamp(d->ip_pair, 0, R.passes - 2);
    int p0 = p, p1 = p + 1;
    const Image *a = app.img + p0;
    const Image *b = app.img + p1;
    if (!a->data || !b->data) {
        status(L"Load both passes before Auto Refine.");
        return 0.0;
    }
    int ax, ay, bx, by;
    ip_get_points(d, &ax, &ay, &bx, &by);
    int best_x = bx, best_y = by;
    double best_ncc = patch_ncc(a, ax, ay, b, bx, by, 28, NULL);
    int r = 32;
    // Coarse pass (step 4)
    for (int dy = -r; dy <= r; dy += 4)
        for (int dx = -r; dx <= r; dx += 4) {
            double c = patch_ncc(a, ax, ay, b, bx + dx, by + dy, 24, NULL);
            if (c > best_ncc) {
                best_ncc = c;
                best_x = bx + dx;
                best_y = by + dy;
            }
        }
    // Fine pass (step 1)
    int cx = best_x, cy = best_y;
    for (int dy = -4; dy <= 4; dy++)
        for (int dx = -4; dx <= 4; dx++) {
            double c = patch_ncc(a, ax, ay, b, cx + dx, cy + dy, 28, NULL);
            if (c > best_ncc) {
                best_ncc = c;
                best_x = cx + dx;
                best_y = cy + dy;
            }
        }
    ip_set_point(d, 1, best_x, best_y);
    ip_focus_points(d);
    status(L"IP Auto Refine  |  %ls-%d (%d,%d) ↔ %ls-%d (%d,%d)  NCC %.3f", prefix[app.side], p0, ax, ay,
           prefix[app.side], p1, best_x, best_y, best_ncc);
    return best_ncc;
}
bool ip_apply(Dialog *d) {
    if (!d || d->id != 180)
        return false;
    int sd = clamp(d->side, 0, 3);
    memcpy(R.ipd_side[sd], d->ip_work, sizeof(R.ipd_side[sd]));
    R.ipset_side[sd] = 1;
    memcpy(R.ipd, d->ip_work, sizeof(R.ipd));
    geometry_side(&R, sd);
    if (sd == 0)
        R.ipset = 1;
    R.dirty = true;
    inspection_changed();
    int cmd = d->command;
    Dialog *ts = find_dialog(272);
    if (ts)
        teach_status(ts);
    Str side_tag = sd == 3 ? L"CAM" : side_names[clamp(sd, 0, 2)];
    status(L"VS IP Setting [%ls] is completed.  Δ1 (%d, %d)", side_tag, R.passes > 1 ? R.dx[1] : 0,
           R.passes > 1 ? R.dy[1] : 0);
    update_title();
    dialog_refresh();
    DestroyWindow(d->hwnd);
    if (cmd == 33004)
        open_dialog(143, cmd);
    return true;
}
bool ip_click(Dialog *d, int id, int code) {
    if (d->id != 180)
        return false;
    if (id == ID_IP_PAIR && code == CBN_SELCHANGE) {
        d->ip_pair = clamp((int)SendDlgItemMessageW(d->hwnd, ID_IP_PAIR, CB_GETCURSEL, 0, 0), 0,
                           max_i(0, R.passes - 2));
        ip_focus_points(d);
        ip_sync_fields(d);
        return true;
    }
    if (id == ID_IP_FIT && code == BN_CLICKED) {
        view_set_pane(&d->view, 0, 1.0, 0, 0);
        view_set_pane(&d->view, 1, 1.0, 0, 0);
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if ((id == ID_IP_ZOOM_A || id == ID_IP_ZOOM_B) && code == BN_CLICKED) {
        int slot = id == ID_IP_ZOOM_A ? 0 : 1;
        view_set_pane(&d->view, slot, 4.0, 0, 0);
        ip_focus_points(d);
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if (id == ID_IP_REFINE && code == BN_CLICKED) {
        ip_refine(d);
        return true;
    }
    if (id == ID_IP_STITCH && code == BN_CLICKED) {
        open_dialog(STITCH, 0);
        return true;
    }
    if (id == 1 && code == BN_CLICKED) {
        ip_apply(d);
        return true;
    }
    if (code == EN_CHANGE && !d->init &&
        (id == ID_IP_LX_A || id == ID_IP_LY_A || id == ID_IP_LX_B || id == ID_IP_LY_B)) {
        int pw = pass_width_ip();
        int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
        if (R.passes >= 2) {
            if (id == ID_IP_LX_A || id == ID_IP_LY_A) {
                d->ip_work[p * 4 + 2] = p * pw + clamp(field_int(d, ID_IP_LX_A), 0, pw - 1);
                d->ip_work[p * 4 + 3] = clamp(field_int(d, ID_IP_LY_A), 0, max_i(0, R.vh - 1));
            } else {
                d->ip_work[(p + 1) * 4 + 0] = (p + 1) * pw + clamp(field_int(d, ID_IP_LX_B), 0, pw - 1);
                d->ip_work[(p + 1) * 4 + 1] = clamp(field_int(d, ID_IP_LY_B), 0, max_i(0, R.vh - 1));
            }
            ip_sync_fields(d);
        }
        return true;
    }
    return false;
}
void ip_draw_panes(HDC dc, Dialog *d) {
    int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
    int passes[2] = {p, min_i(R.passes - 1, p + 1)};
    int ax, ay, bx, by;
    ip_get_points(d, &ax, &ay, &bx, &by);
    int pts[2][2] = {{ax, ay}, {bx, by}};
    for (int slot = 0; slot < 2; slot++) {
        Box b = d->panes[slot];
        if (b.w <= 0 || b.h <= 0)
            continue;
        int pass = passes[slot];
        const Image *im = app.img + pass;
        SaveDC(dc);
        IntersectClipRect(dc, b.x, b.y, b.x + b.w, b.y + b.h);
        fill(dc, b, RGB(10, 10, 12));
        double pz = view_pzoom(&d->view, slot);
        int ox = view_pox(&d->view, slot), oy = view_poy(&d->view, slot);
        double z = ip_mag(b, im, pz);
        if (im->data) {
            int sw = min_i(im->w - ox, (int)ceil(b.w / z));
            int sh = min_i(im->h - oy, (int)ceil(b.h / z));
            if (sw > 0 && sh > 0)
                draw_image(dc, (Box){b.x, b.y, (int)round(sw * z), (int)round(sh * z)}, im,
                           (Box){ox, oy, sw, sh});
        }
        // Highlight overlap band border
        int sx = b.x + (int)((pts[slot][0] - ox) * z);
        int sy = b.y + (int)((pts[slot][1] - oy) * z);
        COLORREF col = slot == 0 ? RGB(0, 238, 255) : RGB(255, 110, 90);
        line(dc, sx - 28, sy, sx + 28, sy, col);
        line(dc, sx, sy - 28, sx, sy + 28, col);
        frame(dc, (Box){sx - 8, sy - 8, 17, 17}, col);
        frame(dc, (Box){sx - 18, sy - 18, 37, 37}, col);
        wchar_t tag[64];
        fmt(tag, L"%lc: %ls-%d (%d, %d)  %.2fX", slot ? L'B' : L'A', prefix[app.side], pass, pts[slot][0],
            pts[slot][1], pz);
        Box badge = {b.x + 8, b.y + 8, (int)lround(260 * (d->scale > 0.5 ? d->scale : 1.0)),
                     (int)lround(24 * (d->scale > 0.5 ? d->scale : 1.0))};
        fill(dc, badge, RGB(20, 24, 34));
        frame(dc, badge, col);
        label(dc, (Box){badge.x + 6, badge.y, badge.w - 10, badge.h}, tag, col,
              d->font ? d->font : app.bold, DT_LEFT);
        RestoreDC(dc, -1);
    }
}
void ip_draw_loupe(Dialog *d, DRAWITEMSTRUCT *di) {
    HDC dc = di->hDC;
    int w = di->rcItem.right - di->rcItem.left;
    int h = di->rcItem.bottom - di->rcItem.top;
    fill(dc, (Box){0, 0, w, h}, RGB(12, 12, 14));
    if (w <= 4 || h <= 4 || R.passes < 2)
        return;
    int p = clamp(d->ip_pair, 0, R.passes - 2);
    const Image *a = app.img + p;
    const Image *b = app.img + p + 1;
    if (!a->data || !b->data) {
        label(dc, (Box){0, 0, w, h}, L"Load both passes to preview seam blend", RGB(180, 180, 180),
              d->font ? d->font : app.font, DT_CENTER);
        return;
    }
    int ax, ay, bx, by;
    ip_get_points(d, &ax, &ay, &bx, &by);
    int half = 48;
    BITMAPINFO bi = {.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    uint32_t *bits = malloc((size_t)w * h * 4);
    if (!bits)
        return;
    for (int y = 0; y < h; y++) {
        int dy = (y * (half * 2 + 1)) / h - half;
        for (int x = 0; x < w; x++) {
            int dx = (x * (half * 2 + 1)) / w - half;
            int va = sample(a, ax + dx, ay + dy);
            int vb = sample(b, bx + dx, by + dy);
            // Anaglyph blend: Red = Pass B, Green+Blue = Pass A (perfect alignment = neutral gray!)
            bits[(size_t)y * w + x] = ((uint32_t)vb << 16) | ((uint32_t)va << 8) | (uint32_t)va;
        }
    }
    SetDIBitsToDevice(dc, 0, 0, w, h, 0, 0, 0, h, bits, &bi, DIB_RGB_COLORS);
    free(bits);
    line(dc, w / 2 - 14, h / 2, w / 2 + 14, h / 2, RGB(255, 255, 0));
    line(dc, w / 2, h / 2 - 14, w / 2, h / 2 + 14, RGB(255, 255, 0));
}
bool ip_canvas_input(Dialog *d, UINT msg, int x, int y, int delta) {
    int slot = -1;
    if (d->view.drag)
        slot = clamp(d->view.active, 0, 1);
    else {
        for (int i = 0; i < 2; i++)
            if (inside(d->panes[i], x, y))
                slot = i;
    }
    if (slot < 0)
        return false;
    int p = clamp(d->ip_pair, 0, max_i(0, R.passes - 2));
    int pass = slot == 0 ? p : min_i(R.passes - 1, p + 1);
    Box b = d->panes[slot];
    const Image *im = app.img + pass;
    if (!im->data)
        return true;
    double pz = view_pzoom(&d->view, slot);
    int ox = view_pox(&d->view, slot), oy = view_poy(&d->view, slot);
    double z = ip_mag(b, im, pz);
    int mx = clamp(ox + (int)((x - b.x) / z), 0, im->w - 1);
    int my = clamp(oy + (int)((y - b.y) / z), 0, im->h - 1);
    d->view.active = slot;
    if (msg == WM_MOUSEWHEEL) {
        double notches = (double)delta / 120.0;
        if (notches < -4.0)
            notches = -4.0;
        if (notches > 4.0)
            notches = 4.0;
        double nz = pz * pow(1.22, notches);
        if (nz < 0.5)
            nz = 0.5;
        if (nz > 32.0)
            nz = 32.0;
        double z1 = ip_mag(b, im, nz);
        int nox = clamp(mx - (int)((x - b.x) / z1), 0, max_i(0, im->w - (int)(b.w / z1)));
        int noy = clamp(my - (int)((y - b.y) / z1), 0, max_i(0, im->h - (int)(b.h / z1)));
        view_set_pane(&d->view, slot, nz, nox, noy);
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if ((msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) && (GetKeyState(VK_SHIFT) & 0x8000)) {
        double factor = msg == WM_LBUTTONDOWN ? 1.5 : (1.0 / 1.5);
        double nz = pz * factor;
        if (nz < 0.5)
            nz = 0.5;
        if (nz > 32.0)
            nz = 32.0;
        double z1 = ip_mag(b, im, nz);
        int nox = clamp(mx - (int)((x - b.x) / z1), 0, max_i(0, im->w - (int)(b.w / z1)));
        int noy = clamp(my - (int)((y - b.y) / z1), 0, max_i(0, im->h - (int)(b.h / z1)));
        view_set_pane(&d->view, slot, nz, nox, noy);
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if (msg == WM_LBUTTONDOWN) {
        ip_set_point(d, slot, mx, my);
        return true;
    }
    if (msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN) {
        d->view.drag = 2;
        d->view.px = x;
        d->view.py = y;
        d->view.sx = ox;
        d->view.sy = oy;
        if (!app.test)
            SetCapture(d->canvas);
        return true;
    }
    if (msg == WM_MOUSEMOVE && d->view.drag == 2) {
        int nox = clamp(d->view.sx - (int)((x - d->view.px) / z), 0, max_i(0, im->w - (int)(b.w / z)));
        int noy = clamp(d->view.sy - (int)((y - d->view.py) / z), 0, max_i(0, im->h - (int)(b.h / z)));
        view_set_pane(&d->view, slot, pz, nox, noy);
        InvalidateRect(d->canvas, NULL, FALSE);
        return true;
    }
    if (msg == WM_RBUTTONUP || msg == WM_MBUTTONUP) {
        d->view.drag = 0;
        if (!app.test && GetCapture() == d->canvas)
            ReleaseCapture();
        return true;
    }
    return false;
}
