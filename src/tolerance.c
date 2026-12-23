#include "aoi.h"

// BPL, PL, BPS, PS, layer enable, AbsGV and the two level-unit labels.
// One binding table drives both DLG 179 and the per-layer detector.
typedef struct {
    int bright, dark, bright_size, dark_size, enable, absolute, bright_unit, dark_unit;
} Binding;
static const Binding pad = {1242, 1243, 1122, 1244, 1359, 1027, 1397, 1398};
static const Binding psr = {1079, 1074, 1080, 1075};
static const Binding ext[12] = {
    {3183, 3182, 3189, 3188, 3308, 3184, 3176, 3177}, {3248, 3259, 3281, 3282, 3313, 3408, 3237, 3315},
    {3249, 3260, 3284, 3285, 3335, 3345, 3238, 3336}, {3250, 3261, 3287, 3288, 3350, 3409, 3239, 3417},
    {3251, 3262, 3294, 3295, 3351, 3297, 3240, 3415}, {3252, 3263, 3305, 3304, 3352, 3300, 3241, 3306},
    {3253, 3264, 3277, 3278, 3353, 3307, 3247, 3442}, {3254, 3265, 3452, 3453, 3354, 3410, 3246, 3448},
    {3255, 3266, 3461, 3462, 3355, 3411, 3245, 3457}, {3256, 3267, 3473, 3474, 3356, 3412, 3244, 3491},
    {3257, 3268, 3467, 3468, 3357, 3413, 3243, 3480}, {3258, 3269, 3470, 3471, 3358, 3414, 3242, 3488}};
static int ext_index(int layer) {
    if (layer >= 1046 && layer <= 1049)
        return layer - 1046;
    if (layer >= 2629 && layer <= 2636)
        return 4 + layer - 2629;
    return -1;
}
bool layer_enabled(const Recipe *r, int side, int layer) {
    if (side == 0)
        return number(r, 286, pad.enable, 1) != 0;
    if (side == 1)
        return number(r, 169, 1023, 1) || number(r, 169, 1025, 1);
    int i = ext_index(layer);
    return side != 2 || i < 0 || number(r, 377, ext[i].enable, 1);
}
static int to_percent(int gv, int ref, bool bright) {
    gv = clamp(gv, 0, 255);
    int span = bright ? 255 - ref : ref, distance = bright ? gv - ref : ref - gv;
    return span ? clamp((clamp(distance, 0, span) * 100 + span / 2) / span, 0, 100) : 0;
}
static int to_gv(int percent, int ref, bool bright) {
    int span = bright ? 255 - ref : ref;
    int delta = (clamp(percent, 0, 100) * span + 50) / 100;
    return bright ? ref + delta : ref - delta;
}
static int reference(const Recipe *r, int side) {
    return clamp(side == 1 && r->gv[1] ? r->gv[1] : r->gv[0], 0, 255);
}
// A .tol_exp file supplies defaults. An explicit control edit is local
// to the recipe and wins over the fallback. Display before global caps.
static Limits defaults(const Recipe *r, int side, bool demo) {
    int ref = reference(r, side);
    int base = demo ? (side == 1 ? 24 : 14) : max_i(0, ref - r->gv[3]);
    if (!side)
        return (Limits){number(r, 410, 8107, base),
                        number(r, 410, 8105, 220),
                        {number(r, 410, 8108, 6), number(r, 410, 8106, 6)}};
    if (side == 1)
        return (Limits){base, min_i(255, max_i(180, ref + r->gv[3])), {6, 6}};
    return (Limits){number(r, 410, 8115, base), number(r, 410, 8116, 215), {6, 6}};
}
static int page_side(int page) {
    return page == 286 ? 0 : page == 169 ? 1 : page == 377 ? 2 : -1;
}
static const Binding *binding(int side, int i) {
    return side == 0 ? &pad : side == 1 ? &psr : ext + i;
}
int tolerance_default(int page, int id) {
    int side = page_side(page);
    if (page == 169 && (id == 1023 || id == 1025))
        return 1;
    if (side < 0 || id <= 0)
        return 0;
    for (int i = 0; i < (side == 2 ? 12 : 1); i++) {
        const Binding *f = binding(side, i);
        if (id == f->absolute || id == f->enable)
            return 1;
        if (id != f->bright && id != f->dark && id != f->bright_size && id != f->dark_size)
            continue;
        bool demo = app.loaded && app.side == side && app.img[V.active].data ? app.img[V.active].demo_area.w > 0
                                                                             : R.demo >= 0;
        Limits l = defaults(&R, side, demo);
        if (id == f->bright_size || id == f->dark_size)
            return l.minimum[id == f->bright_size];
        int gv = id == f->bright ? l.high : l.dark;
        return f->absolute && !number(&R, page, f->absolute, 1)
                   ? to_percent(gv, reference(&R, side), id == f->bright)
                   : gv;
    }
    return 0;
}
Limits thresholds(const Recipe *r, int side, int layer, bool demo) {
    int page = side == 0 ? 286 : side == 1 ? 169 : 377;
    const Binding *f = binding(side, max_i(0, ext_index(layer)));
    Limits l = defaults(r, side, demo);
    bool absolute = !f->absolute || number(r, page, f->absolute, 1);
    int ref = reference(r, side);
    for (int bright = 0; bright <= 1; bright++) {
        int field = bright ? f->bright : f->dark;
        int *level = bright ? &l.high : &l.dark;
        if (field) {
            int base = absolute ? *level : to_percent(*level, ref, bright);
            int n = number(r, page, field, base);
            *level = absolute ? n : to_gv(n, ref, bright);
        }
        l.minimum[bright] = number(r, page, bright ? f->bright_size : f->dark_size, l.minimum[bright]);
    }
    if (r->lower)
        l.dark = min_i(l.dark, r->gv[4]);
    if (r->upper)
        l.high = min_i(l.high, r->gv[2]);
    l.high = clamp(l.high, 1, 255);
    l.dark = clamp(l.dark, 0, l.high - 1);
    if (side == 1) {
        // Out-of-range sentinels exclude one polarity without changing the other.
        if (!number(r, 169, 1023, 1))
            l.dark = -1;
        if (!number(r, 169, 1025, 1))
            l.high = 256;
    }
    return l;
}
void tolerance_units(Dialog *d, int toggle) {
    int side = page_side(d->page);
    if (side != 0 && side != 2)
        return;
    int ref = reference(&R, side);
    for (int i = 0; i < (side == 0 ? 1 : 12); i++) {
        const Binding *f = binding(side, i);
        if (toggle && f->absolute != toggle)
            continue;
        bool absolute = checked(d, f->absolute);
        for (int bright = 0; bright <= 1; bright++) {
            int id = bright ? f->bright : f->dark;
            int unit = bright ? f->bright_unit : f->dark_unit;
            SetDlgItemTextW(d->hwnd, unit, absolute ? L"GV" : L"%");
            if (toggle) {
                int before = field_int(d, id);
                set_int(d, id, absolute ? to_gv(before, ref, bright) : to_percent(before, ref, bright));
            }
        }
    }
}
