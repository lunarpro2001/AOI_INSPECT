#include "aoi.h"
#include <shlobj.h>
#include <string.h>

Str demos[4] = {L"MODEL-A01", L"MODEL-B02", L"MODEL-C03", L"MODEL-D04"};
Str presets[6] = {L"Normal", L"LCD", L"HP", L"Flux", L"CSP", L"BGA"};
Str prefix[3] = {L"TG", L"TP", L"TR"};
Str side_names[3] = {L"Pad", L"PSR", L"ReInsp"};
Str defect_names[14] = {L"Short",
                        L"Pit, discolor, scratch",
                        L"Missing metal on finger",
                        L"Shrinkage (over etching)",
                        L"No plating",
                        L"Missing SR, SR foreign material, SR scratch",
                        L"Pattern open",
                        L"Missing or excessive metal on pattern",
                        L"Missing through hole",
                        L"Through hole shift",
                        L"Pin hole on wide pattern",
                        L"SR crack",
                        L"Solder ball shift",
                        L"SPM position error"};
static const int preset_gv[6][5] = {{128, 0, 255, 78, 60},  {145, 12, 250, 84, 72}, {118, 8, 245, 72, 55},
                                    {132, 16, 240, 68, 48}, {122, 6, 252, 74, 52},  {110, 10, 248, 82, 45}};

void path_join(Path out, Str base, Str file) {
    Path p = {0};
    if (swprintf(p, PATH_CAP, L"%ls\\%ls", base, file) < 0)
        p[0] = 0;
    copystr(out, PATH_CAP, p);
}
void parent(Path p) {
    wchar_t *s = wcsrchr(p, L'\\');
    if (s)
        *s = 0;
}
bool exists(Str name) {
    DWORD a = GetFileAttributesW(name);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool mkdirs(Str path) {
    int e = SHCreateDirectoryExW(NULL, path, NULL);
    return e == ERROR_SUCCESS || e == ERROR_ALREADY_EXISTS;
}
bool write_bytes(Str path, const void *data, size_t n) {
    Path tmp;
    if (fmt(tmp, L"%ls.%lu.tmp", path, GetCurrentProcessId()) < 0)
        return false;
    FILE *f = _wfopen(tmp, L"wb");
    if (!f)
        return false;
    bool ok = !n || fwrite(data, 1, n, f) == n;
    if (fclose(f))
        ok = false;
    if (ok && MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp);
    return false;
}
u8 *read_bytes(Str path, size_t *n, size_t limit) {
    FILE *f = _wfopen(path, L"rb");
    *n = 0;
    if (!f)
        return NULL;
    if (_fseeki64(f, 0, SEEK_END)) {
        fclose(f);
        return NULL;
    }
    size_t len = (size_t)_ftelli64(f);
    rewind(f);
    if (len > limit) {
        fclose(f);
        return NULL;
    }
    u8 *p = calloc(len + 1, 1);
    if (p && fread(p, 1, len, f) == len)
        *n = len;
    else {
        free(p);
        p = NULL;
    }
    fclose(f);
    return p;
}
static bool affects_inspection(int page, int id) {
    if (page == 114)
        return id == 1000 || id == 1045 || id == 1095 || id == 1096 || id == 1022 || id == 1026 || id == 3702 ||
               id == 3982 || id == 3983;
    if (page == 195)
        return id == 1955 || id == 1022 || id == 1086 || id == 1159 || id == 1158 || id == 2150 || id == 2151 ||
               id == 1256 || id == 1344;
    return page == 286 || page == 287 || page == 228 || page == 377 || page == 169 || page == 164 ||
           page == 232 || page == 410 || page == 173 || page == 5004;
}
static Value *get_slot(const Recipe *r, int page, int id) {
    for (int i = 0; i < r->count; i++)
        if (r->values[i].id == id && r->values[i].page == page)
            return &r->values[i];
    return NULL;
}
Str value(const Recipe *r, int page, int id, Str fallback) {
    Value *v = get_slot(r, page, id);
    return v ? v->text : fallback;
}
int number(const Recipe *r, int page, int id, int fallback) {
    Value *v = get_slot(r, page, id);
    return v ? _wtoi(v->text) : fallback;
}
void set_value(Recipe *r, int page, int id, Str s) {
    Value *v = get_slot(r, page, id);
    if (!v) {
        if (r->count == r->capacity) {
            if (r->count >= 20000)
                return;
            int n = r->capacity * 2 + 128;
            Value *p = realloc(r->values, sizeof(Value) * n);
            if (!p)
                return;
            r->values = p;
            r->capacity = n;
        }
        v = &r->values[r->count++];
        *v = (Value){page, id};
    }
    if (wcscmp(v->text, s)) {
        COPY(v->text, s);
        v->text[wcscspn(v->text, L"\r\n")] = 0;
        r->dirty = true;
        if (r == &R && affects_inspection(page, id))
            inspection_changed();
    }
}
void set_number(Recipe *r, int page, int id, int n) {
    wchar_t text[32];
    fmt(text, L"%d", n);
    set_value(r, page, id, text);
}
static int category(int page) {
    if (page == 114 || page == 195 || page == 116 || page == 262 || page == 296 || page == 292)
        return 32773;
    if (page == 286 || page == 169 || page == 377 || page == 232 || page == 173)
        return 32774;
    if (page == 111 || page == 146 || page == 178 || page == 334 || page >= 5000)
        return 32771;
    return 32775;
}
// .studio is versioned independently from the manufacturer's binary records.
static bool reference_read(Object *object, Str s) {
    if (object->reference || wcslen(s) != 2 * REF_N)
        return false;
    u8 *data = malloc(REF_N);
    if (!data)
        return false;
    for (int i = 0; i < REF_N; i++) {
        unsigned a = (unsigned)(s[i * 2] - 'A'), b = (unsigned)(s[i * 2 + 1] - 'A');
        if (a >= 16 || b >= 16) {
            free(data);
            return false;
        }
        data[i] = (u8)(16 * a + b);
    }
    object->reference = data;
    return true;
}
bool config_io(Recipe *r, Str path, bool save, int section) {
    Path tmp;
    if (fmt(tmp, L"%ls.new", path) < 0)
        return false;
    FILE *f = _wfopen(save ? tmp : path, save ? L"wt, ccs=UTF-8" : L"rt, ccs=UTF-8");
    if (!f)
        return false;
    if (save) {
        fwprintf(f, L"AOI-STUDIO 1\nGV %d %d %d %d %d %d %d\n", r->gv[0], r->gv[1], r->gv[2], r->gv[3],
                 r->gv[4], r->upper, r->lower);
        if (!section)
            fwprintf(f, L"IMAGE %ls\n", r->image_name);
        if (!section)
            fwprintf(f, L"SOURCE %d %d %d %d %d %ls\n", r->demo, r->machine, r->bot, r->ipset, r->converted,
                     r->images);
        if (!section || section == 32771) {
            fwprintf(f, L"SIDE_IPSET %d %d %d %d\n", r->ipset_side[0], r->ipset_side[1], r->ipset_side[2],
                     r->ipset_side[3]);
            for (int sd = 0; sd < 3; sd++) {
                fwprintf(f, L"SIDE_ORIG %d %d %d %d %d\n", sd, r->origin_side[sd][0], r->origin_side[sd][1],
                         r->origin_side[sd][2], r->origin_side[sd][3]);
                fwprintf(f, L"SIDE_PITCH %d %d %d\n", sd, r->pitch_side[sd][0], r->pitch_side[sd][1]);
                fwprintf(f, L"SIDE_UNIT %d %d %d %d %d\n", sd, r->unit_side[sd][0], r->unit_side[sd][1],
                         r->unit_side[sd][2], r->unit_side[sd][3]);
            }
        }
        for (int i = 0; i < r->count; i++) {
            Value *v = &r->values[i];
            // External settings have their own files. Avoid reviving stale values
            // from the sidecar when the user replaces a binary parameter file.
            if (v->page == 410 && section != 1)
                continue;
            if (section && section != category(v->page) && section != 1)
                continue;
            fwprintf(f, L"V %d %d %ls\n", v->page, v->id, v->text);
        }
        for (int i = 0; i < 14; i++)
            fwprintf(f, L"P %d %d\n", i, r->priority[i]);
        if (!section || section == 32771) {
            // Match mask_save's order. Never consume a vendor flag bit whose
            // meaning is unknown. Include the bounds to reject stale bindings.
            int ordinal = 0;
            for (int bank = 0; bank < 9; bank++)
                for (int i = 0; i < r->masks.n; i++) {
                    const Object *o = r->masks.obj + i;
                    if (o->bank != bank || o->mode != 2 || o->removed)
                        continue;
                    if (o->disabled || o->reversed)
                        fwprintf(f, L"X %d %d %d %d %d %d %d\n", ordinal, bank, o->box.x, o->box.y, o->box.w,
                                 o->box.h, o->disabled + 2 * o->reversed);
                    ordinal++;
                }
        }
        if (!section || section == 32771)
            for (int i = 0; i < r->masks.n; i++) {
                Object *o = r->masks.obj + i;
                if ((o->mode == 2 && o->bank < 9) || o->removed)
                    continue;
                fwprintf(f, L"O %d %d %d %d %d %d %d %d %d %d %d %d\n", o->bank, o->mode, o->layer, o->box.x,
                         o->box.y, o->box.w, o->box.h, o->arg[0], o->arg[1], o->arg[2],
                         o->disabled + 2 * o->reversed, o->options);
                if (o->mode == 2)
                    for (int j = 0; j < o->nspan; j++) {
                        Span span = r->masks.spans[o->span + j];
                        fwprintf(f, L"S %d %d %d\n", span.x0, span.x1, span.y);
                    }
                if (o->reference) {
                    fwprintf(f, L"T ");
                    for (int j = 0; j < REF_N; j++) {
                        fputwc(L'A' + (o->reference[j] >> 4), f);
                        fputwc(L'A' + (o->reference[j] & 15), f);
                    }
                    fputwc('\n', f);
                }
            }
    } else {
        wchar_t s[1500];
        int a, b, off = 0, last = -1;
        if (!fgetws(s, LEN(s), f) || wcsncmp(s, L"AOI-STUDIO 1", 12)) {
            fclose(f);
            return false;
        }
        while (fgetws(s, LEN(s), f)) {
            s[wcscspn(s, L"\r\n")] = 0;
            if (swscanf(s, L"V %d %d %n", &a, &b, &off) == 2) {
                if (section == 0 || section == 1 || category(a) == section)
                    set_value(r, a, b, s + off);
            } else if (swscanf(s, L"P %d %d", &a, &b) == 2 && a >= 0 && a < 14 && b >= 0 && b < 14)
                r->priority[a] = b;
            else if (!wcsncmp(s, L"GV ", 3)) {
                swscanf(s + 3, L"%d%d%d%d%d%d%d", &r->gv[0], &r->gv[1], &r->gv[2], &r->gv[3], &r->gv[4],
                        &r->upper, &r->lower);
                for (int j = 0; j < 5; j++)
                    r->gv[j] = clamp(r->gv[j], 0, 255);
            } else if (!section && !wcsncmp(s, L"IMAGE ", 6)) {
                if (*(s + 6) && !wcspbrk(s + 6, L"\\/:*?\"<>|"))
                    COPY(r->image_name, s + 6);
            } else if (!section && !wcsncmp(s, L"SOURCE ", 7)) {
                int demo, st, bot, ip, converted;
                if (swscanf(s + 7, L"%d%d%d%d%d %n", &demo, &st, &bot, &ip, &converted, &off) == 5) {
                    r->demo = clamp(demo, -1, 3);
                    r->ipset = ip;
                    r->converted = converted;
                    if (st >= 1 && st <= 20)
                        r->machine = st;
                    r->bot = !!bot;
                    if (s[7 + off] && s[8 + off] == L':' && !wcsstr(s + 7 + off, L".."))
                        COPY(r->images, s + 7 + off);
                }
            } else if (!section && !wcsncmp(s, L"SIDE_IPSET ", 11)) {
                int a0, a1, a2, a3;
                if (swscanf(s + 11, L"%d%d%d%d", &a0, &a1, &a2, &a3) == 4) {
                    r->ipset_side[0] = !!a0;
                    r->ipset_side[1] = !!a1;
                    r->ipset_side[2] = !!a2;
                    r->ipset_side[3] = !!a3;
                }
            } else if (!section && !wcsncmp(s, L"SIDE_ORIG ", 10)) {
                int sd, x0, y0, x1, y1;
                if (swscanf(s + 10, L"%d%d%d%d%d", &sd, &x0, &y0, &x1, &y1) == 5 && sd >= 0 && sd < 3) {
                    r->origin_side[sd][0] = x0;
                    r->origin_side[sd][1] = y0;
                    r->origin_side[sd][2] = x1;
                    r->origin_side[sd][3] = y1;
                }
            } else if (!section && !wcsncmp(s, L"SIDE_PITCH ", 11)) {
                int sd, pw, ph;
                if (swscanf(s + 11, L"%d%d%d", &sd, &pw, &ph) == 3 && sd >= 0 && sd < 3) {
                    r->pitch_side[sd][0] = pw;
                    r->pitch_side[sd][1] = ph;
                }
            } else if (!section && !wcsncmp(s, L"SIDE_UNIT ", 10)) {
                int sd, u0, u1, u2, u3;
                if (swscanf(s + 10, L"%d%d%d%d%d", &sd, &u0, &u1, &u2, &u3) == 5 && sd >= 0 && sd < 3) {
                    r->unit_side[sd][0] = u0;
                    r->unit_side[sd][1] = u1;
                    r->unit_side[sd][2] = u2;
                    r->unit_side[sd][3] = u3;
                }
            } else if (!section && !wcsncmp(s, L"X ", 2)) {
                int ordinal, bank, flags;
                Box box;
                if (swscanf(s + 2, L"%d%d%d%d%d%d%d", &ordinal, &bank, &box.x, &box.y, &box.w, &box.h,
                            &flags) != 7 ||
                    ordinal < 0 || ordinal >= r->masks.n || (unsigned)flags > 3) {
                    fclose(f);
                    return false;
                }
                Object *o = r->masks.obj + ordinal;
                if (o->mode != 2 || o->bank != bank || o->box.x != box.x || o->box.y != box.y ||
                    o->box.w != box.w || o->box.h != box.h) {
                    fclose(f);
                    return false;
                }
                o->disabled = !!(flags & 1);
                o->reversed = !!(flags & 2);
            } else if (!section && !wcsncmp(s, L"S ", 2)) {
                Span row;
                if (last < 0 || r->masks.obj[last].mode != 2 ||
                    swscanf(s + 2, L"%d%d%d", &row.x0, &row.x1, &row.y) != 3 ||
                    !add_span(&r->masks, &r->masks.obj[last], row)) {
                    fclose(f);
                    return false;
                }
            } else if (!section && !wcsncmp(s, L"T ", 2)) {
                if (last < 0 || !reference_read(&r->masks.obj[last], s + 2)) {
                    fclose(f);
                    return false;
                }
                last = -1;
            } else if (!section && s[0] == 'O') {
                last = -1;
                Box box;
                int mode, layer, g[3], flags = 0, options = 0;
                if (swscanf(s + 1, L"%d%d%d%d%d%d%d%d%d%d%d%d", &a, &mode, &layer, &box.x, &box.y, &box.w,
                            &box.h, &g[0], &g[1], &g[2], &flags, &options) >= 10 &&
                    (unsigned)options < 32 && (unsigned)flags <= 3 && (mode != 2 || a >= 9) && box.x >= 0 &&
                    box.y >= 0 && box.w > 0 && box.h > 0 && box.w <= 100000 && box.h <= 1000000 &&
                    box.x <= 100000 && box.y <= 1000000)
                    last = mask_add(&r->masks, a, mode, layer, box, g);
                if (last < 0) {
                    fclose(f);
                    return false;
                }
                r->masks.obj[last].disabled = !!(flags & 1);
                r->masks.obj[last].reversed = !!(flags & 2);
                r->masks.obj[last].options = options;
            }
        }
    }
    bool ok = !ferror(f);
    if (fclose(f))
        ok = false;
    if (save)
        return ok && MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING);
    return ok;
}
static bool ipd_nonzero(const int ipd[48]) {
    for (int i = 0; i < 48; i++)
        if (ipd[i] != 0)
            return true;
    return false;
}
void geometry_side(Recipe *r, int side) {
    r->passes = clamp(r->sin[76], 1, 12);
    r->vw = r->vsd[21] + 1;
    r->vh = r->vsd[22] + 1;
    int sd = (side >= 0 && side < 4) ? side : 0;
    const int *ipd = ipd_nonzero(r->ipd_side[sd]) ? r->ipd_side[sd]
                     : ipd_nonzero(r->ipd_side[0]) ? r->ipd_side[0]
                                                   : r->ipd;
    if (ipd != r->ipd)
        memcpy(r->ipd, ipd, sizeof(r->ipd));
    int width = r->vw / r->passes;
    r->dx[0] = r->dy[0] = 0;
    for (int j = 1; j < r->passes; j++) {
        const int *q = r->ipd + 4 * j;
        int sx = (q[-2] - (j - 1) * width) - (q[0] - j * width), sy = q[1] - q[-1];
        int low = width >= 8192 ? 1024 : max_i(1, width / 8);
        if (q[-2] <= 0 || q[0] <= 0 || sx < low || sx > width) {
            int64_t candidate = (int64_t)r->sin[63 + j] * r->sin[5];
            sx = candidate >= low && candidate <= width ? (int)candidate : width == 8192 ? 6552 : width * 4 / 5;
            sy = 0;
        }
        if (abs(sy) > 256)
            sy = 0;
        r->dx[j] = r->dx[j - 1] + clamp(sx, -1000000, 1000000);
        r->dy[j] = r->dy[j - 1] + clamp(sy, -1000000, 1000000);
    }
}
void geometry(Recipe *r) {
    geometry_side(r, clamp(app.side, 0, 2));
}
Str validate(const Recipe *r, int side) {
    const int *s = r->sin;
    if (!r->opened)
        return L"Open a model first.";
    if (s[76] < 1 || s[76] > 12 || s[1] < 1 || s[2] < 1 || s[3] < 1 || s[4] < 1 || s[5] <= 0 || s[6] <= 0)
        return L"Strip position of now image is required.";
    if (s[17] - s[11] != s[2])
        return L"Strip length does not match origin Y.";
    int sum = 0;
    for (int j = 0; j < r->passes; j++) {
        if (s[64 + j] < 0 || s[64 + j] > 100000)
            return L"Invalid column count.";
        sum += s[64 + j];
    }
    if (sum != s[3])
        return L"Image columns do not match unit columns.";
    if (!r->ipset && r->passes > 1)
        return L"IP setting is required.";
    if (s[10] < 0 || s[16] <= s[10] || s[17] > r->vh || s[11] < 0)
        return side == 1 ? L"PSR VS Origin-Point Error!!" : L"Pad VS Origin-Point Error!!";
    return NULL;
}
static bool fixed(Str stem, Str ext, void *data, size_t size, bool optional) {
    Path file;
    fmt(file, L"%ls.%ls", stem, ext);
    if (!exists(file))
        return optional;
    size_t n;
    u8 *buf = read_bytes(file, &n, size);
    bool ok = buf && n == size;
    if (ok)
        memcpy(data, buf, size);
    free(buf);
    return ok;
}
static void defaults(Recipe *r, int demo) {
    int np = demo == 2 ? 3 : 2, cols = demo == 1 ? 6 : 4, w = 1024, h = 6144;
    r->sin[1] = demo == 2 ? 2 : 1;
    r->sin[2] = 2700;
    r->sin[3] = cols * np;
    r->sin[4] = 20;
    r->sin[5] = 940 / cols;
    r->sin[6] = 126;
    r->sin[8] = 50;
    r->sin[9] = h - 468;
    r->sin[10] = 130;
    r->sin[11] = h - 396 - 2700 * r->sin[1];
    r->sin[16] = w * (np - 1) + 978;
    r->sin[17] = r->sin[11] + 2700;
    memcpy(r->sin + 20, "VERSION CODE 1", 14);
    r->sin[76] = np;
    r->vsd[21] = np * w - 1;
    r->vsd[22] = h - 1;
    memcpy(r->vsd + 27, "VERSION CODE 1", 14);
    for (int j = 0; j < np; j++) {
        r->sin[64 + j] = cols;
        r->ipd[4 * j] = w * j + 42;
        r->ipd[4 * j + 2] = w * j + 982;
        r->guide[2 * j] = 42;
        r->guide[2 * j + 1] = 982;
    }
    for (int s = 0; s < 4; s++) {
        memcpy(r->ipd_side[s], r->ipd, sizeof(r->ipd));
        r->ipset_side[s] = 1;
    }
    for (int s = 0; s < 3; s++) {
        r->origin_side[s][0] = r->sin[10];
        r->origin_side[s][1] = r->sin[11];
        r->origin_side[s][2] = r->sin[16];
        r->origin_side[s][3] = r->sin[17];
        r->pitch_side[s][0] = r->sin[5];
        r->pitch_side[s][1] = r->sin[6];
        memcpy(r->unit_side[s], r->unit, sizeof(r->unit));
    }
    r->ipset = r->converted = 1;
}
static bool safe_name(Str name) {
    return *name && wcslen(name) < 150 && wcscspn(name, L"\\/:*?\"<>|\r\n") == wcslen(name) &&
           !wcsstr(name, L"..") && name[wcslen(name) - 1] != L'.' && name[wcslen(name) - 1] != L' ';
}
bool is_recipe_ext(Str ext) {
    return ext && (!_wcsicmp(ext, L".rcp") || !_wcsicmp(ext, L".ati"));
}
bool recipe_load(Recipe *r, Str path, int demo, int machine, int bot, int optics) {
    *r = (Recipe){.machine = machine, .bot = bot, .optics = optics, .demo = demo, .upper = 1, .lower = 1};
    memcpy(r->gv, preset_gv[0], sizeof(r->gv));
    for (int i = 0; i < 14; i++)
        r->priority[i] = i;
    Path p = {0}, folder = {0};
    if (demo >= 0) {
        if (demo >= 4)
            return false;
        COPY(r->name, demos[demo]);
        defaults(r, demo);
        trigger_defaults(r);
        fmt(r->images, L"%ls\\Image\\ST%02d\\%ls", app.work, machine, r->name);
    } else {
        if (!path || wcslen(path) > 850 || !exists(path))
            return false;
        COPY(r->source, path);
        wchar_t *dot = wcsrchr(r->source, L'.');
        if (!dot || !is_recipe_ext(dot))
            return false;
        r->ati_format = !_wcsicmp(dot, L".ati");
        *dot = 0;
        Str name = wcsrchr(r->source, L'\\');
        if (!name || !safe_name(++name))
            return false;
        COPY(r->name, name);
        COPY(folder, r->source);
        parent(folder);
        COPY(r->images, folder);
        wchar_t *data = NULL, *s = folder;
        while ((s = wcsstr(s, L"\\"))) {
            if (!_wcsnicmp(s, L"\\Data\\", 6))
                data = s;
            s++;
        }
        if (data) {
            *data = 0;
            fmt(r->images, L"%ls\\Image\\%ls", folder, data + 6);
        }
        if (!fixed(r->source, L"sin", r->sin, 308, false) || !fixed(r->source, L"ipd", r->ipd_side[0], 192, true) ||
            !fixed(r->source, L"igd", r->guide, 96, true) || !fixed(r->source, L"Unitorg", r->unit, 32, true) ||
            !fixed(r->source, L"ThreadSetting", r->threads, 80, true))
            return false;
        memcpy(r->ipd, r->ipd_side[0], sizeof(r->ipd));
        for (int sd = 1; sd < 4; sd++) {
            Path ipd_stem;
            fmt(ipd_stem, L"%ls%d", r->source, sd);
            fixed(ipd_stem, L"ipd", r->ipd_side[sd], 192, true);
        }
        if (r->sin[76] < 1 || r->sin[76] > 12)
            return false;
        for (int j = 1; j <= 17; j++)
            if (r->sin[j] > 10000000 || r->sin[j] < -10000000)
                return false;
        for (int sd = 0; sd < 4; sd++)
            for (int j = 0; j < 48; j++)
                if (r->ipd_side[sd][j] > 10000000 || r->ipd_side[sd][j] < -10000000)
                    return false;
        r->vsd[21] = 8192 * r->sin[76] - 1;
        r->vsd[22] = 59999;
        if (!fixed(r->source, L"vsd", r->vsd, 256, true) || r->vsd[21] < 0 || r->vsd[21] >= 1000000 ||
            r->vsd[22] < 0 || r->vsd[22] >= 1000000)
            return false;
        int g[3] = {78, 128, 0};
        if (!fixed(r->source, L"histo", g, 12, true))
            return false;
        r->gv[3] = clamp(g[0], 0, 255);
        r->gv[0] = clamp(g[1], 0, 255);
        r->gv[1] = clamp(g[2], 0, 255);
        for (int sd = 0; sd < 4; sd++)
            r->ipset_side[sd] = r->sin[76] == 1 || r->ipd_side[sd][2] > 0 || r->ipd_side[sd][4] > 0;
        r->ipset = r->ipset_side[0] || r->sin[64] > 0;
        for (int sd = 0; sd < 3; sd++) {
            r->origin_side[sd][0] = r->sin[10];
            r->origin_side[sd][1] = r->sin[11];
            r->origin_side[sd][2] = r->sin[16];
            r->origin_side[sd][3] = r->sin[17];
            r->pitch_side[sd][0] = r->sin[5];
            r->pitch_side[sd][1] = r->sin[6];
            memcpy(r->unit_side[sd], r->unit, sizeof(r->unit));
        }
        if (r->ati_format) {
            static Str probe_exts[19] = {L"pos", L"Open_Tol", L"bump", L"prm_PSR", L"par", L"tol",
                                         L"tol_PSR", L"opt", L"Unitorg", L"igd", L"aic", L"ctt",
                                         L"ctt_PSR", L"ctt_ReInsp", L"barcode", L"gps", L"mdt",
                                         L"prm_PSR_ptn", L"stg_lot"};
            int ok_cnt = 0;
            for (int k = 0; k < 19; k++) {
                Path bp;
                fmt(bp, L"%ls.%ls", r->source, probe_exts[k]);
                WIN32_FILE_ATTRIBUTE_DATA fad;
                if (GetFileAttributesExW(bp, GetFileExInfoStandard, &fad) &&
                    !(fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    r->bin_sizes[k] = (int)fad.nFileSizeLow;
                    ok_cnt++;
                }
            }
            r->bin_ok_count = ok_cnt;
        }
        fmt(p, L"%ls.avd", r->source);
    }
    geometry(r);
    COPY(r->image_name, r->name);
    if (!mask_load(&r->masks, p, r->vh))
        return false;
    if (demo < 0) {
        if (!extension_io(r, r->source, false, 0)) {
            recipe_free(r);
            return false;
        }
        fmt(p, L"%ls.studio", r->source);
        if (exists(p) && !config_io(r, p, false, 0)) {
            recipe_free(r);
            return false;
        }
    }
    if (demo >= 0)
        for (int side = 0; side < 3; side++)
            for (int j = 0; j < min_i(3, r->passes); j++) {
                for (int i = 0; i < 6; i++)
                    mask_add(&r->masks, bank_for(side, j), 0, 0,
                             (Box){70 + i % 3 * 300, 485 + i / 3 * 126, 74, 60}, NULL);
            }
    r->opened = true;
    r->dirty = false;
    return true;
}
void recipe_free(Recipe *r) {
    mask_free(&r->masks);
    free(r->values);
    *r = (Recipe){0};
}

static const struct {
    Str ext;
    int size, section;
} extra[] = {{L"tol", 2873, 32774},  {L"tol_PSR", 2676, 32774}, {L"Open_Tol", 672, 32774},
             {L"par", 1641, 32775},  {L"prm_PSR", 740, 32775},  {L"bump", 1020, 32775},
             {L"pos", 570, 32771},   {L"aic", 218, 32775},      {L"barcode", 8, 32775},
             {L"gps", 16, 32775},    {L"mdt", 5, 32775},        {L"prm_PSR_ptn", 52, 32775},
             {L"stg_lot", 8, 32775}, {L"tol_bot", 2873, 32774}, {L"par_bot", 1641, 32775}};
// GDD 12.2.1 identifies five uninitialised temporary slots in v0
// option files. Never carry their contents into an exported v0 recipe.
static bool write_options(Str path, Str original, bool demo) {
    int options[78] = {0, 1, 0, 1, 1, 1, 0, 0, 10000, 10000};
    u8 *block = (u8 *)options;
    if (original) {
        size_t size;
        u8 *source = read_bytes(original, &size, sizeof(options));
        if (!source || size != sizeof(options) || memcmp(source + 132, "VERSION CODE 0", 15)) {
            free(source);
            // Unrecognised layouts are opaque. Do not patch arbitrary offsets.
            return CopyFileW(original, path, TRUE) != FALSE;
        }
        memcpy(options, source, size);
        free(source);
    } else if (demo) {
        options[18] = 1;
        options[19] = 300;
        options[20] = 1000;
        options[23] = 16;
        options[24] = 1;
        options[28] = options[29] = 1;
        memcpy(block + 132, "VERSION CODE 0", 14);
        options[66] = options[68] = -1;
        options[70] = 1;
        options[71] = 14;
    } else
        return true;
    options[10] = options[11] = options[13] = options[15] = options[16] = 0;
    return write_bytes(path, block, sizeof(options));
}

// Populate only the confirmed version markers of demo compound files.
// An imported file always follows the opaque-copy branch in write_core.
typedef struct {
    int offset, version;
} VersionMark;
static void demo_block(u8 *block, int size) {
    static const VersionMark pos[] = {{0x098, 0}, {0x196, 1}, {-1}};
    static const VersionMark tol[] = {{0x1E9, 1}, {0x261, 1}, {0x2ED, 2}, {0x371, 3}, {0x3F9, 4},
                                      {0x4AD, 1}, {0x6FD, 5}, {0x795, 6}, {0x819, 2}, {0x8ED, 7},
                                      {0x975, 8}, {0x9FD, 8}, {0xA81, 9}, {-1}};
    static const VersionMark tol_psr[] = {{0, 1},     {0x0B0, 2}, {0x280, 1}, {0x364, 1},
                                          {0x524, 2}, {0x724, 3}, {0x7A8, 3}, {0x8A0, 4},
                                          {0x934, 5}, {0x9BC, 5}, {-1}};
    static const VersionMark par[] = {{0x15C, 1}, {0x1F8, 1}, {0x27D, 2}, {0x305, 3}, {0x389, 4},
                                      {0x431, 1}, {0x551, 5}, {0x5D9, 6}, {-1}};
    static const VersionMark prm_psr[] = {{0x1B0, 1}, {0x258, 2}, {-1}};
    static const VersionMark bump[] = {{0x0F4, 0}, {0x180, 1}, {0x244, 2}, {0x2DC, 1}, {0x378, 3}, {-1}};
    const VersionMark *list = size == 570    ? pos
                              : size == 2873 ? tol
                              : size == 2676 ? tol_psr
                              : size == 1641 ? par
                              : size == 740  ? prm_psr
                              : size == 1020 ? bump
                                             : NULL;
    for (const VersionMark *v = list; v && v->offset >= 0; v++) {
        if (v->offset + 15 <= size)
            snprintf((char *)block + v->offset, 15, "VERSION CODE %d", v->version);
    }
    if (size == 672)
        memcpy(block, (int[]){1, -1, 0, 60}, 16);
    if (size == 1020)
        memcpy(block, (int[]){12, 85, 65, 5}, 16);
    if (size == 5)
        block[4] = 1;
}
static bool write_core(Recipe *r, Str stem, int section) {
    Path p;
    int hist[] = {r->gv[3], r->gv[0], r->gv[1]};
#define WRITE(name, field)                                                                                     \
    do {                                                                                                       \
        fmt(p, L"%ls." name, stem);                                                                            \
        if (!write_bytes(p, field, sizeof(field)))                                                             \
            return false;                                                                                      \
    } while (0)
    if (!section || section == 32771) {
        WRITE(L"sin", r->sin);
        fmt(p, L"%ls.ipd", stem);
        if (!write_bytes(p, ipd_nonzero(r->ipd_side[0]) ? r->ipd_side[0] : r->ipd, sizeof(r->ipd)))
            return false;
        for (int sd = 1; sd < 4; sd++) {
            Path src_ipd;
            fmt(src_ipd, L"%ls%d.ipd", r->source, sd);
            if (r->ipset_side[sd] || ipd_nonzero(r->ipd_side[sd]) || (*r->source && exists(src_ipd))) {
                fmt(p, L"%ls%d.ipd", stem, sd);
                if (!write_bytes(p, r->ipd_side[sd], sizeof(r->ipd_side[sd])))
                    return false;
            }
        }
        WRITE(L"vsd", r->vsd);
        WRITE(L"igd", r->guide);
        WRITE(L"Unitorg", r->unit);
        fmt(p, L"%ls.avd", stem);
        if (!mask_save(&r->masks, p, r->vh))
            return false;
    }
    if (!section || section == 32773) {
        WRITE(L"ThreadSetting", r->threads);
        WRITE(L"histo", hist);
        Path src;
        fmt(src, L"%ls.opt", r->source);
        fmt(p, L"%ls.opt", stem);
        if (!write_options(p, *r->source && exists(src) ? src : NULL, r->demo >= 0))
            return false;
    }
    for (int i = 0; i < LEN(extra); i++) {
        if (section && extra[i].section != section)
            continue;
        Path from;
        fmt(from, L"%ls.%ls", r->source, extra[i].ext);
        fmt(p, L"%ls.%ls", stem, extra[i].ext);
        if (*r->source && exists(from)) {
            if (!CopyFileW(from, p, TRUE))
                return false;
        } else if (r->demo >= 0) {
            u8 block[3000] = {0};
            demo_block(block, extra[i].size);
            if (!_wcsicmp(extra[i].ext, L"stg_lot"))
                memcpy(block, (int[]){300, 10}, 8);
            if (!write_bytes(p, block, extra[i].size))
                return false;
        }
    }
    if (!extension_io(r, stem, true, section))
        return false;
    fmt(p, L"%ls.studio", stem);
    return config_io(r, p, true, section);
}
bool recipe_save(Recipe *r, Str newname, int section) {
    Str name = (newname && *newname) ? newname : r->name;
    if (!r->opened || !safe_name(name))
        return false;
    Path base, dir, stem, p;
    fmt(base, L"%ls\\ST%02d\\%ls\\%ls", app.sandbox, r->machine, r->bot ? L"Bot" : L"Top", name);
    if (!mkdirs(base))
        return false;
    SYSTEMTIME t;
    GetLocalTime(&t);
    for (int i = 0;; i++) {
        fmt(dir, L"%ls\\%04d%02d%02d-%02d%02d%02d-%03d-%02d", base, t.wYear, t.wMonth, t.wDay, t.wHour,
            t.wMinute, t.wSecond, t.wMilliseconds, i);
        if (CreateDirectoryW(dir, NULL))
            break;
        if (GetLastError() != ERROR_ALREADY_EXISTS || i >= 99)
            return false;
    }
    path_join(stem, dir, name);
    if (!write_core(r, stem, section))
        return false;
    if (!section) {
        Str ext = r->ati_format ? L".ati" : L".rcp";
        fmt(p, L"%ls%ls", stem, ext);
        Path from;
        fmt(from, L"%ls%ls", r->source, ext);
        if (*r->source && exists(from)) {
            if (!CopyFileW(from, p, TRUE))
                return false;
        } else if (!write_bytes(p, NULL, 0))
            return false;
        r->dirty = false;
        add_recent(p);
        if (newname && *newname)
            COPY(r->name, newname);
    }
    if (!section)
        COPY(r->save, stem);
    COPY(r->last_write, stem);
    return true;
}
bool save_vs(const Recipe *r) {
    Path dir, file;
    path_join(dir, app.work, L"VSData");
    if (!mkdirs(dir))
        return false;
    fmt(file, L"%ls\\%ls-ST%02d-%llu.vsd", dir, r->name, r->machine, GetTickCount64());
    return write_bytes(file, r->vsd, sizeof(r->vsd));
}
void add_recent(Str path) {
    if (!path || !*path)
        return;
    Path prev;
    COPY(prev, path);
    for (int i = 0; i < 16; i++) {
        Path next;
        wchar_t key[16];
        fmt(key, L"File%d", i);
        GetPrivateProfileStringW(L"Recent", key, L"", next, PATH_CAP, app.settings);
        WritePrivateProfileStringW(L"Recent", key, prev, app.settings);
        if (!*next || !_wcsicmp(next, path))
            break;
        COPY(prev, next);
    }
}
void apply_preset(int idx, bool save) {
    Path path;
    fmt(path, L"%ls\\%ls.preset", app.sandbox, presets[idx]);
    if (save) {
        if (!config_io(&R, path, true, 1)) {
            status(L"Cannot save preset");
            return;
        }
    } else {
        if (exists(path)) {
            if (!config_io(&R, path, false, 1)) {
                status(L"Invalid preset");
                return;
            }
        } else
            memcpy(R.gv, preset_gv[idx], sizeof(R.gv));
        R.dirty = true;
        inspection_changed();
    }
    app.preset = idx;
    status(L"%ls default parameter and tolerances  |  %ls", save ? L"Saved" : L"Loaded", presets[idx]);
    dialog_refresh();
}
