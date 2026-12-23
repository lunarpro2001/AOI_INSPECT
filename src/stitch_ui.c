#include "aoi.h"
#include <string.h>

static void rebuild(Dialog *d) {
    int div = 1;
    while ((int64_t)R.vw * R.vh / (div * div) > 32000000 && div < 32)
        div *= 2;
    d->layer = div;
    if (!stitched_image(&R, app.img, &d->cam, div, checked(d, 7500)))
        status(L"Load all channels for a stitched overview.");
    else {
        wchar_t text[192];
        fmt(text, L"1 / %d     %d × %d px       Δ1 (%d, %d)      Δ2 (%d, %d)", div, d->cam.w, d->cam.h, R.dx[1],
            R.dy[1], R.passes > 2 ? R.dx[2] - R.dx[1] : 0, R.passes > 2 ? R.dy[2] - R.dy[1] : 0);
        SetDlgItemTextW(d->hwnd, 7501, text);
    }
    d->scroll = 0;
    InvalidateRect(d->hwnd, NULL, TRUE);
}
void stitch_init(Dialog *d) {
    widget(d, L"BUTTON", 7500, L"Balance seams", BS_AUTOCHECKBOX | WS_TABSTOP, 10, 6, 126, 24);
    CheckDlgButton(d->hwnd, 7500, BST_CHECKED);
    widget(d, L"BUTTON", 7502, L"Find offsets", WS_TABSTOP, 145, 6, 116, 24);
    widget(d, L"BUTTON", 7503, L"Export PNG...", WS_TABSTOP, 270, 6, 116, 24);
    widget(d, L"BUTTON", 1, L"Close", WS_TABSTOP, d->w - 100, 6, 90, 24);
    widget(d, L"STATIC", 7501, L"", SS_CENTERIMAGE, 10, d->h - 28, d->w - 20, 24);
    rebuild(d);
}
void stitch_action(Dialog *d, int id) {
    if (id == 7503) {
        Path name;
        fmt(name, L"%ls-stitched.png", R.name);
        if (pick_file(d->hwnd, name, true, L"PNG\0*.png\0\0", L"png", app.sandbox))
            status(image_save(&d->cam, (Box){0, 0, d->cam.w, d->cam.h}, name) ? L"Saved %ls"
                                                                              : L"Export failed: %ls",
                   name);
    } else if (id == 7500)
        rebuild(d);
    else if (id == 7502 && R.passes <= MAX_PASSES) {
        int offsets[48];
        memcpy(offsets, R.ipd, sizeof(offsets));
        wchar_t prompt[1800] = L"";
        int n = 0;
        for (int p = 1; p < R.passes; p++) {
            int dx = R.dx[p] - R.dx[p - 1], dy = R.dy[p] - R.dy[p - 1];
            double mae = seam_search(app.img + p - 1, app.img + p, &dx, &dy, 5);
            if (mae < 0)
                continue;
            wchar_t line[128];
            fmt(line, L"Pass %d → %d     ΔX %d  ΔY %d   MAE %.2f\r\n", p - 1, p, dx, dy, mae);
            wcscat(prompt, line);
            n++;
            int width = R.vw / R.passes;
            offsets[p * 4] = p * width;
            offsets[p * 4 - 2] = (p - 1) * width + dx;
            offsets[p * 4 + 1] = offsets[p * 4 - 1] + dy;
        }
        if (!n) {
            SetDlgItemTextW(d->hwnd, 7501, L"Overlap below 64 pixels, cannot align.");
            return;
        }
        wcscat(prompt, L"Apply these offsets to the working recipe?");
        if (!app.test && MessageBoxW(d->hwnd, prompt, L"Seam alignment", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            memcpy(R.ipd, offsets, sizeof(offsets));
            geometry(&R);
            R.ipset = 1;
            R.dirty = true;
            inspection_changed();
            rebuild(d);
        }
    }
}
void stitch_draw(Dialog *d, HDC dc) {
    Box b = {8, 37, d->w - 16, d->h - 70};
    fill(dc, b, 0);
    if (!d->cam.data)
        return;
    int height = min_i(d->cam.h, max_i(1, MulDiv(b.h, d->cam.w, b.w)));
    d->scroll = clamp(d->scroll, 0, d->cam.h - height);
    draw_image(dc, (Box){b.x, b.y, b.w, min_i(b.h, MulDiv(height, b.w, d->cam.w))}, &d->cam,
               (Box){0, d->scroll, d->cam.w, height});
}
