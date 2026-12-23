#include "aoi.h"
#include <string.h>
#define VERIFY(expr)                                                                                           \
    do {                                                                                                       \
        if (!(expr)) {                                                                                         \
            fprintf(logfile, "Feature test failed at line %d: %s\n", __LINE__, #expr);                         \
            ok = false;                                                                                        \
            goto done;                                                                                         \
        }                                                                                                      \
    } while (0)
static void patch(Image *im, Box b, int v) {
    for (int y = b.y; y < b.y + b.h; y++)
        memset(im->data + y * im->w + b.x, v, b.w);
}
static void mark(Image *im, int dx, int dy) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++)
            im->data[(18 + y + dy) * im->w + 18 + x + dx] = (u8)(68 + (17 * x + 11 * y + x * y) % 121);
}
static bool test_matrix(FILE *logfile) {
    bool ok = true;
    Recipe r = {0};
    Image ims[2] = {{0}};
    Results *out = calloc(1, sizeof(*out));
    VERIFY(out && recipe_load(&r, NULL, 0, 1, 0, 0));
    set_number(&r, 114, 1026, 1);
    set_number(&r, 114, 3702, 1);
    set_number(&r, 114, 3982, 3);
    set_number(&r, 114, 3983, 2);
    Box b = {390, 166, 244, 218};
    for (int p = 0; p < 2; p++) {
        VERIFY(image_make(ims + p, 1024, 512));
        memset(ims[p].data, 110, 1024 * 512);
    }
    inspect(&r, ims, 0, out);
    VERIFY(!out->valid && wcsstr(out->error, L"Teach a"));
    for (int p = 0; p < 2; p++)
        VERIFY(mask_add(&r.masks, bank_for(0, p), 15, 0, b, NULL) >= 0);
    draw_demo_code(ims, 0, 0);
    inspect(&r, ims, 0, out);
    VERIFY(!out->valid && wcsstr(out->error, L"unreadable"));
    draw_demo_code(ims + 1, 1, 0);
    inspect(&r, ims, 0, out);
    VERIFY(!out->valid && wcsstr(out->error, L"lot mismatch"));
    draw_demo_code(ims + 1, 0, 1);
    inspect(&r, ims, 0, out);
    VERIFY(out->valid && out->reads == 2 && !wcscmp(out->codes[0].text, L"LOT01-PAD") &&
           !wcscmp(out->codes[1].text, L"LOT01-PSR"));
    fprintf(logfile, "ECC200: read two symbols, rejected missing ROI, blank symbol and a mismatched lot\n");
done:
    free(out);
    recipe_free(&r);
    for (int p = 0; p < 2; p++)
        image_free(ims + p);
    return ok;
}
static bool test_regions(FILE *logfile) {
    bool ok = true;
    Recipe r = {0}, saved = {0};
    Image im = {0};
    Results *out = calloc(1, sizeof(*out));
    VERIFY(out && recipe_load(&r, NULL, 0, 1, 0, 0) && image_make(&im, 160, 80));
    Box b = {10, 10, 120, 60};
    int id = mask_add(&r.masks, 0, 6, 0, b, NULL);
    VERIFY(id >= 0);
    Object *o = r.masks.obj + id;
    memset(im.data, 75, im.w * im.h);
    patch(&im, (Box){10, 26, 120, 6}, 166);
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    patch(&im, (Box){47, 26, 3, 6}, 75);
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 6 && out->items[0].box.x == 37 && out->items[0].box.w == 23);
    o->mode = 9;
    o->layer = 1159;
    o->arg[0] = 95;
    o->arg[1] = 6;
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    o->arg[1] = 7;
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 7);
    o->mode = 12;
    o->arg[1] = 4;
    memset(im.data, 175, im.w * im.h);
    patch(&im, (Box){10, 33, 120, 4}, 70);
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    patch(&im, (Box){25, 33, 8, 4}, 175);
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 8 && out->items[0].area == 32);
    fprintf(logfile, "Dam trace, trigger ratio/minimum continuous width and slit checks passed\n");
    o->mode = 16;
    o->layer = 0;
    o->options = REGION_CONFIGURED | REGION_DIMENSION;
    memset(im.data, 175, im.w * im.h);
    patch(&im, (Box){45, 36, 50, 8}, 75);
    VERIFY(measure_slot(&r, &im, 0, b, o->arg, o->arg + 1) && o->arg[0] == 50 && o->arg[1] == 8);
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    patch(&im, (Box){45, 36, 8, 8}, 175);
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 7);
    set_number(&r, 286, 2206, 20);
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    set_number(&r, 286, 1150, 3);
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 9);
    o->options = REGION_CONFIGURED | REGION_ABSENT;
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 10);
    o->options = REGION_CONFIGURED;
    o->mode = 19;
    o->layer = 1160;
    o->arg[0] = 90;
    o->arg[1] = 98;
    VERIFY(teach_reference(o, &im));
    VERIFY(recipe_save(&r, L"REGION-CHECKS", 0));
    Path path;
    fmt(path, L"%ls.rcp", r.save);
    VERIFY(recipe_load(&saved, path, -1, 1, 0, 0) && saved.masks.n == r.masks.n);
    VERIFY(saved.masks.obj[id].reference && saved.masks.obj[id].layer == 1160 &&
           saved.masks.obj[id].options == REGION_CONFIGURED);
    memset(out, 0, sizeof(*out));
    inspect_features(&saved, &im, 0, out);
    VERIFY(!out->n);
    memset(im.data, 175, im.w * im.h);
    inspect_features(&saved, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 8);
    memset(im.data, 75, im.w * im.h);
    memset(out, 0, sizeof(*out));
    inspect_features(&saved, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 10);
    fprintf(logfile, "Slot dimension, shift, absence and Punch foreground/background round-trip passed\n");
    o->mode = 18;
    o->arg[0] = 5;
    Alignment a = {.dx = 12, .dy = -3, .hits = 1};
    VERIFY(column_at(&r, 0, 22, 7, &a) == 1 && column_at(&r, 0, 45, 7, &a) == 1);
    VERIFY(column_at(&r, 0, 46, 7, &a) == 2 && column_at(&r, 0, 141, 7, &a) == 5 &&
           !column_at(&r, 0, 142, 7, &a));
    o->reversed = true;
    VERIFY(column_at(&r, 0, 46, 7, &a) == 4 && column_at(&r, 0, 141, 7, &a) == 1 &&
           !column_at(&r, 1, 46, 7, &a));
    // Cross the actual 4 MiB filter tile boundary. A 9x9 square survives
    // erosion by two and dilation by one. The detached speck disappears.
    VERIFY(image_make(&im, 2048, 2100));
    memset(im.data, 100, im.w * im.h);
    patch(&im, (Box){90, 2044, 9, 9}, 220);
    patch(&im, (Box){390, 2044, 1, 1}, 220);
    o->mode = 14;
    o->box = (Box){0, 0, im.w, im.h};
    o->arg[0] = 210;
    o->arg[1] = 2;
    o->arg[2] = 1;
    o->options = REGION_CONFIGURED | REGION_BRIGHT;
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->error[0] && out->n == 1 && out->items[0].area == 49 && out->items[0].box.y == 2035);
    o->arg[0] = 50;
    o->arg[1] = 0;
    o->arg[2] = 0;
    o->options = REGION_CONFIGURED;
    memset(out, 0, sizeof(*out));
    inspect_features(&r, &im, 0, out);
    VERIFY(!out->n);
    patch(&im, (Box){0, 2099, 2, 1}, 23);
    inspect_features(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].area == 2 && out->items[0].rank == 1);
    fprintf(logfile, "Mapped reverse columns and Zero Paint at a tile seam: 49 pixels after filtering\n");
done:
    free(out);
    image_free(&im);
    recipe_free(&r);
    recipe_free(&saved);
    return ok;
}
bool test_features(FILE *logfile) {
    if (!test_matrix(logfile) || !test_regions(logfile))
        return false;
    bool ok = true;
    Recipe r = {0}, copy = {0};
    Image im = {0};
    Results *out = calloc(1, sizeof(Results));
    VERIFY(out && recipe_load(&r, NULL, 0, 1, 0, 0));
    mask_free(&r.masks);
    VERIFY(mask_load(&r.masks, L"", r.vh));
    r.sin[76] = 1;
    r.sin[3] = r.sin[64];
    r.sin[65] = 0;
    geometry(&r);
    VERIFY(image_make(&im, 280, 160));
    memset(im.data, 145, im.w * im.h);
    patch(&im, (Box){0, 0, 6, 4}, 4);
    patch(&im, (Box){0, 159, 280, 1}, 254);
    inspect(&r, &im, 0, out);
    VERIFY(out->valid && out->n == 2);
    int top = out->items[0].box.y == -10 ? 0 : 1;
    VERIFY(out->items[top].box.y == -10 && out->items[top].area == 24);
    VERIFY(out->items[1 - top].area == 280);
    set_number(&r, 286, 1359, 0);
    inspect(&r, &im, 0, out);
    VERIFY(!out->valid && !out->n && wcsstr(out->error, L"No active inspection area"));
    set_number(&r, 286, 1359, 1);
    set_number(&r, 169, 1023, 0);
    inspect(&r, &im, 1, out);
    VERIFY(out->valid && out->n == 1 && out->items[0].area == 280);
    set_number(&r, 169, 1023, 1);
    set_number(&r, 169, 1025, 0);
    inspect(&r, &im, 1, out);
    VERIFY(out->valid && out->n == 1 && out->items[0].area == 24);
    set_number(&r, 169, 1023, 0);
    inspect(&r, &im, 1, out);
    VERIFY(!out->valid && !out->n && wcsstr(out->error, L"No active inspection area"));
    set_number(&r, 169, 1023, 1);
    set_number(&r, 169, 1025, 1);
    VERIFY(mask_add(&r.masks, 0, 2, 1041, (Box){400, 20, 32, 20}, NULL) >= 0);
    inspect(&r, &im, 0, out);
    VERIFY(!out->valid && !out->n && wcsstr(out->error, L"No active inspection area"));
    mask_free(&r.masks);
    VERIFY(mask_load(&r.masks, L"", r.vh));
    fprintf(logfile,
            "Ground, Pit and Scratch switches: disabled Pad and independent PSR polarities verified\n");
    fprintf(logfile, "External image with demo recipe: detected first pixel and full-width final row\n");
    memset(im.data, 145, im.w * im.h);
    mark(&im, 0, 0);
    int args[3] = {85, 0, 0};
    int anchor = mask_add(&r.masks, 0, 0, 0, (Box){18, 18, 32, 32}, args);
    VERIFY(anchor == 0);
    VERIFY(teach_reference(r.masks.obj + anchor, &im));
    VERIFY(mask_add(&r.masks, 0, 2, 1041, (Box){92, 96, 18, 18}, NULL) >= 0);
    VERIFY(recipe_save(&r, L"TARGET", 0));
    Path file;
    fmt(file, L"%ls.rcp", r.save);
    VERIFY(recipe_load(&copy, file, -1, 1, 0, 0) && copy.masks.n == 2);
    memset(im.data, 145, im.w * im.h);
    mark(&im, 19, -9);
    patch(&im, (Box){118, 93, 5, 5}, 4);
    inspect(&copy, &im, 0, out);
    VERIFY(out->valid && out->alignment[0].dx == 19 && out->alignment[0].dy == -9);
    VERIFY(out->n == 1 && out->items[0].box.x == 108 && out->items[0].area == 25);
    // After reload, AVD surface masks precede the alignment marks in .studio.
    VERIFY(copy.masks.obj[0].mode == 2 && copy.masks.obj[1].mode == 0);
    copy.masks.obj[0].disabled = true;
    copy.masks.obj[1].reversed = true;
    inspect(&copy, &im, 0, out);
    VERIFY(out->alignment[0].hits == 1 && !out->valid && !out->n &&
           wcsstr(out->error, L"No active inspection area"));
    VERIFY(recipe_save(&copy, L"DISABLED", 0));
    fmt(file, L"%ls.rcp", copy.save);
    Recipe flags;
    VERIFY(recipe_load(&flags, file, -1, 1, 0, 0));
    VERIFY(flags.masks.n == 2 && flags.masks.obj[0].disabled && flags.masks.obj[1].reversed);
    VERIFY(!flags.masks.obj[1].disabled && flags.masks.obj[1].arg[0] == 85);
    flags.masks.obj[0].disabled = false;
    inspect(&flags, &im, 0, out);
    VERIFY(out->valid && out->n == 1 && out->items[0].area == 25);
    recipe_free(&flags);
    copy.masks.obj[0].disabled = false;
    fprintf(logfile, "Disabled and re-enabled a saved RLE mask with the original parameters\n");
    set_number(&copy, 114, 1096, 5);
    inspect(&copy, &im, 0, out);
    VERIFY(!out->valid && out->error[0]);
    fprintf(logfile, "Fiducial round-trip: shift +19,-9; 25 px area; rejected out-of-range match\n");
    mask_free(&r.masks);
    // Three anchors follow a rigid rotation; a fourth has a bad match.
    memset(im.data, 145, im.w * im.h);
    for (int i = 0; i < 4; i++) {
        int dx = (i & 1) * 180, dy = (i >> 1) * 85;
        mark(&im, dx, dy);
        int m = mask_add(&r.masks, 0, 0, 0, (Box){18 + dx, 18 + dy, 32, 32}, args);
        VERIFY(m >= 0 && teach_reference(r.masks.obj + m, &im));
    }
    VERIFY(mask_add(&r.masks, 0, 2, 1041, (Box){239, 90, 14, 14}, NULL) >= 0);
    memset(im.data, 145, im.w * im.h);
    mark(&im, 5, 1);
    mark(&im, 185, 10);
    mark(&im, 1, 86);
    mark(&im, 167, 95);
    patch(&im, (Box){246, 106, 4, 4}, 4);
    set_number(&r, 195, 1158, 10);
    set_value(&r, 195, 2150, L"0.02");
    inspect(&r, &im, 0, out);
    VERIFY(!out->valid && wcsstr(out->error, L"translation limit"));
    set_value(&r, 195, 2150, L"1.0");
    set_number(&r, 195, 2151, 1);
    inspect(&r, &im, 0, out);
    VERIFY(!out->valid && wcsstr(out->error, L"rotation limit"));
    set_number(&r, 195, 2151, 3);
    inspect(&r, &im, 0, out);
    Alignment fit = out->alignment[0];
    fprintf(logfile, "Rotation %.4f degrees, anchors %d/%d, defects %d at %d,%d, area %d\n", fit.degrees,
            fit.hits, fit.anchors, out->n, out->items[0].box.x, out->items[0].box.y, out->items[0].area);
    VERIFY(out->valid && fit.hits == 3 && fit.anchors == 4 && fabs(fit.degrees - 2.86) < .15);
    VERIFY(out->n == 1 && abs(out->items[0].box.x - 236) <= 1 && abs(out->items[0].box.y - 96) <= 1);
    VERIFY(out->items[0].area >= 12 && out->items[0].area <= 20);
    mask_free(&r.masks);
    int sizes[] = {0, 6, 0};
    VERIFY(mask_add(&r.masks, 0, 1, 0, (Box){10, 20, 80, 90}, sizes) >= 0);
    memset(im.data, 75, im.w * im.h);
    patch(&im, (Box){30, 20, 8, 90}, 162);
    patch(&im, (Box){60, 20, 8, 90}, 162);
    inspect(&r, &im, 0, out);
    VERIFY(out->valid && out->n == 0);
    set_number(&r, 286, 1359, 0);
    inspect(&r, &im, 0, out);
    VERIFY(out->valid && out->has_checks && !out->n);
    patch(&im, (Box){33, 60, 5, 6}, 75);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 3 && out->items[0].area == 6);
    set_number(&r, 286, 1359, 1);
    fprintf(logfile, "Empty coverage rejected, geometry-only inspection passed clean and defective images\n");
    set_number(&r, 232, 2295, 10);
    inspect(&r, &im, 0, out);
    VERIFY(!out->n);
    int hole[] = {10, 0, 0};
    VERIFY(mask_add(&r.masks, 0, 3, 0, (Box){120, 20, 56, 56}, hole) >= 0);
    patch(&im, (Box){120, 20, 56, 56}, 168);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 8);
    patch(&im, (Box){143, 43, 10, 10}, 60);
    inspect(&r, &im, 0, out);
    VERIFY(!out->n);
    patch(&im, (Box){143, 43, 10, 10}, 168);
    patch(&im, (Box){153, 43, 10, 10}, 60);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->items[0].rank == 9);
    int pattern[] = {128, 20, 3};
    VERIFY(mask_add(&r.masks, 0, 4, 0, (Box){204, 20, 36, 90}, pattern) >= 0);
    patch(&im, (Box){215, 20, 7, 90}, 155);
    patch(&im, (Box){215, 55, 7, 4}, 75);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 2 && out->items[1].rank == 6);
    set_number(&r, 114, 1095, 1);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 1 && out->overflow);
    mask_free(&r.masks);
    set_number(&r, 114, 1095, 128);
    set_number(&r, 195, 1955, 0);
    VERIFY(mask_add(&r.masks, 6, 2, 1046, (Box){0, 0, 240, 160}, NULL) >= 0);
    VERIFY(mask_add(&r.masks, 6, 2, 2636, (Box){0, 0, 240, 160}, NULL) >= 0);
    set_number(&r, 377, 3183, 240);
    set_number(&r, 377, 3258, 200);
    set_number(&r, 377, 3470, 5);
    memset(im.data, 115, im.w * im.h);
    patch(&im, (Box){10, 10, 100, 3}, 220);
    patch(&im, (Box){10, 13, 3, 90}, 220);
    patch(&im, (Box){107, 13, 3, 90}, 220);
    patch(&im, (Box){40, 60, 6, 6}, 220);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 2 && out->items[0].area == 840 && out->items[1].area == 36);
    set_number(&r, 377, 3470, 40);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 1 && out->items[0].area == 840);
    set_number(&r, 377, 3183, 200);
    set_number(&r, 377, 3189, 36);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 3);
    set_number(&r, 377, 3358, 0);
    inspect(&r, &im, 2, out);
    VERIFY(out->valid && out->n == 2);
    set_number(&r, 377, 3308, 0);
    inspect(&r, &im, 2, out);
    VERIFY(!out->valid && !out->n && wcsstr(out->error, L"No active inspection area"));
    set_number(&r, 377, 3308, 1);
    set_number(&r, 377, 3358, 1);
    set_number(&r, 377, 3184, 0);
    set_number(&r, 377, 3183, 80);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 1 && thresholds(&r, 2, 1046, false).high == 230);
    set_number(&r, 377, 3183, 50);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 3 && thresholds(&r, 2, 1046, false).high == 192);
    fprintf(logfile, "Independent E1 and E12 enable switches, relative 80%% and 50%% thresholds passed\n");
    set_number(&r, 195, 1955, 1);
    inspect(&r, &im, 2, out);
    VERIFY(out->n == 1);
    mask_free(&r.masks);
    VERIFY(mask_add(&r.masks, 0, 2, 1041, (Box){0, 0, im.w, im.h}, NULL) >= 0);
    memset(im.data, 105, im.w * im.h);
    patch(&im, (Box){10, 10, 4, 4}, 2);
    patch(&im, (Box){60, 10, 4, 4}, 2);
    patch(&im, (Box){145, 10, 4, 4}, 2);
    patch(&im, (Box){60, 106, 4, 4}, 2);
    set_number(&r, 195, 1022, 1);
    set_number(&r, 195, 1086, 100);
    set_number(&r, 195, 1159, 64);
    inspect(&r, &im, 0, out);
    VERIFY(out->n == 4 && out->blocks == 3);
    for (int i = 0; i < 4; i++)
        VERIFY(out->items[i].block == (i <= 1 ? 0 : i - 1));
    set_number(&r, 195, 1086, 200);
    inspect(&r, &im, 0, out);
    VERIFY(out->blocks == 2);
    set_number(&r, 195, 1159, 0);
    set_number(&r, 195, 1086, 0);
    inspect(&r, &im, 0, out);
    VERIFY(out->blocks == 4);
    fprintf(logfile, "Configurable 2D reject blocks: four defects grouped into 3, 2, 4 cells\n");
    Image med = {0};
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++)
            im.data[y * im.w + x] = (u8)(x * 161 + y * 9 + x * y * 13);
    VERIFY(transform_image(&im, &med, 1006, 3, 0));
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            int value = sample(&med, x, y), smaller = 0, larger = 0;
            for (int i = -1; i <= 1; i++)
                for (int j = -1; j <= 1; j++) {
                    int other = sample(&im, clamp(x + i, 0, im.w - 1), clamp(y + j, 0, im.h - 1));
                    smaller += other < value;
                    larger += other > value;
                }
            VERIFY(smaller <= 4 && larger <= 4);
        }
    image_free(&med);
    fprintf(logfile, "Eight-connected nested features and overlapping ReInsp E1 / E12 passed\n");
    fprintf(logfile, "Line width, 6-row neck, hole absence/shift, open trace and result cap passed\n");
done:
    image_free(&im);
    recipe_free(&copy);
    recipe_free(&r);
    free(out);
    return ok;
}
