#include "aoi.h"
#include <string.h>

// The original tabular instruction file layout is unspecified. Each group
// stores a bounded list of threshold / morphology instructions.
static const int radio_ids[] = {1722, 1723, 1724, 1725, 1049, 1050, 1051, 1052, 1053};
static const int lists[] = {1720, 1721, 1729, 1743, 1744, 1745, 1746, 1747, 1748};
static const int fields[] = {1739, 1741, 1188, 1654, 1655, 1727, 1726, 1730};
enum { ROW_LIMIT = 256 };
static int group(Dialog *d) {
    return 6000 + d->mode;
}
static HWND active_list(Dialog *d) {
    return GetDlgItem(d->hwnd, lists[d->mode]);
}
static int row_count(Dialog *d) {
    return clamp(number(&R, group(d), 0, 0), 0, ROW_LIMIT);
}
static void decode(Str s, int v[8]) {
    memset(v, 0, 8 * sizeof(int));
    swscanf(s, L"%d %d %d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7);
}
static void reload(Dialog *d, int index) {
    HWND list = active_list(d);
    int n = row_count(d);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (int j = 1; j <= n; j++) {
        wchar_t row[200];
        int v[8];
        decode(value(&R, group(d), j, L""), v);
        fmt(row, L" %03d    Group %d     Cmd %d     GV %d     Erode %d     Dilate %d     Min W %d", j, v[0],
            v[1], v[2], v[3], v[4], v[5]);
        SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)row);
    }
    if (index >= 0 && n)
        SendMessageW(list, LB_SETCURSEL, min_i(n - 1, index), 0);
}
static void switch_group(Dialog *d, int i) {
    d->mode = i;
    radio(d, radio_ids[i]);
    for (int j = 0; j < 9; j++) {
        HWND list = GetDlgItem(d->hwnd, lists[j]);
        if (j == i)
            MoveWindow(list, 13, (int)(d->h * .195), d->w - 26, (int)(d->h * .283), TRUE);
        ShowWindow(list, j == i ? SW_SHOW : SW_HIDE);
    }
    reload(d, -1);
}
void table_init(Dialog *d) {
    switch_group(d, 0);
    if (!number(&R, 270, 1188, 0))
        set_int(d, 1188, R.gv[0]);
    for (int i = 0; i < 9; i++)
        SetDlgItemTextW(d->hwnd, radio_ids[i],
                        (Str[]){L"Edge line", L"SPM", L"SPM II", L"LPR", L"PSR mask", L"PSR mask II",
                                L"PSR ptn mask", L"Fence", L"Via hole"}[i]);
}
static void table_file(Dialog *d, bool save) {
    Path path = {0};
    if (save)
        fmt(path, L"%ls-TeachTable.txt", R.name);
    if (!pick_file(d->hwnd, path, save, L"Teach table\0*.txt\0\0", L"txt", app.sandbox))
        return;
    FILE *f = _wfopen(path, save ? L"wb" : L"rb");
    if (!f) {
        status(L"Cannot open teach table.");
        return;
    }
    bool ok = true;
    if (save) {
        fprintf(f, "AOI-TABLE 1\r\n");
        for (int i = 0; i < 9; i++)
            for (int j = 1; j <= clamp(number(&R, 6000 + i, 0, 0), 0, ROW_LIMIT); j++)
                fprintf(f, "%d %ls\r\n", i, value(&R, 6000 + i, j, L""));
    } else {
        char row[256];
        int total[9] = {0};
        Value *rows = calloc(9 * ROW_LIMIT, sizeof(Value));
        int n = 0;
        ok = rows && fgets(row, LEN(row), f) && !strncmp(row, "AOI-TABLE 1", 11);
        while (ok && fgets(row, LEN(row), f)) {
            int i, v[8];
            ok = sscanf(row, "%d %d %d %d %d %d %d %d %d", &i, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6,
                        v + 7) == 9 &&
                 i >= 0 && i < 9 && total[i] < ROW_LIMIT;
            if (!ok)
                break;
            Value *r = rows + n++;
            r->page = 6000 + i;
            r->id = ++total[i];
            fmt(r->text, L"%d %d %d %d %d %d %d %d", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
        }
        if (ok) {
            for (int i = 0; i < 9; i++)
                set_number(&R, 6000 + i, 0, total[i]);
            for (int i = 0; i < n; i++)
                set_value(&R, rows[i].page, rows[i].id, rows[i].text);
            reload(d, 0);
        }
        free(rows);
    }
    if (ferror(f))
        ok = false;
    if (fclose(f))
        ok = false;
    status(ok ? L"Teach table  |  %ls" : L"Invalid teach table  |  %ls", path);
}
static void table_process(Dialog *d, bool sequence) {
    Dialog *t = find_dialog(111);
    View *v = t ? &t->view : &V;
    Box b = v->roi;
    if (b.w < 6 || b.h < 6 || !app.loaded) {
        status(L"Draw a mask ROI first.");
        return;
    }
    Image data = {0};
    if (!image_crop(&data, app.img + v->roi_pass, b))
        return;
    bool ok = true;
    int n = sequence ? row_count(d) : 0;
    for (int j = 0; j < max_i(1, n) && ok; j++) {
        int vals[8];
        if (n)
            decode(value(&R, group(d), j + 1, L""), vals);
        else
            for (int i = 0; i < 8; i++)
                vals[i] = field_int(d, fields[i]);
        if (vals[5] > b.w && checked(d, 1022)) {
            ok = false;
            break;
        }
        ok = image_op(&data, 3, clamp(vals[2], 1, 255), 0);
        if (ok && vals[3] > 0)
            ok = image_op(&data, 1, clamp(vals[3], 1, 3) * 2 + 1, 0);
        if (ok && vals[4] > 0)
            ok = image_op(&data, 2, clamp(vals[4], 1, 3) * 2 + 1, 0);
    }
    int layer = (int[]){1038, 1039, 1040, 1043, 1041, 1044, 1042, 1046, 1002}[d->mode];
    if (ok && mask_bitmap(&R.masks, bank_for(app.side, v->roi_pass), layer, b, &data, 128) >= 0) {
        R.dirty = true;
        inspection_changed();
        if (t) {
            t->mode = 2;
            t->layer = layer;
            teach_panel(t);
        }
        status(L"Created mask from %d step(s).", max_i(1, n));
        dialog_refresh();
    } else
        status(L"Empty mask or invalid parameters.");
    image_free(&data);
}
bool table_click(Dialog *d, int id, int code) {
    if (id == lists[d->mode]) {
        if (code == LBN_SELCHANGE) {
            int pos = (int)SendMessageW(active_list(d), LB_GETCURSEL, 0, 0);
            if (pos < 0)
                return true;
            int v[8];
            decode(value(&R, group(d), pos + 1, L""), v);
            d->init = true;
            for (int i = 0; i < 8; i++)
                set_int(d, fields[i], v[i]);
            d->init = false;
        }
        return true;
    }
    if (code != BN_CLICKED)
        return false;
    for (int i = 0; i < 9; i++)
        if (id == radio_ids[i]) {
            switch_group(d, i);
            return true;
        }
    int sel = (int)SendMessageW(active_list(d), LB_GETCURSEL, 0, 0) + 1;
    int n = row_count(d), g = group(d);
    if (id == 1195) {
        if (!sel && n == ROW_LIMIT)
            return true;
        if (!sel)
            sel = ++n;
        wchar_t s[96];
        fmt(s, L"%d %d %d %d %d %d %d %d", field_int(d, 1739), field_int(d, 1741), field_int(d, 1188),
            field_int(d, 1654), field_int(d, 1655), field_int(d, 1727), field_int(d, 1726), field_int(d, 1730));
        set_value(&R, g, sel, s);
        set_number(&R, g, 0, n);
        reload(d, -1);
    } else if (id == 1736 && sel) {
        for (int j = sel; j < n; j++) {
            wchar_t row[96];
            COPY(row, value(&R, g, j + 1, L""));
            set_value(&R, g, j, row);
        }
        set_number(&R, g, 0, n - 1);
        reload(d, sel - 1);
    } else if ((id == 1737 || id == 1738) && sel) {
        int other = sel + (id == 1737 ? -1 : 1);
        if (other < 1 || other > n)
            return true;
        wchar_t a[96], b[96];
        COPY(a, value(&R, g, sel, L""));
        COPY(b, value(&R, g, other, L""));
        set_value(&R, g, sel, b);
        set_value(&R, g, other, a);
        reload(d, other - 1);
    } else if (id == 1740) {
        set_number(&R, g, 0, 0);
        reload(d, -1);
    } else if (id == 1735)
        set_int(d, 1188, (int)round(app.img[V.active].mean));
    else if (id == 1003 || id == 1002)
        table_process(d, id == 1002);
    else if (id == 1043 || id == 1749)
        table_file(d, id == 1749);
    else if (id >= 1006 && id <= 1009) {
        switch_group(d, 8);
        set_int(d, 1741, id);
    } else if (id == 1752) {
        Dialog *t = find_dialog(111);
        View *v = t ? &t->view : &V;
        Image *im = app.img + v->roi_pass;
        Box b = v->roi;
        if (!im->data || !b.w)
            return true;
        int from = field_int(d, 1753), to = clamp(field_int(d, 1754), 0, 255);
        for (int y = b.y; y < min_i(b.y + b.h, im->h); y++)
            for (int x = b.x; x < min_i(b.x + b.w, im->w); x++)
                if (sample(im, x, y) == from)
                    im->data[y * im->w + x] = (u8)to;
        image_stats(im);
        invalidate_results();
        dialog_refresh();
    } else
        return false;
    return true;
}
