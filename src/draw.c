#include "aoi.h"
#include <string.h>

#define BLACK RGB(0, 0, 0)
#define WHITE RGB(255, 255, 255)
#define FACE RGB(240, 240, 240)
#define BORDER RGB(127, 157, 185)
#define YELLOW RGB(255, 238, 48)
#define CYAN RGB(0, 238, 238)
#define BLUE RGB(0, 68, 255)
#define PINK RGB(255, 0, 255)
#define RED RGB(245, 20, 20)
#define B(x, y, w, h) ((Box){x, y, w, h})
static Box inset(Box b, int n) {
    return B(b.x + n, b.y + n, b.w - 2 * n, b.h - 2 * n);
}
static void ui_surface_init(Surface *s, int w, int h) {
    if (w == s->w && h == s->h)
        return;
    surface_free(s);
    BITMAPINFO bi = {.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    s->dc = CreateCompatibleDC(NULL);
    s->bitmap = CreateDIBSection(s->dc, &bi, DIB_RGB_COLORS, &s->bits, NULL, 0);
    s->old = SelectObject(s->dc, s->bitmap);
    s->w = w;
    s->h = h;
    SetBkMode(s->dc, TRANSPARENT);
}
static void ui_surface_free(Surface *s) {
    if (s->dc) {
        SelectObject(s->dc, s->old);
        DeleteObject(s->bitmap);
        DeleteDC(s->dc);
    }
    *s = (Surface){0};
}
void fill(HDC dc, Box b, COLORREF color) {
    RECT r = rect(b);
    SetDCBrushColor(dc, color);
    FillRect(dc, &r, GetStockObject(DC_BRUSH));
}
void frame(HDC dc, Box b, COLORREF color) {
    RECT r = rect(b);
    SetDCBrushColor(dc, color);
    FrameRect(dc, &r, GetStockObject(DC_BRUSH));
}
void label(HDC dc, Box b, Str text, COLORREF color, HFONT font, int align) {
    RECT r = rect(b);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ old = SelectObject(dc, font);
    DrawTextW(dc, text, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | align);
    SelectObject(dc, old);
}
void line(HDC dc, int x, int y, int x1, int y1, COLORREF color) {
    HGDIOBJ pen = SelectObject(dc, GetStockObject(DC_PEN));
    SetDCPenColor(dc, color);
    MoveToEx(dc, x, y, NULL);
    LineTo(dc, x1, y1);
    SelectObject(dc, pen);
}
static void gradient(HDC dc, Box b, COLORREF a, COLORREF z) {
    int n = max_i(1, b.h - 1);
    for (int i = 0; i < b.h; i++) {
#define MIX(fn) ((fn(a) * (n - i) + fn(z) * i) / n)
        fill(dc, B(b.x, b.y + i, b.w, 1), RGB(MIX(GetRValue), MIX(GetGValue), MIX(GetBValue)));
#undef MIX
    }
}
static void bevel(HDC dc, Box b, COLORREF a, COLORREF c) {
    frame(dc, b, c);
    line(dc, b.x, b.y, b.x + b.w - 1, b.y, a);
    line(dc, b.x, b.y, b.x, b.y + b.h - 1, a);
}
static void button(HDC dc, Box b, Str s) {
    fill(dc, b, RGB(236, 236, 232));
    bevel(dc, b, WHITE, RGB(96, 96, 96));
    label(dc, b, s, BLACK, app.font, DT_CENTER);
}
static void icon(HDC dc, int id, int x, int y) {
    switch (id) {
        case 57600:
            fill(dc, B(x + 3, y, 13, 18), WHITE);
            frame(dc, B(x + 3, y, 13, 18), BLACK);
            line(dc, x + 10, y, x + 15, y + 5, BLACK);
            frame(dc, B(x + 10, y, 6, 6), BLACK);
            break;
        case 57601:
            fill(dc, B(x, y + 3, 8, 4), RGB(232, 194, 74));
            fill(dc, B(x, y + 5, 18, 11), RGB(232, 194, 74));
            frame(dc, B(x, y + 5, 18, 11), BLACK);
            fill(dc, B(x + 1, y + 8, 17, 8), RGB(247, 218, 110));
            frame(dc, B(x, y + 8, 18, 8), BLACK);
            break;
        case 57603:
            fill(dc, B(x + 1, y + 1, 16, 16), RGB(141, 139, 47));
            frame(dc, B(x + 1, y + 1, 16, 16), BLACK);
            fill(dc, B(x + 4, y + 1, 10, 7), RGB(220, 220, 220));
            frame(dc, B(x + 4, y + 1, 10, 7), BLACK);
            fill(dc, B(x + 5, y + 10, 8, 7), BLACK);
            fill(dc, B(x + 9, y + 11, 3, 4), RGB(155, 155, 155));
            break;
        case 32915:
            frame(dc, B(x + 1, y + 1, 17, 17), WHITE);
            for (int j = 0; j < 4; j++)
                frame(dc, B(x + 4 + (j & 1) * 7, y + 4 + j / 2 * 7, 4, 4), WHITE);
            break;
        case 32918:
            line(dc, x + 2, y + 2, x + 2, y + 15, WHITE);
            for (int j = 0; j < 3; j++)
                line(dc, x, y + 2 + 6 * j, x + 5, y + 2 + 6 * j, WHITE);
            frame(dc, B(x + 6, y + 2, 11, 7), WHITE);
            frame(dc, B(x + 10, y + 10, 7, 6), WHITE);
            break;
        case 32917:
            frame(dc, B(x + 1, y + 1, 4, 4), WHITE);
            frame(dc, B(x + 1, y + 8, 4, 4), WHITE);
            frame(dc, B(x + 6, y + 3, 8, 9), WHITE);
            frame(dc, B(x + 10, y + 9, 7, 7), WHITE);
            break;
        case 32916:
            line(dc, x + 1, y, x + 1, y + 18, WHITE);
            line(dc, x + 16, y, x + 16, y + 18, WHITE);
            frame(dc, B(x + 4, y + 3, 10, 12), WHITE);
            break;
    }
}
static void draw_tools(HDC dc, Layout *l) {
    fill(dc, l->bar, FACE);
    bevel(dc, l->bar, WHITE, RGB(160, 160, 160));
    for (int i = 0; toolbar[i].id != -2; i++) {
        const Toolbar *t = toolbar + i;
        Box b = l->tool[i];
        if (!b.w)
            continue;
        if (t->id == 32929 && app.toolbar_variant == 2) {
            Box extra = l->tool[49];
            line(dc, extra.x + 3, extra.y + 2, extra.x + 3, extra.y + extra.h - 2, RGB(155, 155, 155));
        }
        if (t->id <= 0) {
            for (int j = 2; j < b.h - 2; j += t->id ? 3 : 1)
                fill(dc, B(b.x + 2, b.y + j, 1, 1), RGB(164, 164, 164));
            line(dc, b.x + 3, b.y + 2, b.x + 3, b.y + b.h - 2, WHITE);
            continue;
        }
        bool down = app.pressed == t->id;
        int top = b.h / 2;
        gradient(dc, B(b.x, b.y, b.w, top), app.hover == t->id ? RGB(77, 118, 255) : RGB(27, 54, 255),
                 RGB(0, 0, 238));
        gradient(dc, B(b.x, b.y + top, b.w, b.h - top), RGB(0, 0, 238), RGB(0, 0, 168));
        bevel(dc, b, down ? BLACK : RGB(102, 136, 255), down ? WHITE : RGB(0, 0, 85));
        if ((app.auto_run && t->id == 32931) || (app.live && t->id == 32930))
            frame(dc, inset(b, 1), YELLOW);
        b.x += down;
        b.y += down;
        if (!*t->a) {
            icon(dc, t->id, b.x + (b.w - 18) / 2, b.y + (b.h - 18) / 2);
            continue;
        }
        for (int j = 0; j < 2; j++) {
            Str s = j ? t->b : t->a;
            if (!*s)
                continue;
            int sh = ui_px(13);
            Box part = B(b.x, b.y + top - (*t->b || *t->red ? sh : sh / 2) + j * sh, b.w, sh + 1);
            COLORREF color = !j && (t->id == 32943 || t->id == 32991) ? RGB(255, 96, 72) : WHITE;
            part.y++;
            label(dc, part, s, BLACK, app.tool, DT_CENTER);
            part.y--;
            label(dc, part, s, color, app.tool, DT_CENTER);
        }
        if (t->id == 33010)
            line(dc, b.x + 5, b.y + top + 1, b.x + b.w - 5, b.y + top + 1, WHITE);
        if (*t->red) {
            int bw = ui_px(10), bh = ui_px(11);
            Box badge = *t->b ? B(b.x + b.w - bw - 1, b.y + 1, bw, bh) : B(b.x, b.y + top, b.w, ui_px(13));
            if (*t->b)
                fill(dc, badge, RGB(0, 0, 150));
            label(dc, badge, t->red, RGB(255, 96, 72), app.small, DT_CENTER);
        }
    }
}
void draw_image(HDC dc, Box dest, const Image *im, Box src) {
    if (!im->data || dest.w <= 0 || dest.h <= 0 || src.w <= 0 || src.h <= 0)
        return;
    int scale = im->small && src.w >= 4 * dest.w && src.h >= 4 * dest.h ? 4 : 1;
    int w = im->w / scale, h = im->h / scale;
    const u8 *data = scale == 4 ? im->small : im->data;
    // Our scratch surfaces are top-down, so a clipped nearest-neighbour row
    // can be written directly. GDI's palette expansion scans large source rows
    // even when the viewport only contains a few hundred columns.
    DIBSECTION dib;
    POINT origin = {0};
    GetViewportOrgEx(dc, &origin);
    if (!origin.x && !origin.y && dest.w <= 8192 &&
        GetObjectW(GetCurrentObject(dc, OBJ_BITMAP), sizeof(dib), &dib) == sizeof(dib) && dib.dsBm.bmBits &&
        dib.dsBm.bmBitsPixel == 32 && dest.x >= 0 && dest.y >= 0 && dest.x + dest.w <= dib.dsBm.bmWidth &&
        dest.y + dest.h <= dib.dsBm.bmHeight) {
        int columns[8192];
        for (int j = 0; j < dest.w; j++) {
            int x = src.x + (int)((int64_t)j * src.w / dest.w);
            columns[j] = x < 0 || x >= im->w ? -1 : min_i(w - 1, x / scale);
        }
        GdiFlush();
        for (int j = 0; j < dest.h; j++) {
            int sy = src.y + (int)((int64_t)j * src.h / dest.h);
            uint32_t *to =
                (uint32_t *)((u8 *)dib.dsBm.bmBits + (size_t)(dest.y + j) * dib.dsBm.bmWidthBytes) + dest.x;
            if (sy < 0 || sy >= im->h) {
                memset(to, 0, dest.w * 4);
                continue;
            }
            const u8 *row = data + (size_t)min_i(h - 1, sy / scale) * w;
            for (int i = 0; i < dest.w; i++)
                to[i] = columns[i] < 0 ? 0 : row[columns[i]] * 0x010101u;
        }
        return;
    }
    static struct {
        BITMAPINFOHEADER hdr;
        RGBQUAD palette[256];
    } gray;
    if (!gray.hdr.biSize)
        for (int i = 0; i < 256; i++)
            gray.palette[i] = (RGBQUAD){i, i, i, 0};
    gray.hdr = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), w, -h, 1, 8, BI_RGB};
    if (!(w & 3) && src.x >= 0 && src.y >= 0 && src.x + src.w <= im->w && src.y + src.h <= im->h) {
        int sy = src.y / scale, sh = max_i(1, src.h / scale);
        // Supply only the visible rows. GDI otherwise processes the entire strip.
        gray.hdr.biHeight = -sh;
        StretchDIBits(dc, dest.x, dest.y, dest.w, dest.h, src.x / scale, 0, max_i(1, src.w / scale), sh,
                      data + (size_t)sy * w, (BITMAPINFO *)&gray, DIB_RGB_COLORS, SRCCOPY);
    } else {
        int stride = (dest.w + 3) & ~3;
        u8 *tmp = malloc((size_t)stride * dest.h);
        if (!tmp)
            return;
        for (int y = 0; y < dest.h; y++)
            for (int x = 0; x < dest.w; x++)
                tmp[y * stride + x] = (u8)sample(im, src.x + (int)((int64_t)x * src.w / dest.w),
                                                 src.y + (int)((int64_t)y * src.h / dest.h));
        gray.hdr.biHeight = -dest.h;
        gray.hdr.biWidth = dest.w;
        SetDIBitsToDevice(dc, dest.x, dest.y, dest.w, dest.h, 0, 0, 0, dest.h, tmp, (BITMAPINFO *)&gray,
                          DIB_RGB_COLORS);
        free(tmp);
    }
}
static Box projection(Box pane, Box b, int ox, int oy, double z) {
    return B(pane.x + (int)((b.x - ox) * z), pane.y + (int)((b.y - oy) * z), max_i(1, (int)(b.w * z)),
             max_i(1, (int)(b.h * z)));
}
static double magnification(Box pane, const Image *im, double zoom) {
    return (double)pane.w * (zoom > 0.1 ? zoom : 1.0) / max_i(1, im->w ? im->w : 8192);
}
static COLORREF layer_tint(int layer) {
    switch (layer) {
        case 1038: return RGB(0, 110, 255);   // Edge line
        case 1041: return RGB(100, 180, 255); // PSR mask
        case 1042: return RGB(60, 230, 130);  // PSR ptn mask
        case 1043: return RGB(255, 220, 40);  // LPR
        case 1044: return RGB(0, 235, 255);   // PSR mask II
        case 1046: return RGB(255, 90, 235);  // E1
        case 1047: return RGB(255, 160, 48);  // E2
        case 1048: return RGB(140, 255, 90);  // E3
        case 1049: return RGB(255, 120, 175); // E4
        case 1053: return RGB(180, 140, 255); // PSR ptn mask II
        case 2347: return RGB(80, 255, 210);  // ExtPM1
        case 2348: return RGB(64, 215, 140);  // ExtPM2
        default:   return RGB(0, 220, 110);
    }
}
void draw_panes(HDC dc, Box panes[3], View *v, Dialog *d) {
    for (int i = 0; i < 3; i++) {
        Box b = panes[i];
        if (!b.w)
            continue;
        int p = v->view ? v->view - 1 : (v->active / 3) * 3 + i;
        Image *im = &app.img[p];
        if (d && d->mode == 7 && d->cam.data && v->active == p)
            im = &d->cam;
        SaveDC(dc);
        IntersectClipRect(dc, b.x, b.y, b.x + b.w, b.y + b.h);
        fill(dc, b, BLACK);
        double pz = view_pzoom(v, p);
        int pox = view_pox(v, p), poy = view_poy(v, p);
        double z = magnification(b, im, pz);
        if (im->data && number(&R, 114, 1010, 1)) {
            int sw = min_i(im->w - pox, (int)ceil(b.w / z)), sh = min_i(im->h - poy, (int)ceil(b.h / z));
            if (sw > 0 && sh > 0)
                draw_image(dc, B(b.x, b.y, (int)round(sw * z), (int)round(sh * z)), im,
                           B(pox, poy, sw, sh));
        }
        if (p < R.passes) {
            if (!p)
                line(dc, b.x, b.y, b.x, b.y + b.h, CYAN);
            if (p == 0 || p == R.passes - 1) {
                int width = max_i(1, R.vw / R.passes);
                double frac = (double)(p ? R.sin[16] - p * width : R.sin[10]) / width;
                if (frac <= 0 || frac >= 1)
                    frac = p ? .955 : .127;
                int x = b.x + (int)(frac * b.w * (pz > 0.1 ? pz : 1.0) - pox * z);
                fill(dc, B(x, b.y, app.edges ? 3 : 2, b.h), BLUE);
            }
            if (app.edges && im->data) {
                Box e;
                if (measure_edges(im, &e))
                    frame(dc, projection(b, e, pox, poy, z), RGB(0, 255, 80));
            }
            fill(dc, B(b.x + b.w - 2, b.y, 2, b.h), p == R.passes - 1 ? YELLOW : CYAN);
        } else
            line(dc, b.x, b.y, b.x, b.y + b.h, RGB(50, 50, 50));
        if (im->data && (d || app.show_mask || number(&R, 114, 1009, 0))) {
            bool display_all = d && d->id == 111 && checked(d, 2611);
            POINT upos_lbl[64];
            int upos_lbl_n = 0;
            for (int j = 0; j < R.masks.n; j++) {
                const Object *o = R.masks.obj + j;
                if (o->removed || o->bank != bank_for(app.side, p))
                    continue;
                if (d && d->id == 111 && !teach_visible(d, o, display_all))
                    continue;
                const Alignment *a = app.results.alignment + p;
                bool adjust = !d && app.results.valid && a->hits;
                // Real CODE 0x0F Edge line polylines (circles, PCB frame, barcode)
                if (o->edge_pt_cnt >= 2 && R.masks.edge_pts) {
                    COLORREF ec = o->selected ? RED : RGB(0, 88, 255);
                    int prev_x = 0, prev_y = 0;
                    for (int k = 0; k < o->edge_pt_cnt; k++) {
                        POINT pt = R.masks.edge_pts[o->edge_pt_off + k];
                        int sx = b.x + (int)((pt.x - pox) * z);
                        int sy = b.y + (int)((pt.y - poy) * z);
                        if (k > 0) {
                            line(dc, prev_x, prev_y, sx, sy, ec);
                            line(dc, prev_x + 1, prev_y, sx + 1, sy, ec);
                        }
                        prev_x = sx;
                        prev_y = sy;
                    }
                    POINT fp = R.masks.edge_pts[o->edge_pt_off];
                    int fx = b.x + (int)((fp.x - pox) * z);
                    int fy = b.y + (int)((fp.y - poy) * z);
                    wchar_t idx_s[16];
                    fmt(idx_s, L"%d", o->uid);
                    label(dc, B(fx + 3, fy - ui_px(15), ui_px(32), ui_px(17)), idx_s, WHITE, app.bold, DT_LEFT);
                    continue;
                }
                Box ov = projection(b, adjust ? aligned_box(o->box, a) : o->box, pox, poy, z);
                // Real CODE 0x0C Unit position markers (yellow <2, blue >=2)
                if (o->mode == 0 && R.ati_format) {
                    COLORREF uc = o->selected ? RED : (o->uid <= 2 ? YELLOW : RGB(40, 128, 255));
                    Box uov = B(ov.x, ov.y, max_i(6, ov.w), max_i(6, ov.h));
                    frame(dc, uov, uc);
                    int cx = uov.x + uov.w / 2, cy = uov.y + uov.h / 2;
                    line(dc, cx - 4, cy, cx + 4, cy, uc);
                    line(dc, cx, cy - 4, cx, cy + 4, uc);
                    int lx = uov.x + 2, ly = max_i(b.y + 2, uov.y - ui_px(15));
                    for (int dl = 0; dl < upos_lbl_n; dl++)
                        if (abs(lx - upos_lbl[dl].x) < 12 && abs(ly - upos_lbl[dl].y) < 12)
                            lx += 11;
                    if (upos_lbl_n < LEN(upos_lbl))
                        upos_lbl[upos_lbl_n++] = (POINT){lx, ly};
                    wchar_t idx_s[16];
                    fmt(idx_s, L"%d", o->uid);
                    label(dc, B(lx, ly, ui_px(24), ui_px(16)), idx_s, WHITE, app.bold, DT_LEFT);
                    continue;
                }
                COLORREF color = o->selected ? YELLOW : o->mode == 2 ? (R.ati_format ? layer_tint(o->layer) : RGB(0, 255, 55)) : CYAN;
                if (o->disabled) {
                    frame(dc, ov, o->selected ? YELLOW : RGB(170, 170, 170));
                    label(dc, B(ov.x, ov.y - ui_px(16), ui_px(54), ui_px(16)), L"OFF", RGB(220, 220, 220), app.bold, DT_LEFT);
                    continue;
                }
                if (o->nspan && o->mode == 2 && (o->selected || z >= (R.ati_format ? .04 : .5)) && ov.y < b.y + b.h &&
                    ov.y + ov.h > b.y) {
                    COLORREF tint = o->selected ? RGB(255, 220, 22) : (R.ati_format ? layer_tint(o->layer) : RGB(0, 180, 78));
                    int step = R.ati_format ? max_i(1, (int)(1.0 / (z > 0.01 ? z : 0.01))) : 1;
                    if (R.ati_format && z >= 0.35)
                        step = 1;
                    for (int k = 0; k < o->nspan; k++) {
                        Span span = R.masks.spans[o->span + k];
                        if (R.ati_format && step > 1 && (span.y % step) != 0)
                            continue;
                        int x0 = span.x0, y0 = span.y, x1 = span.x1, y1 = span.y;
                        if (adjust) {
                            aligned_point(a, span.x0, span.y, &x0, &y0);
                            aligned_point(a, span.x1, span.y, &x1, &y1);
                        }
                        Box row = projection(b, B(x0, y0, x1 - x0 + 1, 1), pox, poy, z);
                        int end_y = b.y + (int)((y1 - poy) * z);
                        if (max_i(row.y, end_y) >= b.y && min_i(row.y, end_y) < b.y + b.h &&
                            (R.ati_format || row.y % 3 == 0 || z > 1))
                            line(dc, row.x, row.y, max_i(row.x + 1, row.x + row.w), end_y, tint);
                    }
                }
                if (o->mode == 18) {
                    int n = clamp(o->arg[0], 1, min_i(o->box.w, 1024));
                    for (int col = 1; col < n; col++) {
                        int x = o->box.x + (int)(((int64_t)o->box.w * col + n - 1) / n);
                        int u = x, ny = o->box.y, u2 = x, v2 = ny + o->box.h - 1;
                        if (adjust) {
                            aligned_point(a, x, ny, &u, &ny);
                            aligned_point(a, x, v2, &u2, &v2);
                        }
                        line(dc, b.x + (int)((u - pox) * z), b.y + (int)((ny - poy) * z),
                             b.x + (int)((u2 - pox) * z), b.y + (int)((v2 - poy) * z), color);
                    }
                }
                frame(dc, ov, color);
                if (o->selected)
                    frame(dc, inset(ov, -1), YELLOW);
            }
        }
        if ((!d && number(&R, 114, 1007, 1)) || (d && checked(d, 1387))) {
            for (int j = 0; j < app.results.n; j++) {
                Defect *ng = app.results.items + j;
                if (ng->p != p)
                    continue;
                Box ov = projection(b, ng->box, pox, poy, z);
                if (ov.y > b.y + b.h || ov.y + ov.h < b.y)
                    continue;
                COLORREF color = app.selected == j ? YELLOW : RED;
                frame(dc, ov, color);
                if (app.selected == j)
                    frame(dc, inset(ov, -1), color);
                if (number(&R, 114, 1004, 0) || app.selected == j) {
                    wchar_t s[64];
                    fmt(s, L"%d  %lc", j + 1, L'a' + ng->rank);
                    label(dc, B(ov.x, ov.y - ui_px(17), ui_px(80), ui_px(16)), s, color, app.bold, DT_LEFT);
                }
            }
        }
        if (d && (d->id == 154 || d->id == 147))
            draw_markers(dc, d, p, b, z);
        if (v->roi.w && v->roi_pass == p) {
            Box ov = projection(b, v->roi, pox, poy, z);
            frame(dc, ov, YELLOW);
            frame(dc, inset(ov, 1), BLACK);
            wchar_t s[64];
            fmt(s, L"%d x %d", v->roi.w, v->roi.h);
            label(dc, B(ov.x, ov.y - ui_px(17), ui_px(112), ui_px(16)), s, YELLOW, app.bold, DT_LEFT);
        }
        if (app.gray && v->active == p && im->data) {
            Box point = projection(b, B(v->mx, v->my, 1, 1), pox, poy, z);
            line(dc, b.x, point.y, b.x + b.w, point.y, CYAN);
            line(dc, point.x, b.y, point.x, b.y + b.h, CYAN);
            wchar_t text[32];
            fmt(text, L"GV %03d", v->gv);
            label(dc, B(point.x + 5, point.y - ui_px(18), ui_px(80), ui_px(18)), text, YELLOW, app.bold, DT_LEFT);
        }
        wchar_t title[40];
        if (p < image_count()) {
            if (fabs(pz - 1.0) > 0.02)
                fmt(title, L"%ls-%d  %.1fX", prefix[app.side], p, pz);
            else
                fmt(title, L"%ls-%d", prefix[app.side], p);
        } else
            fmt(title, L"%d", p);
        int bw = p < image_count() ? ui_px(fabs(pz - 1.0) > 0.02 ? (p >= 10 ? 94 : 86) : (p >= 10 ? 56 : 48))
                                   : ui_px(28);
        int bh = ui_px(20);
        Box badge = B(b.x + b.w - bw - 7, b.y + 8, bw, bh);
        fill(dc, badge, RGB(255, 255, 168));
        frame(dc, badge, BLACK);
        if (v->active == p)
            frame(dc, inset(badge, -1), RGB(255, 136, 0));
        label(dc, badge, title, BLACK, app.bold, DT_CENTER);
        RestoreDC(dc, -1);
    }
}

static void number_box(HDC dc, Box b, int n, bool spin, bool focus) {
    fill(dc, b, WHITE);
    frame(dc, b, focus ? BLUE : BORDER);
    if (spin) {
        Box part = B(b.x + b.w - 14, b.y, 14, b.h / 2);
        for (int i = 0; i < 2; i++) {
            fill(dc, part, FACE);
            bevel(dc, part, WHITE, RGB(144, 144, 144));
            for (int j = 0; j < 3; j++)
                fill(dc, B(part.x + 6 - j, part.y + (i ? 5 - j : 3 + j), 1 + 2 * j, 1), BLACK);
            part.y += part.h;
        }
        b.w -= 14;
    }
    wchar_t s[16];
    fmt(s, L"%d", n);
    if (focus && app.edit_first)
        fill(dc, inset(b, 2), RGB(0, 120, 215));
    label(dc, inset(b, 2), s, focus && app.edit_first ? WHITE : BLACK, app.font, DT_RIGHT);
}
static void header(HDC dc, Box b, Str name) {
    int mid = b.h / 2;
    gradient(dc, B(b.x, b.y, b.w, mid), RGB(184, 204, 228), RGB(238, 243, 251));
    gradient(dc, B(b.x, b.y + mid, b.w, b.h - mid), RGB(238, 243, 251), RGB(184, 204, 228));
    frame(dc, b, RGB(128, 128, 128));
    label(dc, b, name, BLACK, app.italic, DT_CENTER);
}
static void draw_reject(HDC dc, Layout *l) {
    Box b = l->reject, g = l->grid;
    header(dc, b, L"REJECT VIEWER");
    label(dc, B(b.x + 5, b.y, ui_px(60), b.h), L"Defects :", BLACK, app.font, DT_LEFT);
    number_box(dc, B(b.x + ui_px(62), b.y + ui_px(3), ui_px(46), b.h - ui_px(6)), app.results.n, false, false);
    number_box(dc, l->page, app.rv_page, true, false);
    fill(dc, g, BLACK);
    for (int i = 0; i < 25; i++) {
        int col = i % 5, row = i / 5, j = app.rv_page * 25 + i;
        Box cell = B(g.x + g.w * col / 5, g.y + g.h * row / 5, g.w * (col + 1) / 5 - g.w * col / 5,
                     g.h * (row + 1) / 5 - g.h * row / 5);
        if (j < app.results.n) {
            Defect d = app.results.items[j];
            Box src = d.box;
            int side = max_i(48, max_i(src.w, src.h) * 2);
            src = B(src.x + src.w / 2 - side / 2, src.y + src.h / 2 - side / 2, side, side);
            draw_image(dc, cell, app.img + d.p, src);
            Box ov = B(cell.x + (d.box.x - src.x) * cell.w / side, cell.y + (d.box.y - src.y) * cell.h / side,
                       max_i(2, d.box.w * cell.w / side), max_i(2, d.box.h * cell.h / side));
            frame(dc, ov, RED);
            wchar_t count[36];
            fmt(count, L"%d %lc", j + 1, L'a' + d.rank);
            fill(dc, B(cell.x + 1, cell.y + 1, ui_px(34), ui_px(14)), BLACK);
            label(dc, B(cell.x + 2, cell.y + 1, ui_px(34), ui_px(14)), count, YELLOW, app.small, DT_LEFT);
        }
        line(dc, cell.x, cell.y, cell.x + cell.w, cell.y, RGB(0, 0, 255));
        line(dc, cell.x, cell.y, cell.x, cell.y + cell.h, RGB(0, 0, 255));
        if ((inside(cell, app.mousex, app.mousey) || app.selected == j) && j < app.results.n)
            frame(dc, inset(cell, 1), YELLOW);
    }
    frame(dc, g, RGB(0, 0, 255));
}
static void draw_hist(HDC dc, Layout *l) {
    Box h = l->hist, p = l->profile, a = l->params;
    header(dc, B(l->grid.x, l->grid.y + l->grid.h + 3, l->grid.w, ui_px(24)), L"HISTOGRAM");
    label(dc, B(h.x, h.y - ui_px(18), h.w, ui_px(18)), L"Histogram", BLACK, app.font, DT_LEFT);
    label(dc, B(p.x, p.y - ui_px(18), p.w, ui_px(18)), L"Profile", BLACK, app.font, DT_LEFT);
    fill(dc, h, WHITE);
    fill(dc, p, WHITE);
    Image *im = &app.img[V.active];
    int ry = clamp(V.my, 0, max_i(0, im->h - 1));
    for (int j = 1; j < 4; j++)
        line(dc, h.x + j * h.w / 4, h.y, h.x + j * h.w / 4, h.y + h.h, RGB(200, 200, 200));
    if (im->data) {
        int maxv = 1;
        for (int j = 0; j < 256; j++)
            maxv = max_i(maxv, im->hist[j]);
        for (int i = 1; i < h.w - 1; i++) {
            int freq = im->hist[i * 256 / h.w];
            int v = (int)(sqrt((double)freq / maxv) * (h.h - 4));
            if (v)
                line(dc, h.x + i, h.y + h.h - 2, h.x + i, h.y + h.h - v - 2, RGB(0, 0, 150));
            int gv = sample(im, i * im->w / p.w, ry);
            line(dc, p.x + i, p.y + p.h - 2, p.x + i, p.y + p.h - 2 - gv * (p.h - 3) / 255, RGB(0, 0, 132));
        }
    }
    for (int j = 0; j < 3; j++) {
        int gv = j == 0 ? R.gv[app.side == 1 && R.gv[1] > 0 ? 1 : 0] : R.gv[j * 2];
        if ((j == 1 && !R.upper) || (j == 2 && !R.lower))
            continue;
        int x = h.x + 1 + gv * (h.w - 3) / 255, y = p.y + p.h - 2 - gv * (p.h - 3) / 255;
        COLORREF c = j ? RGB(240, 195, 0) : PINK;
        fill(dc, B(x, h.y + 1, 2, h.h - 2), c);
        fill(dc, B(p.x + 1, y, p.w - 2, 1), c);
    }
    line(dc, h.x + 1, h.y, h.x + 1, h.y + h.h, RED);
    line(dc, h.x + h.w - 2, h.y, h.x + h.w - 2, h.y + h.h, RED);
    line(dc, p.x, p.y + p.h - 2, p.x + p.w, p.y + p.h - 2, RED);
    frame(dc, p, RGB(64, 64, 64));
    frame(dc, h, RGB(64, 64, 64));
    Str names[] = {L"Refence GV", L"PSR Refence GV", L"Upper threshold", L"Offset",        L"Lower threshold",
                   L"Average",    L"Left odd avg",   L"Right odd avg",   L"Left even avg", L"Right even avg"};
    double avg[4];
    row_stats(im, ry, avg);
    int values[] = {(int)round(im->mean), (int)round(avg[1]), (int)round(avg[3]), (int)round(avg[0]),
                    (int)round(avg[2])};
    for (int j = 0; j < 10; j++) {
        int x = a.x + 7 + (j % 2) * a.w / 2, y = a.y + ui_px(5) + j / 2 * ui_px(24);
        if (j == 2 || j == 4) {
            int chk = ui_px(13);
            RECT rc = {x, y + ui_px(3), x + chk, y + ui_px(3) + chk};
            DrawFrameControl(dc, &rc, DFC_BUTTON,
                             DFCS_BUTTONCHECK | ((j == 2 ? R.upper : R.lower) ? DFCS_CHECKED : 0));
            x += chk + 3;
        }
        int right = a.x + a.w * (1 + j % 2) / 2 - ui_px(60);
        label(dc, B(x, y, right - x, ui_px(20)), names[j], BLACK, app.small, DT_LEFT);
        if (j < 5)
            number_box(dc, l->field[j], R.gv[j], true, j == app.editing);
        else {
            number_box(dc, B(right + (j == 5 ? 0 : ui_px(6)), y, j == 5 ? ui_px(32) : ui_px(46), ui_px(20)),
                       values[j - 5], false, false);
            if (j == 5)
                label(dc, B(right + ui_px(34), y, ui_px(22), ui_px(20)), L"GV", BLACK, app.font, DT_LEFT);
        }
    }
}
static void status_field(HDC dc, Box b, Str s, COLORREF color) {
    b = inset(b, 1);
    bevel(dc, b, RGB(170, 170, 170), WHITE);
    label(dc, inset(b, 2), s, color, app.font, DT_CENTER);
}
double cost[6] = {0};
static void ui_paint_main(void) {
    uint64_t tick = SDL_GetPerformanceCounter();
#define CLOCK(i)                                                                                               \
    if (app.test) {                                                                                            \
        GdiFlush();                                                                                            \
        uint64_t time = SDL_GetPerformanceCounter();                                                           \
        cost[i] += (double)(time - tick) / SDL_GetPerformanceFrequency();                                      \
        tick = time;                                                                                           \
    }
    int w, h;
    SDL_GetRendererOutputSize(app.renderer, &w, &h);
    if (w < 400 || h < 300 || (!app.test && IsIconic(app.hwnd)))
        return;
    Surface *s = &app.surface;
    if (w != s->w || h != s->h) {
        surface_init(s, w, h);
        if (app.texture)
            SDL_DestroyTexture(app.texture);
        app.texture =
            SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, w, h);
    }
    if (!s->bits || !app.texture)
        return;
    Layout *l = &app.layout;
    layout_build(l, w, h);
    HDC dc = s->dc;
    fill(dc, B(0, 0, w, h), FACE);
    CLOCK(0);
    static int hover, pressed, run, style;
    int now = (app.auto_run ? 1 : 0) | (app.live ? 2 : 0) | (app.toolbar_variant << 2);
    Surface *cache = &app.toolbar_cache;
    if (cache->w != w || cache->h != l->bar.h || hover != app.hover || pressed != app.pressed || now != run ||
        style != app.toolbar_mode) {
        surface_init(cache, w, l->bar.h);
        draw_tools(cache->dc, l);
        hover = app.hover;
        pressed = app.pressed;
        run = now;
        style = app.toolbar_mode;
    }
    BitBlt(dc, 0, 0, w, l->bar.h, cache->dc, 0, 0, SRCCOPY);
    CLOCK(1);
    wchar_t text[512];
    fmt(text, L" x = %04d, y = %04d, GV = %03d  %.2fX", V.mx, V.my, V.gv, view_pzoom(&V, V.active));
    fill(dc, l->coord, WHITE);
    frame(dc, l->coord, BORDER);
    label(dc, inset(l->coord, 1), text, BLACK, app.mono, DT_LEFT);
    button(dc, l->copy, L"Copy");
    button(dc, l->paste, L"Paste");
    if (l->group.w) {
        int base = V.active / 3 * 3;
        fmt(text, L"%d–%d / %d  >", base, min_i(base + 2, image_count() - 1), image_count());
        button(dc, l->group, text);
    }
    if (app.job || app.results.valid || app.auto_run) {
        int start = l->paste.x + l->paste.w + 10 + l->group.w;
        if (app.job == 3)
            fmt(text, L"Processing %ls-%d   %d%%", prefix[app.target], app.transform.channel,
                app.transform.progress);
        else if (app.job)
            fmt(text, L"%ls  %ls ...", app.job == 1 ? L"Loading" : L"Inspecting", side_names[app.target]);
        else
            fmt(text, L"%ls  %ls  %ls   Blocks %d    %d ms", app.auto_run ? L"AUTO" : L"",
                side_names[app.results.side], app.results.n ? L"NG" : L"OK", app.results.blocks,
                app.results.ms);
        label(dc, B(start, l->coord.y, l->dock.x - start - 8, l->coord.h - 4), text, app.job ? BLUE : BLACK,
              app.font, DT_RIGHT);
    }
    Box panes[3];
    memcpy(panes, l->panes, sizeof(panes));
    if (V.view) {
        panes[0].w = l->dock.x;
        panes[1].w = panes[2].w = 0;
    }
    draw_panes(dc, panes, &V, NULL);
    CLOCK(2);
    fill(dc, l->dock, RGB(236, 236, 232));
    bevel(dc, l->dock, WHITE, RGB(128, 128, 128));
    draw_reject(dc, l);
    if (!app.hide_hist)
        draw_hist(dc, l);
    Box msg = l->status;
    msg.w = l->model.x;
    bevel(dc, inset(msg, 1), RGB(165, 165, 165), WHITE);
    Str tip = NULL;
    for (int i = 0; toolbar[i].id != -2; i++)
        if (app.hover > 0 && app.hover == toolbar[i].id)
            tip = toolbar[i].tip;
    label(dc, inset(msg, 4), tip && *tip ? tip : app.status, BLACK, app.font, DT_LEFT);
    fmt(text, L"ST%02d %ls  |  %ls%ls%ls", R.machine, R.bot ? L"Bot" : L"Top", R.opened ? R.name : L"Untitled",
        R.opened ? (R.ati_format ? L".ati" : L".rcp") : L"", R.dirty ? L" *" : L"");
    status_field(dc, l->model, text, BLACK);
    status_field(dc, l->lang, app.ko ? L"KO" : L"EN", RGB(0, 70, 165));
    status_field(dc, l->atlas, L"Dialogs: 159", RGB(0, 70, 165));
    status_field(dc, B(w - ui_px(46), h - ui_px(24), ui_px(46), ui_px(24)), L"NUM", BLACK);
    GdiFlush();
    CLOCK(3);
    SDL_UpdateTexture(app.texture, NULL, s->bits, w * 4);
    CLOCK(4);
    SDL_RenderCopy(app.renderer, app.texture, NULL, NULL);
    SDL_RenderPresent(app.renderer);
    CLOCK(5);
}

static void ui_focus_defect(int index) {
    if ((unsigned)index >= (unsigned)app.results.n)
        return;
    Defect *d = &app.results.items[index];
    Box b = d->box;
    app.rv_page = index / 25;
    app.selected = index;
    V.active = d->p;
    V.view = 0;
    Image *im = app.img + d->p;
    V.mx = b.x + b.w / 2;
    V.my = b.y + b.h / 2;
    V.gv = 0;
    Box pane = app.layout.panes[d->p % 3];
    if (im->data && pane.w) {
        int requested = number(&R, 114, 1097, 0);
        double fz = clamp(requested > 0 ? requested : im->w / max_i(1, b.w * 5), 1, 64);
        double z = magnification(pane, im, fz);
        int ox = clamp(b.x + b.w / 2 - (int)(pane.w / z / 2), 0, max_i(0, im->w - (int)(pane.w / z)));
        int oy = clamp(b.y + b.h / 2 - (int)(pane.h / z / 2), 0, max_i(0, im->h - (int)(pane.h / z)));
        view_set_pane(&V, d->p, fz, ox, oy);
        V.mx = clamp(b.x + b.w / 2, 0, im->w - 1);
        V.my = clamp(b.y + b.h / 2, 0, im->h - 1);
        V.gv = sample(im, V.mx, V.my);
    }
    int col = column_at(&R, bank_for(app.results.side, d->p), V.mx, V.my, app.results.alignment + d->p);
    wchar_t column[40] = {0};
    if (col)
        fmt(column, L"   Column %d", col);
    status(L"NG #%d  [%lc] %ls   |   %ls-%d   X %d  Y %d%ls   %d px", index + 1, L'a' + d->rank,
           defect_names[d->rank], prefix[app.results.side], d->p, V.mx, V.my, column, d->area);
}
static void context_mode(Dialog *d) {
    static Str labels[] = {L"Select",
                           L"Change direction",
                           L"Set on/off",
                           L"Modify",
                           L"Draw",
                           L"Irregular mask check",
                           L"Select pattern trigger pair",
                           L"Check strip level fence",
                           L"Individual trigger box",
                           L"Select via hole trigger box",
                           L"Set origin mode",
                           L"Set fiducial mark mode"};
    HMENU m = CreatePopupMenu();
    for (int i = 0; i < LEN(labels); i++)
        AppendMenuW(m, MF_STRING | (d->action == i ? MF_CHECKED : 0), i + 1, labels[i]);
    POINT pt;
    GetCursorPos(&pt);
    int n = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, d->hwnd, NULL);
    DestroyMenu(m);
    if (!n)
        return;
    teach_action_mode(d, n - 1);
    SetDlgItemTextW(d->hwnd, 7401, labels[n - 1]);
    status(L"Teach  |  %ls", labels[n - 1]);
}
static int object_at(Dialog *d, int p, int x, int y) {
    bool all = checked(d, 2611);
    for (int i = R.masks.n - 1; i >= 0; i--) {
        Object *o = R.masks.obj + i;
        if (o->removed || o->bank != bank_for(app.side, p) || d->mode != o->mode || !teach_visible(d, o, all))
            continue;
        if (inside(o->box, x, y))
            return i;
    }
    return -1;
}
static bool ui_canvas_input(Dialog *d, UINT msg, int x, int y, int delta) {
    View *v = d ? &d->view : &V;
    Box *panes = d ? d->panes : app.layout.panes;
    int p = -1;
    Box b = {0};
    if (v->view) {
        b = panes[0];
        b.w += panes[1].w + panes[2].w;
        if (inside(b, x, y) || v->drag)
            p = v->view - 1;
    } else {
        for (int i = 0; i < 3; i++)
            if (inside(panes[i], x, y))
                p = i + v->active / 3 * 3;
        if (v->drag)
            p = v->active;
        if (p >= 0)
            b = panes[p % 3];
    }
    if (p < 0 || p >= image_count() || !b.w)
        return false;
    HWND hwnd = d ? d->canvas : app.hwnd;
    Image *im = &app.img[p];
    if (d && d->mode == 7 && d->cam.data && v->active == p)
        im = &d->cam;
    if (!im->data) {
        if (msg == WM_LBUTTONDOWN) {
            v->active = p;
            view_sync_active(v);
            refresh();
        }
        return true;
    }
    double pz = view_pzoom(v, p);
    int pox = view_pox(v, p), poy = view_poy(v, p);
    if ((msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) && (GetKeyState(VK_SHIFT) & 0x8000)) {
        double z0 = magnification(b, im, pz);
        int ax = clamp(pox + (int)((x - b.x) / z0), 0, im->w - 1);
        int ay = clamp(poy + (int)((y - b.y) / z0), 0, im->h - 1);
        double factor = (msg == WM_LBUTTONDOWN) ? 1.5 : (1.0 / 1.5);
        double nz = pz * factor;
        nz = nz < 0.5 ? 0.5 : (nz > 32.0 ? 32.0 : nz);
        double z1 = magnification(b, im, nz);
        int nox = clamp(ax - (int)((x - b.x) / z1), 0, max_i(0, im->w - (int)(b.w / z1)));
        int noy = clamp(ay - (int)((y - b.y) / z1), 0, max_i(0, im->h - (int)(b.h / z1)));
        v->active = p;
        view_set_pane(v, p, nz, nox, noy);
        v->mx = ax;
        v->my = ay;
        v->gv = sample(im, ax, ay);
        status(L"%ls-%d  Zoom: %.2fX", prefix[app.side], p, nz);
        if (d)
            InvalidateRect(hwnd, NULL, FALSE);
        return true;
    }
    if (msg == WM_RBUTTONDOWN && d && d->id == 111) {
        context_mode(d);
        return true;
    }
    double z = magnification(b, im, pz);
    int mx = clamp(pox + (int)((x - b.x) / z), 0, im->w - 1),
        my = clamp(poy + (int)((y - b.y) / z), 0, im->h - 1);
    v->mx = mx;
    v->my = my;
    v->gv = sample(im, mx, my);
    if (!v->drag) {
        v->active = p;
        view_sync_active(v);
    }
    if (msg == WM_MOUSEWHEEL) {
        if (GetKeyState(VK_MENU) & 0x8000) {
            poy -= (int)(delta * .72 / z);
        } else if (GetKeyState(VK_SHIFT) & 0x8000) {
            int max_ox = max_i(0, im->w - (int)(b.w / z));
            if (max_ox > 0)
                pox -= (int)(delta * .72 / z);
            else
                poy -= (int)(delta * .72 / z);
        } else {
            double notches = (double)delta / 120.0;
            if (notches < -4.0) notches = -4.0;
            if (notches > 4.0) notches = 4.0;
            double nz = pz * pow(1.22, notches);
            pz = nz < 0.5 ? 0.5 : (nz > 32.0 ? 32.0 : nz);
            z = magnification(b, im, pz);
            pox = mx - (int)((x - b.x) / z);
            poy = my - (int)((y - b.y) / z);
            status(L"%ls-%d  Zoom: %.2fX", prefix[app.side], p, pz);
        }
    } else if (msg == WM_MBUTTONDOWN || msg == WM_RBUTTONDOWN) {
        v->drag = 2;
        v->px = x;
        v->py = y;
        v->sx = pox;
        v->sy = poy;
        if (!app.test)
            SetCapture(hwnd);
    } else if (msg == WM_LBUTTONDOWN) {
        v->sx = mx;
        v->sy = my;
        v->roi_pass = p;
        v->modifying = -1;
        v->roi = B(mx, my, 1, 1);
        if (d && d->id == 111 && d->action >= 5 && d->action <= 7) {
            teach_probe(d, p, mx, my);
            return true;
        }
        if (d && d->id == 111 && d->action != 4) {
            int found = object_at(d, p, mx, my);
            if (!(GetKeyState(VK_CONTROL) & 0x8000))
                for (int i = 0; i < R.masks.n; i++)
                    R.masks.obj[i].selected = false;
            if (found >= 0) {
                Object *o = R.masks.obj + found;
                o->selected = !o->selected;
                v->roi = o->box;
                if (d->action == 0 || d->action == 3) {
                    v->modifying = found;
                    if (o->selected)
                        teach_pick(d, o);
                    else {
                        v->modifying = -1;
                        v->roi = (Box){0};
                    }
                }
                if (d->action == 1) {
                    o->reversed = !o->reversed;
                    R.dirty = true;
                    inspection_changed();
                }
                if (d->action == 2) {
                    o->disabled = !o->disabled;
                    R.dirty = true;
                    inspection_changed();
                }
                if (d->action == 1 || d->action == 2) {
                    wchar_t info[120];
                    fmt(info, L"Object %d   |   %ls   |   %ls", found + 1, o->disabled ? L"OFF" : L"ON",
                        o->reversed ? L"Reverse axis" : L"Default axis");
                    SetDlgItemTextW(d->hwnd, 7401, info);
                    status(L"%ls", info);
                    v->roi = (Box){0};
                    update_title();
                }
                if (d->action == 3) {
                    v->modifying = found;
                    v->drag = 3;
                    v->px = o->box.x;
                    v->py = o->box.y;
                }
                if (!v->drag) {
                    InvalidateRect(hwnd, NULL, FALSE);
                    return true;
                }
            } else if (d->action != 0) {
                v->roi = (Box){0};
                InvalidateRect(hwnd, NULL, FALSE);
                return true;
            }
        }
        if (!v->drag)
            v->drag = 1;
        if (!app.test)
            SetCapture(hwnd);
    } else if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONUP) {
        if (v->drag == 1)
            v->roi = bounds(v->sx, v->sy, mx, my);
        else if (v->drag == 2) {
            pox = v->sx - (int)((x - v->px) / z);
            poy = v->sy - (int)((y - v->py) / z);
        } else if (v->drag == 3) {
            v->roi.x = clamp(v->px + mx - v->sx, 0, max_i(0, im->w - v->roi.w));
            v->roi.y = clamp(v->py + my - v->sy, 0, max_i(0, im->h - v->roi.h));
        }
    }
    if (msg == WM_LBUTTONUP || msg == WM_MBUTTONUP || msg == WM_RBUTTONUP) {
        if (v->drag == 1 && v->roi.w <= 2 && v->roi.h <= 2 && (!d || d->id == 111)) {
            if (!d || d->mode != 5)
                v->roi = (Box){0};
        }
        if (v->drag == 1 && !d && find_dialog(334) && v->roi.w >= 6)
            commit_roi(find_dialog(334));
        v->drag = 0;
        if (!app.test && GetCapture() == hwnd)
            ReleaseCapture();
    }
    pox = clamp(pox, 0, max_i(0, im->w - (int)(b.w / z)));
    poy = clamp(poy, 0, max_i(0, im->h - (int)(b.h / z)));
    view_set_pane(v, p, pz, pox, poy);
    if (d)
        InvalidateRect(hwnd, NULL, FALSE);
    else
        refresh();
    return true;
}
static void ui_pointer_event(UINT msg, int x, int y, int delta) {
    Layout *l = &app.layout;
    app.mousex = x;
    app.mousey = y;
    int over = 0;
    for (int i = 0; toolbar[i].id != -2; i++)
        if (toolbar[i].id > 0 && inside(l->tool[i], x, y))
            over = toolbar[i].id;
    if (over != app.hover) {
        app.hover = over;
        app.hover_start = SDL_GetTicks64();
        refresh();
    }
    if (msg == WM_RBUTTONDOWN && inside(l->bar, x, y) && !app.test) {
        HMENU m = CreatePopupMenu();
        Str labels[] = {L"Teach + Run  (190 / 193)", L"File  (128)", L"Compact  (194 / 195)"};
        for (int j = 0; j < 3; j++)
            AppendMenuW(m, MF_STRING | (j == app.toolbar_variant ? MF_CHECKED : 0), 1 + j, labels[j]);
        POINT pt;
        GetCursorPos(&pt);
        int result = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, app.hwnd, NULL);
        DestroyMenu(m);
        if (result) {
            app.toolbar_variant = result - 1;
            wchar_t s[4];
            fmt(s, L"%d", app.toolbar_variant);
            WritePrivateProfileStringW(L"Windows", L"Toolbar", s, app.settings);
            refresh();
        }
        return;
    }
    if (V.drag) {
        canvas_input(NULL, msg, x, y, delta);
        return;
    }
    if (msg == WM_LBUTTONUP && app.pressed) {
        int id = app.pressed;
        app.pressed = 0;
        if (!app.test)
            ReleaseCapture();
        if (id == over)
            command(id);
        refresh();
        return;
    }
    if (msg == WM_LBUTTONDOWN) {
        app.editing = -1;
        refresh();
        if (over) {
            app.pressed = over;
            if (!app.test)
                SetCapture(app.hwnd);
            return;
        }
        if (inside(l->group, x, y)) {
            V.active = ((V.active / 3 + 1) % ((image_count() + 2) / 3)) * 3;
            V.view = 0;
            refresh();
            return;
        }
        if (inside(l->copy, x, y)) {
            command(57634);
            return;
        }
        if (inside(l->paste, x, y)) {
            command(57637);
            return;
        }
        if (inside(l->lang, x, y)) {
            app.ko = !app.ko;
            menu_refresh();
            dialog_refresh();
            return;
        }
        if (inside(l->atlas, x, y)) {
            open_dialog(ATLAS, 0);
            return;
        }
        if (inside(l->model, x, y)) {
            open_dialog(179, 0);
            return;
        }
        if (inside(l->page, x, y)) {
            app.rv_page =
                clamp(app.rv_page + (y < l->page.y + 9 ? 1 : -1), 0, max_i(0, (app.results.n - 1) / 25));
            return;
        }
        if (inside(l->grid, x, y)) {
            focus_defect(app.rv_page * 25 + (y - l->grid.y) * 5 / l->grid.h * 5 +
                         (x - l->grid.x) * 5 / l->grid.w);
            return;
        }
        if (inside(l->params, x, y) && !app.job) {
            int step[] = {1, 1, 5, 2, 5};
            for (int j = 0; j < 5; j++) {
                Box f = l->field[j];
                if (!inside(f, x, y))
                    continue;
                if (x >= f.x + f.w - 14) {
                    R.gv[j] = clamp(R.gv[j] + (y < f.y + 9 ? step[j] : -step[j]), 0, 255);
                    R.dirty = true;
                    inspection_changed();
                } else {
                    app.editing = j;
                    app.edit_first = true;
                }
                return;
            }
            if (x < l->field[2].x) {
                if (abs(y - l->field[2].y - 9) < 11) {
                    R.upper = !R.upper;
                    R.dirty = true;
                    inspection_changed();
                }
                if (abs(y - l->field[4].y - 9) < 11) {
                    R.lower = !R.lower;
                    R.dirty = true;
                    inspection_changed();
                }
            }
            return;
        }
    }
    if (inside(l->grid, x, y)) {
        if (msg == WM_MOUSEWHEEL)
            app.rv_page = clamp(app.rv_page - (delta > 0 ? 1 : -1), 0, max_i(0, (app.results.n - 1) / 25));
        refresh();
        return;
    }
    canvas_input(NULL, msg, x, y, delta);
}
void aoi_draw_register_host(AoiHost *h) {
    h->surface_init = ui_surface_init;
    h->surface_free = ui_surface_free;
    h->paint_main = ui_paint_main;
    h->focus_defect = ui_focus_defect;
    h->canvas_input = ui_canvas_input;
    h->pointer_event = ui_pointer_event;
}
