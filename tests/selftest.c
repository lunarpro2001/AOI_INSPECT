#include "aoi.h"
#include <string.h>

bool test_fixtures(FILE *logfile);
bool test_features(FILE *logfile);
bool test_link(FILE *logfile);
static FILE *logfile;
static int checks;
#define REQUIRE(cond)                                                                                          \
    do {                                                                                                       \
        checks++;                                                                                              \
        if (!(cond)) {                                                                                         \
            fprintf(logfile, "FAIL line %d: %s, Win32 %lu\n", __LINE__, #cond, GetLastError());                \
            return 1;                                                                                          \
        }                                                                                                      \
    } while (0)
static void shot(Str name) {
    Path p;
    path_join(p, app.root, name);
    paint_main();
    save_surface(&app.surface, p);
}
static void dialog_shot(Dialog *d, Str name) {
    Surface s = {0};
    RECT rc;
    GetWindowRect(d->hwnd, &rc);
    surface_init(&s, rc.right - rc.left, rc.bottom - rc.top);
    Path p;
    path_join(p, app.root, name);
    fill(s.dc, (Box){0, 0, d->w, d->h}, RGB(240, 240, 240));
    SendMessageW(d->hwnd, WM_PRINT, (WPARAM)s.dc, PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND | PRF_NONCLIENT);
    save_surface(&s, p);
    surface_free(&s);
}
static void click(Dialog *d, int id) {
    SendMessageW(d->hwnd, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), (LPARAM)GetDlgItem(d->hwnd, id));
}
static void select_mode(Dialog *d, int i) {
    SendDlgItemMessageW(d->hwnd, 1020, CB_SETCURSEL, i, 0);
    SendMessageW(d->hwnd, WM_COMMAND, MAKEWPARAM(1020, CBN_SELCHANGE), (LPARAM)GetDlgItem(d->hwnd, 1020));
}
static int core_test(void) {
    fprintf(logfile, "Resources and initial layout\n");
    int controls_count = 0;
    for (int j = 0; j < 159; j++)
        controls_count += templates[j].n;
    REQUIRE(controls_count == 11465 && GetMenuItemCount(app.menu) == 7);
    REQUIRE(R.opened && R.passes == 2 && !app.loaded);
    shot(L"empty.png");
    REQUIRE(app.layout.panes[2].w > 250 && app.layout.grid.h > 180);
    for (int w = 830; w <= 1920; w += 10) {
        Layout l;
        layout_build(&l, w, 600);
        REQUIRE(l.panes[0].w > 100 && l.panes[0].w + l.panes[1].w + l.panes[2].w == l.dock.x);
        for (int i = 0; toolbar[i].id != -2; i++)
            REQUIRE(l.tool[i].x + l.tool[i].w <= w);
    }
    fprintf(logfile, "Station and image side selection\n");
    command(57601);
    Dialog *d = find_dialog(150);
    REQUIRE(d && checked(d, 2298) && checked(d, 2318));
    click(d, 2300);
    click(d, 2319);
    REQUIRE(checked(d, 2300) && checked(d, 2319) && !checked(d, 2298));
    click(d, 1);
    d = find_dialog(PICKER);
    REQUIRE(d && app.station == 3 && app.bot);
    SendDlgItemMessageW(d->hwnd, 7002, LB_SETCURSEL, 2, 0);
    click(d, 1);
    REQUIRE(R.passes == 3 && R.machine == 3 && R.bot && !app.loaded);
    command(32909);
    d = find_dialog(227);
    REQUIRE(d);
    click(d, 1);
    REQUIRE(app.job == 1);
    finish_job();
    REQUIRE(app.loaded && app.img[2].data && app.img[0].data != app.img[1].data);
    REQUIRE(app.img[0].w == 1024 && app.img[0].h == 6144);
    V.my = 517;
    shot(L"loaded.png");
    fprintf(logfile, "Inspection and histogram\n");
    double avg[4];
    row_stats(app.img, 517, avg);
    for (int i = 0; i < 4; i++)
        REQUIRE(avg[i] > 0);
    for (int side = 0; side < 3; side++) {
        command((int[]){32933, 32943, 32991}[side]);
        finish_job();
        fprintf(logfile, "side %d, count %d, blocks %d, ms %d\n", side, app.results.n, app.results.blocks,
                app.results.ms);
        REQUIRE(app.results.n > 25 && app.side == side && app.results.blocks == 2);
        REQUIRE(app.results.items[0].area > 0);
        if (side == 0)
            shot(L"inspected.png");
    }
    focus_defect(30);
    REQUIRE(app.selected == 30 && app.rv_page == 1 && V.zoom > 1);
    Path file;
    set_number(&R, 114, 1097, 11);
    focus_defect(30);
    REQUIRE(V.zoom == 11);
    set_number(&R, 114, 1097, 0);
    path_join(file, app.root, L"report.csv");
    REQUIRE(report_io(file, true));
    int count = app.results.n;
    app.results.n = 0;
    REQUIRE(report_io(file, false) && app.results.n == count);
    path_join(file, app.root, L"snapshot.zip");
    int pixel = sample(app.img, 45, 89);
    int elapsed = app.results.ms;
    MatrixRead *mark = app.results.codes;
    mark->box = (Box){390, 166, 244, 218};
    mark->pass = 0;
    REQUIRE(read_matrix(app.img, mark->box, mark->text) && !wcscmp(mark->text, L"LOT03-RE"));
    app.results.reads = 1;
    app.results.alignment[1] = (Alignment){.dx = 13,
                                           .dy = -5,
                                           .hits = 3,
                                           .anchors = 4,
                                           .confidence = .925,
                                           .degrees = 1.6,
                                           .tx = 17.51,
                                           .ty = -7.625};
    REQUIRE(archive_io(file, true));
    clear_images();
    REQUIRE(archive_io(file, false));
    REQUIRE(app.loaded && app.side == 2 && app.results.n == count && sample(app.img, 45, 89) == pixel);
    REQUIRE(image_count() == 3 && app.results.valid);
    REQUIRE(app.img[0].demo_area.y == 456 && app.img[1].demo_area.h == 5565);
    Image mirrored = {0};
    REQUIRE(transform_image(app.img, &mirrored, 1002, 0, 0));
    REQUIRE(mirrored.demo_area.y == 123 && mirrored.demo_area.h == 5565);
    image_free(&mirrored);
    REQUIRE(app.results.ms == elapsed && app.results.reads == 1 &&
            !wcscmp(app.results.codes[0].text, L"LOT03-RE"));
    REQUIRE(app.results.alignment[1].hits == 3 && app.results.alignment[1].anchors == 4);
    REQUIRE(fabs(app.results.alignment[1].degrees - 1.6) < .000001 && app.results.alignment[1].ty == -7.625);
    fprintf(logfile, "ZIP preserved decoded text, symbol box, alignment and inspection time\n");
    R.passes = 2;
    start_job(app.side, 1);
    REQUIRE(!app.job && image_count() == 3);
    path_join(file, app.root, L"snapshot-replay.zip");
    REQUIRE(archive_io(file, true));
    clear_images();
    REQUIRE(!app.results.valid);
    REQUIRE(archive_io(file, false) && app.img[2].data && app.results.valid && app.results.n == count);
    R.passes = 3;
    command(32933);
    finish_job();
    command(32955);
    fprintf(logfile, "Teach and dynamic panels\n");
    command(32913);
    d = find_dialog(192);
    REQUIRE(d);
    click(d, 1);
    finish_job();
    d = find_dialog(111);
    REQUIRE(d);
    REQUIRE(SendDlgItemMessageW(d->hwnd, 1020, CB_GETCOUNT, 0, 0) == 20);
    for (int j = 0; j < 20; j++) {
        select_mode(d, j);
        REQUIRE(d->mode == j);
        REQUIRE((GetDlgItem(d->hwnd, 1193) != NULL) == (j == 7));
        REQUIRE((GetDlgItem(d->hwnd, 2611) != NULL) == (j == 2));
        if (j == 7)
            dialog_shot(d, L"cam.png");
    }
    select_mode(d, 7);
    int cam_ops[] = {1219, 1227, 1220};
    for (int j = 0; j < 3; j++) {
        click(d, cam_ops[j]);
        REQUIRE(checked(d, cam_ops[j]));
        for (int i = 0; i < 4; i++) {
            Dialog *zoom = find_dialog(ZOOM + 10 + i);
            REQUIRE(zoom);
            DestroyWindow(zoom->hwnd);
        }
    }
    REQUIRE(image_crop(&d->cam, app.img, (Box){96, 440, 96, 80}));
    d->view.roi = (Box){10, 15, 30, 20};
    d->view.roi_pass = d->view.active;
    set_int(d, 1198, 3);
    set_int(d, 1199, 4);
    Path correction, picture;
    path_join(correction, app.root, L"test.cor");
    path_join(picture, app.root, L"cam-test.png");
    REQUIRE(image_save(&d->cam, (Box){0, 0, 96, 80}, picture));
    REQUIRE(cam_save_correction(d, correction));
    int gray = sample(&d->cam, 39, 15);
    set_int(d, 1198, 1);
    REQUIRE(cam_match(d, correction, picture, true));
    REQUIRE(field_int(d, 1198) == 3 && field_int(d, 1199) == 4 && d->view.roi.x == 56 && d->view.roi.y == 15);
    REQUIRE(sample(&d->cam, 56, 15) == gray);
    set_int(d, 1201, 60);
    set_int(d, 1202, 40);
    REQUIRE(cam_apply(d) && d->cam.w == 60 && d->cam.h == 40);
    REQUIRE(sample(&d->cam, 0, 0) == gray && sample(&d->cam, 1, 1) == gray);
    u8 *kept_cam = d->cam.data;
    static const char invalid_cor[] = "AOI-COR 1\r\nROI 500 700 50 50\r\nGrid 1 1\r\n";
    REQUIRE(write_bytes(correction, invalid_cor, strlen(invalid_cor)));
    REQUIRE(!cam_match(d, correction, picture, false) && kept_cam == d->cam.data);
    fprintf(logfile, "CAM: 4 zoom panes, COR round-trip, flip, scale and rejected invalid range\n");
    select_mode(d, 2);
    CheckDlgButton(d->hwnd, 1051, BST_CHECKED);
    click(d, 1051);
    Dialog *tip = find_dialog(331);
    REQUIRE(tip && checked(tip, 2614) && GetDlgItem(tip->hwnd, 2));
    click(tip, 2621);
    click(tip, 1);
    REQUIRE(number(&R, 331, 7001, -1) == 7);
    tip = open_dialog(331, 0);
    REQUIRE(tip && checked(tip, 2621));
    click(tip, 2615);
    click(tip, 2);
    REQUIRE(number(&R, 331, 7001, -1) == 7);
    CheckDlgButton(d->hwnd, 1051, BST_UNCHECKED);
    click(d, 1051);
    select_mode(d, 15);
    d->view.roi_pass = 0;
    d->view.roi = (Box){390, 166, 244, 218};
    click(d, 7404);
    wchar_t decoded_text[CODE_LENGTH];
    GetDlgItemTextW(d->hwnd, 7405, decoded_text, LEN(decoded_text));
    fprintf(logfile, "Matrix preview: %ls\n", decoded_text);
    REQUIRE(!wcscmp(decoded_text, L"LOT03-PAD"));
    select_mode(d, 2);
    Masks saved_masks = R.masks;
    R.masks = (Masks){0};
    REQUIRE(mask_add(&R.masks, 0, 4, 0, (Box){50, 90, 20, 20}, (int[]){73, 17, 8}) == 0);
    REQUIRE(mask_add(&R.masks, 0, 9, 0, (Box){150, 90, 20, 20}, NULL) == 1);
    REQUIRE(mask_add(&R.masks, 1, 9, 0, (Box){50, 90, 20, 20}, NULL) == 2);
    REQUIRE(mask_add(&R.masks, 0, 9, 0, (Box){100, 90, 20, 20}, NULL) == 3);
    REQUIRE(mask_add(&R.masks, 0, 9, 0, (Box){70, 90, 20, 20}, NULL) == 4);
    R.masks.obj[4].disabled = true;
    REQUIRE(mask_add(&R.masks, 0, 2, 1041, (Box){50, 90, 20, 20}, NULL) == 5);
    REQUIRE(add_span(&R.masks, R.masks.obj + 5, (Span){53, 58, 100}));
    REQUIRE(mask_add(&R.masks, 0, 2, 1038, (Box){50, 90, 20, 20}, NULL) == 6);
    bool prev_dirty = R.dirty, prev_result = app.results.valid;
    teach_action_mode(d, 6);
    teach_probe(d, 0, 60, 100);
    for (int i = 0; i < R.masks.n; i++)
        REQUIRE(R.masks.obj[i].selected == (i == 0 || i == 3));
    REQUIRE(!d->view.roi.w && !IsWindowEnabled(GetDlgItem(d->hwnd, 1018)));
    teach_action_mode(d, 7);
    teach_probe(d, 0, 56, 100);
    REQUIRE(R.masks.obj[5].selected && !R.masks.obj[6].selected);
    teach_probe(d, 0, 60, 100);
    REQUIRE(!R.masks.obj[5].selected && !R.masks.obj[6].selected);
    teach_action_mode(d, 5);
    teach_probe(d, 0, 60, 100);
    REQUIRE(!R.masks.obj[5].selected && R.masks.obj[6].selected);
    REQUIRE(prev_dirty == R.dirty && prev_result == app.results.valid);
    select_mode(d, 4);
    teach_pick(d, R.masks.obj);
    REQUIRE(field_int(d, 1028) == 73 && field_int(d, 1029) == 17 && field_int(d, 1030) == 8);
    teach_action_mode(d, 8);
    REQUIRE(d->mode == 9 && d->action == 4);
    teach_action_mode(d, 9);
    REQUIRE(d->mode == 3 && d->action == 0);
    teach_action_mode(d, 11);
    REQUIRE(d->mode == 0 && d->action == 4);
    REQUIRE(mask_add(&R.masks, 0, 2, 1043, (Box){96, 280, 270, 520}, NULL) >= 0);
    REQUIRE(mask_add(&R.masks, 0, 2, 2636, (Box){564, 280, 350, 520}, NULL) >= 0);
    Dialog *viewer = open_dialog(275, 32971);
    REQUIRE(viewer && checked(viewer, 1964) && checked(viewer, 1022));
    SendDlgItemMessageW(viewer->hwnd, 7519, CB_SETCURSEL, 0, 0);
    viewer_click(viewer, 7519, CBN_SELCHANGE);
    for (int i = 0; i < 17; i++)
        REQUIRE(checked(viewer, 7500 + i));
    Surface overview = {0};
    surface_init(&overview, viewer->w, viewer->h);
    REQUIRE(overview.dc);
    viewer_draw(viewer, overview.dc);
    int lx = 10 + 96 * (viewer->w - 214) / 1024, ly = 41 + 280 * (viewer->h - 81) / 6144;
    int rx = 10 + 564 * (viewer->w - 214) / 1024;
    REQUIRE(GetPixel(overview.dc, lx, ly) == RGB(255, 64, 64));
    REQUIRE(GetPixel(overview.dc, rx, ly) == RGB(255, 224, 130));
    SendDlgItemMessageW(viewer->hwnd, 7500, BM_CLICK, 0, 0);
    viewer_draw(viewer, overview.dc);
    REQUIRE(GetPixel(overview.dc, lx, ly) != RGB(255, 64, 64));
    REQUIRE(GetPixel(overview.dc, rx, ly) == RGB(255, 224, 130));
    click(viewer, 7518);
    for (int i = 0; i < 17; i++)
        REQUIRE(!checked(viewer, 7500 + i));
    click(viewer, 7517);
    for (int i = 0; i < 17; i++)
        REQUIRE(checked(viewer, 7500 + i));
    u8 *visible_pass = app.img[0].data;
    click(viewer, 1965);
    REQUIRE(app.job == 4);
    finish_job();
    REQUIRE(checked(viewer, 1965) && viewer->cam.data && app.img[0].data == visible_pass && app.side == 0);
    POINT center = {142, 180};
    ClientToScreen(viewer->hwnd, &center);
    REQUIRE(viewer_input(viewer, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(center.x, center.y)));
    REQUIRE(viewer->view.zoom == 2 && viewer->view.ox > 0 && viewer->view.oy > 0);
    click(viewer, 7520);
    REQUIRE(viewer->view.zoom == 1 && !viewer->view.ox && !viewer->view.oy);
    click(viewer, 2);
    surface_free(&overview);
    Dialog *illum = open_dialog(296, 33002);
    REQUIRE(illum && GetDlgItem(illum->hwnd, 2283) && GetDlgItem(illum->hwnd, 2284));
    int original_pass = V.active;
    V.active = 0;
    click(illum, 2283);
    REQUIRE(app.job == 4);
    finish_job();
    int padmean = field_int(illum, 2287), band1 = field_int(illum, 2274);
    REQUIRE(padmean == (int)lround(app.img[0].mean) && band1 > 0);
    CheckDlgButton(illum->hwnd, 1022, BST_CHECKED);
    click(illum, 1022);
    click(illum, 2283);
    finish_job();
    REQUIRE(field_int(illum, 2274) >= R.gv[0] && field_int(illum, 2274) > band1);
    click(illum, 2284);
    finish_job();
    REQUIRE(illum->cam.data && app.img[0].data == visible_pass && app.side == 0);
    int psrmean = field_int(illum, 2288);
    REQUIRE(psrmean == (int)lround(illum->cam.mean) && psrmean != padmean);
    click(illum, 2285);
    REQUIRE(!checked(illum, 1022) && field_int(illum, 2274) == 128 && field_int(illum, 2287) == 128 &&
            field_int(illum, 2288) == psrmean);
    u8 *previous_preview = illum->cam.data;
    click(illum, 2284);
    SDL_AtomicSet(&app.cancel, 1);
    finish_job();
    REQUIRE(illum->cam.data == previous_preview && field_int(illum, 2288) == psrmean && !app.job &&
            !app.incoming[0].data);
    click(illum, 2286);
    REQUIRE(field_int(illum, 2279) == 128 && !illum->cam.data);
    V.active = original_pass;
    DestroyWindow(illum->hwnd);
    fprintf(logfile,
            "Independent Pad and PSR illumination: %d / %d GV, Bright Pxl, reset and cancellation passed\n",
            padmean, psrmean);
    fprintf(logfile, "Area viewer: 17 switches, exact LPR / Ext12 colors, alternate side and zoom passed\n");
    mask_free(&R.masks);
    R.masks = saved_masks;
    fprintf(logfile, "Read-only mask/fence hits, trigger pairing and per-object edit controls passed\n");
    select_mode(d, 2);
    dialog_shot(d, L"teach.png");
    int n = R.masks.n;
    d->view.roi = (Box){50, 600, 42, 31};
    d->view.roi_pass = 0;
    click(d, 1018);
    REQUIRE(R.masks.n == n + 1);
    REQUIRE(!app.results.valid && !app.results.n);
    command(32970);
    Dialog *stat = find_dialog(272);
    REQUIRE(stat);
    REQUIRE(GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2179), GWLP_USERDATA) == 1);
    REQUIRE(GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2839), GWLP_USERDATA) == 0);
    dialog_shot(stat, L"status.png");
    fprintf(logfile, "Sandbox save, AVD and settings roundtrip\n");
    for (int bank = 1; bank < 9; bank++)
        REQUIRE(mask_add(&R.masks, bank, 2, 1041, (Box){100, 700, 80, 60}, NULL) >= 0);
    set_number(&R, 195, 1547, 1);
    R.gv[3] = 88;
    R.threads[11] = 1;
    REQUIRE(recipe_save(&R, NULL, 0));
    fmt(file, L"%ls.rcp", R.save);
    Recipe copy;
    REQUIRE(recipe_load(&copy, file, -1, 1, 0, 0));
    REQUIRE(copy.machine == 3 && copy.bot && copy.demo == 2 && copy.passes == 3);
    REQUIRE(copy.masks.n == R.masks.n && copy.masks.used == 27 + 8 * 56);
    REQUIRE(copy.threads[11] && copy.gv[3] == 88 && number(&copy, 195, 1547, 0) == 1);
    REQUIRE(mask_hit(&copy.masks, copy.masks.obj, 52, 602) && !mask_hit(&copy.masks, copy.masks.obj, 51, 601));
    REQUIRE(recipe_save(&copy, L"ROUNDTRIP", 0));
    Path avd1, avd2;
    fmt(avd1, L"%ls.avd", R.save);
    fmt(avd2, L"%ls.avd", copy.save);
    size_t size1, size2;
    u8 *a = read_bytes(avd1, &size1, 1000000), *b = read_bytes(avd2, &size2, 1000000);
    REQUIRE(a && b && size1 == size2 && !memcmp(a, b, size1));
    free(a);
    free(b);
    recipe_free(&copy);
    fprintf(logfile, "WIC stream codecs and image operations\n");
    Image small = {0}, decoded = {0};
    REQUIRE(image_crop(&small, app.img, (Box){6, 450, 201, 133}));
    Str formats[] = {L"bmp", L"png", L"tif", L"jpg", L"img001"};
    for (int i = 0; i < LEN(formats); i++) {
        fmt(file, L"%ls\\sample.%ls", app.root, formats[i]);
        REQUIRE(image_save(&small, (Box){0, 0, small.w, small.h}, file));
        REQUIRE(image_load(&decoded, file) && decoded.w == 201 && decoded.h == 133);
        if (i < 3)
            REQUIRE(abs(sample(&small, 20, 50) - sample(&decoded, 20, 50)) < 2);
    }
    Recipe export_recipe = {.passes = 1};
    COPY(export_recipe.name, L"Encoder");
    for (int jpeg = 0; jpeg < 2; jpeg++) {
        set_number(&export_recipe, 195, 1046, jpeg);
        set_number(&export_recipe, 195, 1337, 96);
        REQUIRE(image_series(&export_recipe, &small, 0, app.root));
        path_join(file, app.root, L"Encoder-TeachImage_pad0-0.img");
        size_t nbytes;
        u8 *encoded = read_bytes(file, &nbytes, 1024 * 1024);
        REQUIRE(encoded && nbytes > 8 &&
                (jpeg ? (encoded[0] == 0xff && encoded[1] == 0xd8) : !memcmp(encoded, "\x89PNG\r\n\x1a\n", 8)));
        free(encoded);
        REQUIRE(image_load(&decoded, file) && decoded.w == small.w && decoded.h == small.h);
        if (!jpeg)
            REQUIRE(!memcmp(small.data, decoded.data, small.w * small.h));
    }
    recipe_free(&export_recipe);
    int ops[] = {1006, 1, 2, 2825, 2826, 1002, 1007, 1225, 1226};
    for (int i = 0; i < LEN(ops); i++)
        REQUIRE(image_op(&decoded, ops[i], 3, 1));
    image_free(&small);
    image_free(&decoded);
    fprintf(logfile, "Teach table, edit invalidation and multiline serial scripts\n");
    close_dialogs();
    d = open_dialog(270, 0);
    REQUIRE(d);
    set_int(d, 1188, 41);
    click(d, 1195);
    set_int(d, 1188, 82);
    click(d, 1195);
    REQUIRE(number(&R, 6000, 0, -1) == 2);
    SendDlgItemMessageW(d->hwnd, 1720, LB_SETCURSEL, 1, 0);
    click(d, 1737);
    SendMessageW(d->hwnd, WM_COMMAND, MAKEWPARAM(1720, LBN_SELCHANGE), (LPARAM)GetDlgItem(d->hwnd, 1720));
    REQUIRE(field_int(d, 1188) == 82);
    click(d, 1736);
    REQUIRE(number(&R, 6000, 0, -1) == 1);
    click(d, 1724);
    REQUIRE(d->mode == 2);
    click(d, 1195);
    REQUIRE(number(&R, 6002, 0, -1) == 1);
    V.roi = (Box){65, 500, 52, 53};
    V.roi_pass = V.active = 0;
    set_int(d, 1188, 20);
    int oldcount = R.masks.n;
    click(d, 1003);
    REQUIRE(R.masks.n == oldcount + 1);
    // Put a known 4x4 pit inside the newly taught Pad mask. With the
    // restricted ROI the sample's original defects are outside the mask.
    for (int y = 605; y < 609; y++)
        memset(app.img[0].data + (size_t)y * app.img[0].w + 55, 2, 4);
    start_job(0, 1);
    finish_job();
    fprintf(logfile, "SPC review after teach: valid %d, count %d, error %ls\n", app.results.valid,
            app.results.n, app.error);
    REQUIRE(app.results.valid && app.results.n);
    Dialog *spc = open_dialog(216, 0);
    REQUIRE(spc);
    int target = app.results.items[0].rank + 1;
    SendDlgItemMessageW(spc->hwnd, 1226, LB_SETCURSEL, target, 0);
    SendMessageW(spc->hwnd, WM_COMMAND, MAKEWPARAM(1226, LBN_DBLCLK), (LPARAM)GetDlgItem(spc->hwnd, 1226));
    REQUIRE(app.selected == 0 && app.results.valid);
    V.active = 0;
    command(57634);
    command(57637);
    REQUIRE(!app.results.valid && app.selected == -1 && !app.results.n);
    close_dialogs();
    command(32913);
    d = find_dialog(192);
    REQUIRE(d);
    click(d, 1);
    finish_job();
    d = find_dialog(111);
    REQUIRE(d);
    select_mode(d, 5);
    d->view.active = 1;
    d->view.roi = (Box){100, 200, 12, 10};
    d->view.roi_pass = 0;
    set_int(d, 1028, 211);
    CheckDlgButton(d->hwnd, 1038, BST_UNCHECKED);
    CheckDlgButton(d->hwnd, 1039, BST_UNCHECKED);
    CheckDlgButton(d->hwnd, 1040, BST_CHECKED);
    CheckDlgButton(d->hwnd, 1041, BST_UNCHECKED);
    CheckDlgButton(d->hwnd, 1257, BST_UNCHECKED);
    CheckDlgButton(d->hwnd, 2861, BST_UNCHECKED);
    int old = sample(app.img + 1, 103, 205);
    int border = sample(app.img, 112, 205);
    commit_roi(d);
    REQUIRE(sample(app.img, 103, 205) == 211 && sample(app.img + 1, 103, 205) == old);
    REQUIRE(sample(app.img, 111, 209) == 211 && sample(app.img, 112, 205) == border);
    close_dialogs();
    stat = open_dialog(272, 0);
    REQUIRE(stat);
    REQUIRE(!GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2171), GWLP_USERDATA));
    R.sin[7] = 6;
    teach_status(stat);
    REQUIRE(GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2172), GWLP_USERDATA));
    R.sin[7] = 0;
    d = open_dialog(154, 0);
    REQUIRE(d);
    d->view.roi = (Box){45, 400, 800, 2700};
    d->view.roi_pass = 0;
    commit_roi(d);
    REQUIRE(GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2171), GWLP_USERDATA));
    REQUIRE(!GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2172), GWLP_USERDATA));
    REQUIRE(!GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2194), GWLP_USERDATA));
    d = open_dialog(147, 0);
    REQUIRE(d);
    d->view.roi = (Box){45, 400, 180, 126};
    d->view.roi_pass = 0;
    commit_roi(d);
    REQUIRE(GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2172), GWLP_USERDATA));
    REQUIRE(!GetWindowLongPtrW(GetDlgItem(stat->hwnd, 2195), GWLP_USERDATA));
    REQUIRE(number(&R, 5400, 0, 0) == 8 && number(&R, 5410, 0, 0) == 6);
    REQUIRE(recipe_save(&R, L"CALIBRATED", 0));
    fmt(file, L"%ls.rcp", R.save);
    REQUIRE(recipe_load(&copy, file, -1, 1, 0, 0));
    REQUIRE(number(&copy, 5400, 24, -1) == 844 && number(&copy, 5410, 21, -1) == 525);
    recipe_free(&copy);
    close_dialogs();
    // Verify per-side pre-selection dialogs & independent Pad/PSR IP data
    command(32797);
    REQUIRE(find_dialog(192) != NULL);
    close_dialogs();
    command(32945);
    REQUIRE(find_dialog(192) != NULL);
    close_dialogs();
    command(32818);
    REQUIRE(find_dialog(227) != NULL);
    close_dialogs();
    command(32874);
    d = find_dialog(227);
    REQUIRE(d);
    radio(d, 1341); // PSR
    int pad_ip_before = R.ipd_side[0][3];
    click(d, 1);
    finish_job();
    d = find_dialog(180);
    REQUIRE(d && d->side == 1);
    R.ipd_side[1][3] = 7777;
    REQUIRE(R.ipd_side[0][3] == pad_ip_before);
    close_dialogs();
    d = open_dialog(262, 0);
    REQUIRE(d);
    wchar_t script[512], readback[512];
    *script = 0;
    for (int i = 0; i < 10; i++)
        wcscat(script, L"TEST 설정 12345\r\n");
    set_int(d, 2172, 138);
    SetDlgItemTextW(d->hwnd, 1695, script);
    SetDlgItemTextW(d->hwnd, 1697, L"PAD");
    SetDlgItemTextW(d->hwnd, 1698, L"PSR");
    SetDlgItemTextW(d->hwnd, 1696, L"Do not save");
    click(d, 1007);
    DestroyWindow(d->hwnd);
    d = open_dialog(262, 0);
    REQUIRE(d && field_int(d, 2172) == 138);
    GetDlgItemTextW(d->hwnd, 1695, readback, LEN(readback));
    REQUIRE(!wcscmp(script, readback));
    REQUIRE(GetWindowTextLengthW(GetDlgItem(d->hwnd, 1696)) == 0);
    fprintf(logfile, "Dialogs and all ten tabs\n");
    close_dialogs();
    command(32871);
    d = find_dialog(179);
    REQUIRE(d && TabCtrl_GetItemCount(d->tab) == 10);
    for (int j = 0; j < 10; j++) {
        NMHDR notify = {d->tab, 1174, TCN_SELCHANGE};
        TabCtrl_SetCurSel(d->tab, j);
        SendMessageW(d->hwnd, WM_NOTIFY, 1174, (LPARAM)&notify);
        REQUIRE(d->page == tabs[j].id);
        if (j == 2) {
            Limits levels = thresholds(&R, 0, 0, true);
            REQUIRE(checked(d, 1359) && checked(d, 1027) && field_int(d, 1242) == levels.high &&
                    field_int(d, 1243) == levels.dark);
            REQUIRE(field_int(d, 1122) == levels.minimum[1] && field_int(d, 1244) == levels.minimum[0]);
            dialog_shot(d, L"control.png");
        }
        if (j == 5) {
            REQUIRE(checked(d, 1023) && checked(d, 1025));
            REQUIRE(field_int(d, 1074) == tolerance_default(169, 1074) &&
                    field_int(d, 1079) == tolerance_default(169, 1079));
        }
        if (j == 7) {
            REQUIRE(checked(d, 3184) && checked(d, 3414) && checked(d, 3308) && checked(d, 3358));
            wchar_t unit[20] = {0};
            GetDlgItemTextW(d->hwnd, 3176, unit, LEN(unit));
            REQUIRE(!wcscmp(unit, L"GV"));
            int high = field_int(d, 3183), dark = field_int(d, 3182);
            SendDlgItemMessageW(d->hwnd, 3184, BM_CLICK, 0, 0);
            GetDlgItemTextW(d->hwnd, 3176, unit, LEN(unit));
            REQUIRE(!wcscmp(unit, L"%") && field_int(d, 3183) <= 100 && !checked(d, 3184));
            Limits relative = thresholds(&R, 2, 1046, true);
            REQUIRE(abs(relative.high - high) <= 1 && abs(relative.dark - dark) <= 1);
            SendDlgItemMessageW(d->hwnd, 3184, BM_CLICK, 0, 0);
            REQUIRE(checked(d, 3184) && field_int(d, 3183) == relative.high &&
                    field_int(d, 3182) == relative.dark);
            fprintf(logfile, "Control parameter units and thresholds matched the detector\n");
        }
        if (j == 9)
            REQUIRE(checked(d, 1547));
    }
    close_dialogs();
    DWORD before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 159; i++) {
        int id = templates[i].id;
        Dialog *dlg = open_dialog(id, 0);
        REQUIRE(dlg && IsWindow(dlg->hwnd));
        DestroyWindow(dlg->hwnd);
    }
    REQUIRE(app.dialogs == NULL);
    fprintf(logfile, "GDI before %lu after %lu\n", before, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
    REQUIRE(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) <= before + 30);
    REQUIRE(change_model(NULL, 3, 1, 0));
    start_job(0, 0);
    finish_job();
    REQUIRE(!app.loaded && *app.error);
    fprintf(logfile, "Twelve input passes, triplet navigation, review and supplemental mask data\n");
    REQUIRE(change_model(NULL, 0, 1, 0));
    R.sin[76] = 12;
    R.vsd[21] = 12 * 1024 - 1;
    R.sin[3] = 48;
    R.sin[16] = 12 * 1024 - 46;
    for (int ch = 0; ch < 12; ch++)
        R.sin[64 + ch] = 4;
    geometry(&R);
    start_job(2, 1);
    finish_job();
    REQUIRE(app.loaded && app.results.valid && app.results.n > 300 && app.img[11].data);
    focus_defect(app.results.n - 1);
    REQUIRE(V.active == 11);
    paint_main();
    Box next = app.layout.group;
    REQUIRE(next.w > 0);
    pointer_event(WM_LBUTTONDOWN, next.x + 1, next.y + 1, 0);
    REQUIRE(V.active == 0);
    pointer_event(WM_LBUTTONDOWN, next.x + 1, next.y + 1, 0);
    REQUIRE(V.active == 3);
    int bank = bank_for(2, 11);
    REQUIRE(bank_side(bank) == 2 && bank_pass(bank) == 11);
    int extra = mask_add(&R.masks, bank, 2, 1043, (Box){460, 200, 80, 80}, NULL);
    REQUIRE(extra >= 0 && add_span(&R.masks, &R.masks.obj[extra], (Span){480, 510, 208}));
    REQUIRE(recipe_save(&R, L"TWELVE", 0));
    fmt(file, L"%ls.rcp", R.save);
    REQUIRE(change_model(file, -1, 1, 0) && R.passes == 12);
    Object *last = &R.masks.obj[R.masks.n - 1];
    REQUIRE(last->bank == bank && last->nspan == 1 && mask_hit(&R.masks, last, 484, 208) &&
            !mask_hit(&R.masks, last, 484, 205));
    REQUIRE(test_features(logfile));
    REQUIRE(test_fixtures(logfile));
    REQUIRE(test_link(logfile));
    return 0;
}
int self_test(void) {
    Path p;
    path_join(p, app.root, L"test.log");
    logfile = _wfopen(p, L"wb");
    if (!logfile)
        return 3;
    setvbuf(logfile, NULL, _IONBF, 0);
    int rc = core_test();
    fprintf(logfile, "%s: %d checks\n", rc ? "FAILED" : "PASS", checks);
    fclose(logfile);
    return rc;
}
