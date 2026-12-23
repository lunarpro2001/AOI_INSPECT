#include "aoi.h"
#include <string.h>

#define TEST(condition)                                                                                        \
    do {                                                                                                       \
        if (!(condition)) {                                                                                    \
            fprintf(logfile, "FAIL fixtures.c:%d %s\n", __LINE__, #condition);                                 \
            return false;                                                                                      \
        }                                                                                                      \
    } while (0)
static bool emit_slices(Str folder, int pass, int gv) {
    Image image = {0};
    if (!image_make(&image, 8192, 2048))
        return false;
    bool ok = true;
    for (int j = 0; j < 3; j++) {
        memset(image.data, gv + j * 12, 8192 * 2048);
        if (j == 1)
            for (int i = 15; i < 33; i++)
                memset(image.data + i * 8192 + 600, 4, 18);
        Path file;
        swprintf(file, PATH_CAP, L"%ls\\시험-样本-TeachImage_pad0-%d.img%ls", folder, pass,
                 j == 0   ? L""
                 : j == 1 ? L"001"
                          : L"002");
        if (!image_save(&image, (Box){0, 0, 8192, 2048}, file))
            ok = false;
    }
    image_free(&image);
    return ok;
}
bool test_fixtures(FILE *logfile) {
    fprintf(logfile, "Imported 8192-pixel slices, Unicode paths and source isolation\n");
    Path folder, src, img, p;
    path_join(folder, app.work, L"Data\\ST11\\시험-样本");
    path_join(img, app.work, L"Image\\ST11\\시험-样本");
    TEST(mkdirs(folder) && mkdirs(img));
    path_join(src, folder, L"시험-样本.rcp");
    TEST(write_bytes(src, NULL, 0));
    int geometry_data[77] = {0, 1, 6000, 8, 8, 1990, 712, 0, 20, 5, 42, 21, 0, 0, 0, 0, 16136, 6021};
    memcpy(geometry_data + 20, "VERSION CODE 1", 14);
    geometry_data[64] = geometry_data[65] = 4;
    geometry_data[76] = 2;
    path_join(p, folder, L"시험-样本.sin");
    TEST(write_bytes(p, geometry_data, 308));
    int vsd[64] = {0};
    vsd[21] = 16383;
    vsd[22] = 6143;
    memcpy(vsd + 27, "VERSION CODE 1", 14);
    path_join(p, folder, L"시험-样本.vsd");
    TEST(write_bytes(p, vsd, 256));
    int ipd[48] = {0, 20, 8150, 17, 8300, 15, 16200, 0};
    path_join(p, folder, L"시험-样本.ipd");
    TEST(write_bytes(p, ipd, 192));
    static const char tolerance[] =
        "; Original comment\r\nPit Level:32\r\nPit Size:7\r\nVendor Field:leave alone\r\n";
    path_join(p, folder, L"시험-样本.tol_exp");
    TEST(write_bytes(p, tolerance, strlen(tolerance)));
    static const char trigger[] =
        "Normal TriggerDist : 39\t  Inner Stretching : 1.25\tOuterStretching : -2.5\r\n";
    path_join(p, folder, L"시험-样本.ctt1");
    TEST(write_bytes(p, trigger, strlen(trigger)));
    int options[78];
    for (int k = 0; k < LEN(options); k++)
        options[k] = 1100 + k;
    memset(options + 33, 0, 128);
    memcpy(options + 33, "VERSION CODE 0", 14);
    path_join(p, folder, L"시험-样本.opt");
    TEST(write_bytes(p, options, sizeof(options)));
    const struct {
        Str ext;
        int size, offset, id;
    } groups[] = {{L"ctt", 164, 0x6C, 8200}, {L"ctt_PSR", 144, 0x5C, 8215}, {L"ctt_ReInsp", 96, 0, 8227}};
    u8 binary[3][164];
    for (int g = 0; g < 3; g++) {
        memset(binary[g], 0xA0 + g, sizeof(binary[g]));
        u8 *base = binary[g] + groups[g].offset;
        for (int row = 0; row < 4; row++) {
            int distance = 39 + g * 10 + row;
            float inner = 1.25f + g + row, outer = -2.5f - g - row;
            memcpy(base + row * 4, &distance, 4);
            memcpy(base + 16 + row * 4, &inner, 4);
            memcpy(base + 32 + row * 4, &outer, 4);
        }
        fmt(p, L"%ls\\시험-样本.%ls", folder, groups[g].ext);
        TEST(write_bytes(p, binary[g], groups[g].size));
    }
    u8 raw[2873];
    for (int j = 0; j < 2873; j++)
        raw[j] = (u8)(j * 17);
    path_join(p, folder, L"시험-样本.tol");
    TEST(write_bytes(p, raw, sizeof(raw)));
    fprintf(logfile, "RLE holes, disconnected spans and boundaries\n");
    Masks original = {0}, reopened = {0};
    TEST(mask_load(&original, NULL, 6144));
    Image pixels = {0};
    TEST(image_make(&pixels, 40, 23));
    for (int j = 2; j < 21; j++)
        for (int i = 2; i < 38; i++) {
            if ((i > 10 && i < 20 && j > 6 && j < 16) || i == 25)
                continue;
            pixels.data[j * 40 + i] = 255;
        }
    int idx = mask_bitmap(&original, 7, 1040, (Box){82, 83, 40, 23}, &pixels, 128);
    TEST(idx == 0 && original.obj[0].nspan > 23);
    Path shape;
    path_join(shape, app.root, L"stencil.avd");
    TEST(mask_save(&original, shape, 6144) && mask_load(&reopened, shape, 6144));
    TEST(reopened.n == 1 && reopened.obj[0].bank == 7 && reopened.obj[0].layer == 1040);
    for (int j = 0; j < 23; j++)
        for (int i = 0; i < 40; i++)
            TEST(mask_hit(&reopened, reopened.obj, i + 82, j + 83) == (pixels.data[j * 40 + i] != 0));
    int scaled = mask_remap(&reopened, 0, (Box){551, 240, 76, 42}, 1040, NULL);
    TEST(scaled == 1);
    for (int y = 0; y < 38; y++)
        for (int x = 0; x < 72; x++)
            TEST(mask_hit(&reopened, reopened.obj + scaled, x + 553, y + 242) ==
                 (pixels.data[(y / 2 + 2) * 40 + x / 2 + 2] != 0));
    int moved = mask_remap(&reopened, scaled, (Box){95, 90, 76, 42}, 1039, NULL);
    TEST(moved == 2 && mask_save(&reopened, shape, 6144) && mask_load(&original, shape, 6144));
    TEST(original.n == 3 && original.obj[2].layer == 1039);
    for (int y = 0; y < 38; y++)
        for (int x = 0; x < 72; x++)
            TEST(mask_hit(&original, original.obj + 2, x + 97, y + 92) ==
                 (pixels.data[(y / 2 + 2) * 40 + x / 2 + 2] != 0));
    fprintf(logfile, "RLE holes preserved after 2x scaling, move and save/load\n");
    mask_free(&original);
    mask_free(&reopened);
    image_free(&pixels);
    TEST(emit_slices(img, 0, 86) && emit_slices(img, 1, 124));
    TEST(change_model(src, -1, 11, 0));
    TEST(!app.loaded && R.passes == 2 && R.vh == 6144);
    TEST(number(&R, 410, 8107, 0) == 32 && number(&R, 410, 8200, 0) == 39);
    TEST(fabs(_wtof(value(&R, 410, 8202, L"0")) + 2.5) < .001);
    fprintf(logfile, "Checking binary triggers, float fields, reserved bytes and v0 options\n");
    Dialog *ed = open_dialog(EXTENSIONS, 0);
    TEST(ed);
    for (int g = 0; g < 3; g++) {
        int id = groups[g].id;
        TEST(field_int(ed, id + 9) == 42 + g * 10);
        TEST(fabs(_wtof(value(&R, 410, id + 10, L"0")) - (4.25 + g)) < .0001);
        set_int(ed, id, 89 + g);
        SetDlgItemTextW(ed->hwnd, id + 7, L"7.125");
        SetDlgItemTextW(ed->hwnd, id + 11, L"-5.75");
    }
    SetDlgItemTextW(ed->hwnd, 8238, L"nan");
    TEST(!extension_apply(ed) && number(&R, 410, 8200, 0) == 39);
    SetDlgItemTextW(ed->hwnd, 8238, L"-5.75");
    TEST(extension_apply(ed));
    DestroyWindow(ed->hwnd);
    TEST(R.dx[1] == 8042 && R.dy[1] == -2);
    start_job(0, 0);
    finish_job();
    TEST(app.loaded && app.img[0].w == 8192 && app.img[1].h == 6144);
    TEST(app.img[0].map && app.img[0].small && sample(app.img, 40, 10) == 86);
    TEST(sample(app.img, 40, 2048) == 98 && sample(app.img + 1, 40, 6142) == 148);
    Image stitched = {0};
    TEST(stitched_image(&R, app.img, &stitched, 2, true));
    TEST(stitched.w == 8117 && stitched.h == 3072 && sample(&stitched, 7000, 100) == 104);
    image_free(&stitched);
    Image l = {0}, r = {0};
    TEST(image_make(&l, 300, 200) && image_make(&r, 300, 200));
    for (int y = 0; y < 200; y++)
        for (int x = 0; x < 300; x++)
            l.data[y * 300 + x] = (u8)((x * 17 + y * 53 + x * y) % 251);
    for (int y = 0; y < 200; y++)
        for (int x = 0; x < 300; x++)
            r.data[y * 300 + x] = (u8)sample(&l, x + 187, y - 2);
    int dx = 190, dy = 1;
    TEST(seam_search(&l, &r, &dx, &dy, 5) == 0 && dx == 187 && dy == -2);
    image_free(&l);
    image_free(&r);
    u8 *prior = app.img[0].data;
    start_job(1, 0);
    finish_job();
    TEST(app.loaded && app.img[0].data == prior && app.side == 0 && app.error[0]);
    TEST(mask_add(&R.masks, 0, 2, 1041, (Box){500, 2000, 200, 200}, NULL) >= 0);
    TEST(mask_add(&R.masks, 1, 2, 1043, (Box){500, 2000, 200, 200}, NULL) >= 0);
    R.threads[9] = 0;
    R.threads[11] = 1;
    start_job(0, 1);
    finish_job();
    TEST(app.results.n == 2);
    TEST(app.results.items[0].box.x <= 591 && app.results.items[0].box.y <= 2054);
    set_number(&R, 410, 8000, 1);
    set_number(&R, 410, 8107, 24);
    TEST(recipe_save(&R, L"new-name", 0));
    fmt(p, L"%ls.tol", R.save);
    size_t n = 0;
    u8 *data = read_bytes(p, &n, sizeof(raw));
    TEST(data && n == sizeof(raw) && !memcmp(data, raw, n));
    free(data);
    for (int g = 0; g < 3; g++) {
        fmt(p, L"%ls\\시험-样本.%ls", folder, groups[g].ext);
        data = read_bytes(p, &n, 164);
        TEST(data && n == (size_t)groups[g].size && !memcmp(data, binary[g], n));
        free(data);
        int distance = 89 + g;
        float inner = 7.125f, outer = -5.75f;
        u8 *at = binary[g] + groups[g].offset;
        memcpy(at, &distance, 4);
        memcpy(at + 24, &inner, 4);
        memcpy(at + 44, &outer, 4);
        fmt(p, L"%ls.%ls", R.save, groups[g].ext);
        data = read_bytes(p, &n, 164);
        TEST(data && n == (size_t)groups[g].size && !memcmp(data, binary[g], n));
        free(data);
    }
    fmt(p, L"%ls.ctt1", R.save);
    data = read_bytes(p, &n, 4096);
    TEST(data && strstr((char *)data, "Normal TriggerDist : 89") && strstr((char *)data, "-5.75"));
    free(data);
    path_join(p, folder, L"시험-样本.opt");
    data = read_bytes(p, &n, sizeof(options));
    TEST(data && n == sizeof(options) && !memcmp(data, options, n));
    free(data);
    options[10] = options[11] = options[13] = options[15] = options[16] = 0;
    fmt(p, L"%ls.opt", R.save);
    data = read_bytes(p, &n, sizeof(options));
    TEST(data && n == sizeof(options) && !memcmp(data, options, n));
    free(data);
    fmt(p, L"%ls.tol_exp", R.save);
    data = read_bytes(p, &n, 2048);
    TEST(data && strstr((char *)data, "Pit Level:24") && strstr((char *)data, "Vendor Field:leave alone"));
    free(data);
    path_join(p, folder, L"시험-样本.tol_exp");
    data = read_bytes(p, &n, 2048);
    TEST(data && n == strlen(tolerance) && !memcmp(tolerance, data, n));
    free(data);
    path_join(p, folder, L"시험-样本.sin");
    data = read_bytes(p, &n, 308);
    TEST(data && n == 308 && !memcmp(data, geometry_data, 308));
    free(data);
    fmt(p, L"%ls.rcp", R.save);
    TEST(change_model(p, -1, 11, 0));
    for (int g = 0; g < 3; g++) {
        int id = groups[g].id;
        TEST(number(&R, 410, id, 0) == 89 + g && _wtof(value(&R, 410, id + 7, L"0")) == 7.125);
        TEST(_wtof(value(&R, 410, id + 11, L"0")) == -5.75 && !number(&R, 410, 8001, 0));
    }
    start_job(0, 0);
    finish_job();
    TEST(app.loaded);
    start_job(0, 1);
    finish_job();
    TEST(app.results.n == 2);
    fprintf(logfile, "Two masked passes, %d defects, %d ms\n", app.results.n, app.results.ms);
    extern double cost[6];
    memset(cost, 0, sizeof(double) * 6);
    uint64_t now = SDL_GetPerformanceCounter();
    for (int i = 0; i < 60; i++) {
        V.oy = i * 10;
        paint_main();
    }
    double fps = 60. * SDL_GetPerformanceFrequency() / (SDL_GetPerformanceCounter() - now);
    fprintf(logfile, "Software renderer, 60 moving frames: %.2f FPS\n", fps);
    for (int i = 0; i < 6; i++)
        fprintf(logfile, "step %d: %.3f ms\n", i, cost[i] * 1000 / 60);
    V.active = 1;
    prior = app.img[1].data;
    int source = sample(&app.img[1], 0, 1);
    start_transform(1006, 3, 0);
    TEST(app.job == 3);
    command(32932);
    finish_job();
    TEST(app.img[1].data == prior && app.results.valid && *app.error);
    start_transform(2825, 3, 1);
    TEST(app.job == 3);
    V.active = 0;
    finish_job();
    TEST(V.active == 1 && app.img[1].data != prior && sample(&app.img[1], 0, 0) == 0);
    TEST(sample(&app.img[1], 3, 2) == source && !app.results.valid);
    start_job(0, 0);
    finish_job();
    start_job(0, 1);
    finish_job();
    TEST(app.results.n == 2 && app.results.valid);
    fprintf(logfile, "Background transform cancellation + channel isolation passed\n");
    fprintf(logfile, "Malformed input and cancellation\n");
    Path bad;
    path_join(bad, app.root, L"broken.avd");
    TEST(write_bytes(bad, raw, sizeof(raw)));
    Masks m = {0};
    TEST(!mask_load(&m, bad, 6144) && !m.obj && !m.spans);
    path_join(bad, app.root, L"invalid.csv");
    TEST(write_bytes(bad, raw, 28));
    TEST(!report_io(bad, false) && app.results.n == 2);
    const char *invalid[] = {"1,0,0,b,2,6,25,25,10", "0,2,0,b,2,6,25,25,10", "0,1,0,b,8191,6,25,25,10",
                             "0,1,0,b,2,6,25,25,10garbage", "0,0,0,b,0,0,20,20,5\n0,0,0,n,15,18,-5,25,10"};
    for (int i = 0; i < LEN(invalid); i++) {
        char row[300];
        int len = snprintf(row, sizeof(row), "side,pass,block,code,x,y,width,height,area\n%s\n", invalid[i]);
        TEST(write_bytes(bad, row, len));
        TEST(!archive_io(bad, false) && app.results.n == 2 && app.results.valid);
    }
    prior = app.img[0].data;
    path_join(bad, img, L"시험-样本-TeachImage_pad0-0.img004");
    TEST(write_bytes(bad, raw, 1));
    start_job(0, 0);
    finish_job();
    bool rejected = app.img[0].data == prior && app.results.n == 2 && *app.error;
    TEST(DeleteFileW(bad) && rejected);
    fprintf(logfile, "Retained previous images and results after 5 invalid CSV files and a missing slice\n");
    start_job(0, 0);
    command(32932);
    finish_job();
    TEST(app.img[0].data == prior && !app.job && !app.worker && *app.error);
    path_join(p, folder, L"시험-样本.sin");
    TEST(write_bytes(p, raw, 17));
    TEST(!change_model(src, -1, 11, 0) && app.loaded);
    TEST(write_bytes(p, geometry_data, 308));
    Path input0, input1;
    path_join(input0, img, L"시험-样本-TeachImage_pad0-0.img");
    path_join(input1, img, L"시험-样本-TeachImage_pad0-1.img");
    Str reversed[] = {input1, input0};
    Str invalid_pair[] = {input0, bad};
    Str mixed[] = {src, input1};
    u8 *prior1 = app.img[1].data;
    TEST(!import_files(mixed, 2, 0) && !app.job);
    TEST(import_files(invalid_pair, 2, 0) && app.job == 5);
    finish_job();
    TEST(*app.error && app.results.valid && app.results.n == 2 && app.img[0].data == prior &&
         app.img[1].data == prior1);
    TEST(import_files(reversed, 2, 1));
    command(32932);
    finish_job();
    TEST(*app.error && app.results.valid && app.img[0].data == prior && app.img[1].data == prior1);
    TEST(import_files(reversed, 2, 1));
    finish_job();
    TEST(!*app.error && V.active == 0 && app.loaded && !app.results.valid);
    TEST(app.img[0].w == 8192 && app.img[1].h == 6144 && sample(app.img, 40, 6142) == 148 &&
         sample(app.img + 1, 40, 10) == 86);
    prior = app.img[0].data;
    TEST(import_files(reversed, 1, 1));
    finish_job();
    TEST(!*app.error && V.active == 1 && app.img[0].data == prior && sample(app.img + 1, 40, 6142) == 148);
    fprintf(logfile, "Batch import: two Unicode split images, error/cancel rollback, ordering, single-pass "
                     "replace passed\n");
    return true;
}
