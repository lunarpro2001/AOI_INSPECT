#include "aoi.h"
#include <SDL_syswm.h>
#include <shellapi.h>
#include <objbase.h>
#include <stdarg.h>
#include <string.h>
#include <locale.h>

static HGLOBAL printer_mode, printer_names;
static int after_load, after_side, after_pass = -1;
static struct {
    int first, count;
    Path base[MAX_PASSES];
} batch;

static void host_set_after_load(int cmd) {
    after_load = cmd;
}
static void host_open_for_side(int target_cmd, int side, int pass) {
    side = clamp(side, 0, 2);
    if (app.loaded && app.side == side) {
        geometry_side(&R, side);
        app.pending_pass = pass;
        if (pass >= 0 && pass < R.passes) {
            V.active = pass;
            V.view = pass + 1;
        } else {
            V.view = 0;
        }
        switch (target_cmd) {
            case 32944:
            case 32913:
                app.live = app.auto_run = false;
                open_dialog(111, target_cmd);
                break;
            case 32797:
            case 32918:
                open_dialog(147, target_cmd);
                break;
            case 32945:
            case 32917:
                open_dialog(154, target_cmd);
                break;
            case 32874:
            case 33004:
                open_dialog(180, target_cmd);
                break;
            case 32818:
                open_dialog(175, target_cmd);
                break;
            case 33018:
                open_dialog(372, target_cmd);
                break;
            case 33022:
                open_dialog(180, target_cmd);
                break;
            default:
                break;
        }
    } else {
        after_load = target_cmd;
        after_side = side;
        after_pass = pass;
        start_job(side, 0);
    }
}
static void host_refresh(void) {
    app.dirty = true;
}
static void host_update_title(void) {
    wchar_t text[1400];
    Path path;
    Str ext = R.ati_format ? L".ati" : L".rcp";
    if (*R.save)
        fmt(path, L"%ls%ls", R.save, ext);
    else if (*R.source)
        fmt(path, L"%ls%ls", R.source, ext);
    else
        fmt(path, L"Workspace\\Data\\ST%02d\\%ls\\%ls.rcp", R.machine, R.name, R.name);
    fmt(text, L"AOI Inspection Studio 300 frame C0 PC0 - %ls%ls   [%ls · Mode-%lc · %ls]",
        R.opened ? path : L"Untitled", R.dirty ? L" *" : L"", R.bot ? L"Bot" : L"Top", L'A' + R.optics,
        app.role);
    SetWindowTextW(app.hwnd, text);
    refresh();
}
static bool host_pick_file(HWND owner, Path path, bool save, Str filter, Str ext, Str dir) {
    if (app.test || app.headless)
        return false;
    OPENFILENAMEW of = {.lStructSize = sizeof(of),
                        .hwndOwner = owner,
                        .lpstrFilter = filter,
                        .lpstrFile = path,
                        .nMaxFile = PATH_CAP,
                        .lpstrInitialDir = dir,
                        .lpstrDefExt = ext,
                        .Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_EXPLORER |
                                 (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST)};
    if (!(save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)))
        return false;
    if (save && *R.source) {
        Path parent_dir;
        COPY(parent_dir, R.source);
        parent(parent_dir);
        size_t n = wcslen(parent_dir);
        if (!_wcsnicmp(parent_dir, path, n) && path[n] == L'\\') {
            status(L"Original recipe directory is read-only.");
            return false;
        }
    }
    return true;
}
static void host_inspection_changed(void) {
    if (app.job || !app.results.valid)
        return;
    invalidate_results();
    dialog_refresh();
    status(L"Inspection settings changed. Press F5 for a new result.");
}
static void host_invalidate_results(void) {
    app.frame_seq++;
    app.selected = -1;
    app.rv_page = 0;
    memset(&app.results, 0, sizeof(app.results));
    app.results.side = app.side;
    refresh();
}
static void host_clear_images(void) {
    for (int i = 0; i < MAX_PASSES; i++)
        image_free(app.img + i);
    V = (View){.zoom = 1, .modifying = -1};
    view_reset(&V);
    app.loaded = app.auto_run = app.live = false;
    app.side = 0;
    app.review_passes = 0;
    invalidate_results();
}
static void host_close_model(void) {
    close_dialogs();
    clear_images();
    image_free(&app.clip);
    app.clip_view = false;
    int optics = R.optics;
    recipe_free(&R);
    R = (Recipe){.demo = -1,
                 .machine = app.station,
                 .bot = app.bot,
                 .passes = 2,
                 .vw = 16384,
                 .vh = 60000,
                 .optics = optics,
                 .gv = {128, 0, 255, 78, 60},
                 .upper = 1,
                 .lower = 1};
    update_title();
}
static bool host_confirm_change(void) {
    if (!R.dirty || !R.opened || app.test)
        return true;
    if (app.headless)
        return false;
    int rc = MessageBoxW(app.hwnd, L"Save changes to a sandbox copy?", L"AOI Inspection Studio",
                         MB_YESNOCANCEL | MB_ICONQUESTION);
    if (rc == IDYES) {
        if (!recipe_save(&R, NULL, 0)) {
            status(L"Cannot save sandbox copy.");
            return false;
        }
    }
    return rc != IDCANCEL;
}
static bool host_change_model(Str file, int demo, int station, int bot) {
    if (app.job || !confirm_change())
        return false;
    Recipe next;
    if (!recipe_load(&next, file, demo, station, bot, R.optics)) {
        status(L"Invalid recipe. Check the .sin, .vsd, .avd and binary file sizes.");
        return false;
    }
    close_model();
    R = next;
    app.station = R.machine;
    app.bot = R.bot;
    if (file && *file)
        add_recent(file);
    update_title();
    menu_refresh();
    status(L"ST%02d %ls  |  %ls.rcp  |  %d passes%ls", R.machine, R.bot ? L"Bot" : L"Top", R.name, R.passes,
           R.demo >= 0 ? L"  |  Offline sample" : L"");
    return true;
}
static int load_thread(void *data) {
    int p = (int)(intptr_t)data;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    bool ok = app.job == 5 ? image_load_slices(&app.incoming[p], batch.base[p])
                           : load_pass(&app.incoming[p], &R, app.target, p);
    if (SUCCEEDED(hr))
        CoUninitialize();
    return ok ? 0 : 1;
}
static int worker(void *data) {
    bool reload = (intptr_t)data != 0;
    if (reload) {
        // Limit parallel WIC scratch space to three decoders, including
        // recipes with more channels than visible image panes.
        int begin = app.job == 5 ? batch.first : 0;
        int end = app.job == 5 ? begin + batch.count : R.passes;
        for (int base = begin; base < end && !*app.error && !SDL_AtomicGet(&app.cancel); base += 3) {
            SDL_Thread *loads[3] = {0};
            int n = min_i(3, end - base);
            for (int i = 0; i < n; i++)
                loads[i] = SDL_CreateThread(load_thread, "Strip decoder", (void *)(intptr_t)(base + i));
            for (int i = 0; i < n; i++) {
                int err;
                if (loads[i])
                    SDL_WaitThread(loads[i], &err);
                else
                    err = load_thread((void *)(intptr_t)(base + i));
                if (err && !*app.error)
                    fmt(app.error,
                        L"%ls image %d unavailable. Check the selected side, file names and slice sizes.",
                        side_names[app.target], base + i);
            }
        }
    }
    if (app.job == 2 && !*app.error) {
        inspect(&R, reload ? app.incoming : app.img, app.target, &app.pending);
        if (*app.pending.error)
            COPY(app.error, app.pending.error);
    }
    PostMessageW(app.hwnd, WM_DONE, 0, 0);
    return 0;
}
static int transform_thread(void *unused) {
    (void)unused;
    int p = app.transform.channel;
    if (!transform_image(&app.img[p], &app.incoming[p], app.transform.op, app.transform.parameter,
                         app.transform.dy))
        COPY(app.error, L"Cannot apply image operation.");
    PostMessageW(app.hwnd, WM_DONE, 0, 0);
    return 0;
}
static void host_start_transform(int op, double parameter, int dy) {
    if (app.job)
        return;
    if (!app.img[V.active].data) {
        status(L"Load an image in the active channel first.");
        return;
    }
    app.auto_run = app.live = false;
    app.job = 3;
    app.target = app.side;
    app.transform.channel = V.active;
    app.transform.parameter = parameter;
    app.transform.dy = dy;
    app.transform.op = op;
    app.transform.progress = 0;
    *app.error = 0;
    app.editing = -1;
    SDL_AtomicSet(&app.cancel, 0);
    for (Dialog *d = app.dialogs; d; d = d->next)
        EnableWindow(d->hwnd, FALSE);
    status(L"Processing channel %d. Press Esc to cancel.", V.active);
    app.worker = SDL_CreateThread(transform_thread, "AOI image transform", NULL);
    if (!app.worker) {
        COPY(app.error, L"Cannot start image processor.");
        finish_job();
    }
}
static void host_start_job(int side, int run) {
    if (app.job || side < 0 || side > 2)
        return;
    if (!R.opened) {
        status(L"Open a model first.");
        return;
    }
    if (run && app.review_passes && side == app.side && app.review_passes != R.passes) {
        app.auto_run = false;
        status(L"Archive pass count differs from recipe. Load matching images before inspection.");
        return;
    }
    if (R.passes < 1 || R.passes > MAX_PASSES) {
        app.live = app.auto_run = false;
        status(L"Check pass count in Strip information.");
        return;
    }
    app.job = run ? 2 : 1;
    app.target = side;
    *app.error = 0;
    SDL_AtomicSet(&app.cancel, 0);
    app.editing = -1;
    for (Dialog *d = app.dialogs; d; d = d->next)
        EnableWindow(d->hwnd, FALSE);
    bool reload = !app.loaded || side != app.side || !run;
    status(L"%ls %ls ...", run ? L"Inspecting" : L"Loading", side_names[side]);
    app.worker = SDL_CreateThread(worker, "AOI offline job", (void *)(intptr_t)reload);
    if (!app.worker) {
        COPY(app.error, L"Cannot start worker.");
        finish_job();
    }
}
static void host_finish_job(void) {
    if (!app.job)
        return;
    if (app.worker) {
        SDL_WaitThread(app.worker, NULL);
        app.worker = NULL;
    }
    int job = app.job;
    app.job = 0;
    if (!app.incoming[0].data)
        app.edit_num = 0;
    for (Dialog *d = app.dialogs; d; d = d->next)
        EnableWindow(d->hwnd, TRUE);
    if (SDL_AtomicGet(&app.cancel))
        COPY(app.error, L"Operation cancelled.");
    SDL_AtomicSet(&app.cancel, 0);
    if (*app.error) {
        if (job == 2) {
            invalidate_results();
            dialog_refresh();
        }
        for (int i = 0; i < MAX_PASSES; i++)
            image_free(app.incoming + i);
        app.auto_run = app.live = false;
        app.edit_num = 0;
        after_load = 0;
        status(L"%ls", app.error);
        return;
    }
    if (job == 5) {
        for (int p = batch.first; p < batch.first + batch.count; p++) {
            image_free(app.img + p);
            app.img[p] = app.incoming[p];
            app.incoming[p] = (Image){0};
        }
        app.loaded = true;
        invalidate_results();
        V = (View){.active = batch.first,
                   .zoom = 1,
                   .modifying = -1,
                   .view = V.view && batch.count == 1 ? batch.first + 1 : 0};
        for (Dialog *dlg = app.dialogs; dlg; dlg = dlg->next)
            if (dlg->canvas)
                dlg->view = V;
        dialog_refresh();
        status(L"Imported %d image(s) from channel %d   |   %ls", batch.count, batch.first,
               batch.base[batch.first]);
        return;
    }
    if (job == 4) {
        preview_finish();
        return;
    }
    if (job == 3) {
        int p = app.transform.channel;
        image_free(app.img + p);
        app.img[p] = app.incoming[p];
        app.incoming[p] = (Image){0};
        invalidate_results();
        V.active = p;
        V.roi = (Box){0};
        V.gv = sample(app.img + p, V.mx, V.my);
        status(L"Image processing applied to channel %d. Save Image to export.", p);
        dialog_refresh();
        return;
    }
    if (app.incoming[0].data) {
        bool running = app.auto_run, live = app.live;
        clear_images();
        app.auto_run = running;
        app.live = live;
        memcpy(app.img, app.incoming, sizeof(app.img));
        memset(app.incoming, 0, sizeof(app.incoming));
        app.side = app.target;
        app.loaded = true;
        invalidate_results();
        V.active = clamp(app.edit_num, 0, R.passes - 1);
        app.edit_num = 0;
        for (Dialog *d = app.dialogs; d; d = d->next)
            if (d->canvas)
                d->view = V;
    }
    if (job == 2) {
        app.results = app.pending;
        app.insp_seq++;
        app.rv_page = 0;
        app.selected = -1;
        status(L"%ls inspection  |  %ls  |  Defects %d%ls   Blocks %d   %d ms", side_names[app.side],
               app.results.n ? L"NG" : L"OK", app.results.n, app.results.overflow ? L"+" : L"",
               app.results.blocks, app.results.ms);
        if (app.auto_run && link_send(4))
            link_send(9);
        if (number(&R, 114, 1051, 0)) {
            Path p;
            fmt(p, L"%ls\\%ls-%llu.csv", app.sandbox, R.name, GetTickCount64());
            report_io(p, true);
        }
    } else
        status(L"%ls  |  %d channels   %d x %d px%ls", side_names[app.side], R.passes, app.img[0].w,
               app.img[0].h, R.demo >= 0 ? L"  |  Synthetic sample" : L"");
    app.next_run = SDL_GetTicks64() + 1200;
    dialog_refresh();
    if (after_load) {
        int next = after_load, sd = after_side, ps = after_pass;
        after_load = 0;
        after_pass = -1;
        if (next == 32944 || next == 32913 || next == 32797 || next == 32918 || next == 32945 ||
            next == 32917 || next == 32874 || next == 33004 || next == 32818 || next == 33018 || next == 33022)
            host_open_for_side(next, next == 33022 ? app.side : sd, ps);
        else
            command(next);
    }
}
static void print_view(bool setup) {
    if (app.test || app.headless)
        return;
    PRINTDLGW pd = {.lStructSize = sizeof(pd),
                    .hwndOwner = app.hwnd,
                    .hDevMode = printer_mode,
                    .hDevNames = printer_names,
                    .Flags = setup ? PD_PRINTSETUP : PD_RETURNDC | PD_NOPAGENUMS | PD_NOSELECTION};
    BOOL ok = PrintDlgW(&pd);
    printer_mode = pd.hDevMode;
    printer_names = pd.hDevNames;
    if (!ok || setup || !pd.hDC)
        return;
    DOCINFOW doc = {.cbSize = sizeof(doc), .lpszDocName = L"AOI Inspection report"};
    HDC dc = pd.hDC;
    Surface *s = &app.surface;
    if (StartDocW(dc, &doc) > 0) {
        StartPage(dc);
        double scale =
            fmin((double)GetDeviceCaps(dc, HORZRES) / s->w, (double)GetDeviceCaps(dc, VERTRES) / s->h);
        BITMAPINFO bi = {.bmiHeader = {sizeof(BITMAPINFOHEADER), s->w, -s->h, 1, 32, BI_RGB}};
        StretchDIBits(dc, 0, 0, (int)(s->w * scale), (int)(s->h * scale), 0, 0, s->w, s->h, s->bits, &bi,
                      DIB_RGB_COLORS, SRCCOPY);
        EndPage(dc);
        EndDoc(dc);
    }
    DeleteDC(dc);
}

static void clipboard_action(bool paste) {
    if (!app.loaded) {
        status(L"No image loaded.");
        return;
    }
    Image *im = app.img + V.active;
    if (!paste) {
        app.copied = V;
        app.clip_view = true;
        image_free(&app.clip);
        if (V.roi.w && V.roi_pass == V.active && image_crop(&app.clip, im, V.roi))
            status(L"Copied ROI  %d x %d", V.roi.w, V.roi.h);
        else
            status(L"Copied view coordinates and zoom.");
    } else if (app.clip.data) {
        Image *c = &app.clip;
        if (im->w < c->w || im->h < c->h) {
            status(L"ROI exceeds target image.");
            return;
        }
        int x = clamp(V.mx, 0, im->w - c->w), y = clamp(V.my, 0, im->h - c->h);
        for (int j = 0; j < c->h; j++)
            memcpy(im->data + (j + y) * im->w + x, c->data + j * c->w, c->w);
        image_stats(im);
        V.roi = (Box){x, y, c->w, c->h};
        V.roi_pass = V.active;
        invalidate_results();
        status(L"Pasted ROI to channel %d. Save image to export.", V.active);
    } else if (app.clip_view) {
        double cz = view_pzoom(&app.copied, app.copied.active);
        int cox = view_pox(&app.copied, app.copied.active);
        int coy = view_poy(&app.copied, app.copied.active);
        view_set_pane(&V, V.active, cz, cox, coy);
        status(L"Restored view.");
    } else
        status(L"Copy buffer empty.");
}
static void save_positions(void) {
    for (Dialog *d = app.dialogs; d; d = d->next) {
        RECT rc;
        GetWindowRect(d->hwnd, &rc);
        wchar_t id[32], xy[64];
        fmt(id, L"%d", d->id);
        fmt(xy, L"%ld %ld", rc.left, rc.top);
        WritePrivateProfileStringW(L"Windows", id, xy, app.settings);
    }
    int x, y, w, h;
    SDL_GetWindowPosition(app.window, &x, &y);
    SDL_GetWindowSize(app.window, &w, &h);
    wchar_t val[100];
    fmt(val, L"%d %d %d %d", x, y, w, h);
    WritePrivateProfileStringW(L"Windows", L"Main", val, app.settings);
    status(L"Window positions saved.");
}
static void host_command(int id) {
    if (id == 32932 || id == 32982) {
        app.auto_run = app.live = false;
        if (app.job)
            SDL_AtomicSet(&app.cancel, 1);
        status(L"Offline cycle stopped.");
        return;
    }
    if (app.job) {
        status(L"Operation in progress. Use Stop to cancel.");
        return;
    }
    if (id >= 57616 && id <= 57631) {
        Path path;
        wchar_t key[32];
        fmt(key, L"File%d", id - 57616);
        GetPrivateProfileStringW(L"Recent", key, L"", path, PATH_CAP, app.settings);
        if (exists(path))
            change_model(path, -1, app.station, app.bot);
        else
            open_dialog(PICKER, id);
        return;
    }
    if ((id >= 32947 && id <= 32954) || (id >= 32974 && id <= 32977)) {
        if (!R.opened) {
            status(L"Open a model first.");
            return;
        }
        int index = id >= 32974 ? 4 + (id - 32974) % 2 : (id - 32947) % 4;
        apply_preset(index, id <= 32950 || id == 32974 || id == 32975);
        return;
    }
    Path path = {0};
    Image *im = app.img + V.active;
    if (id == 32944 || id == 32913 || id == 32797 || id == 32918 || id == 32945 || id == 32917) {
        if (!R.opened) {
            status(L"Open a model first.  Ctrl+O");
            return;
        }
        open_dialog(192, id);
        return;
    }
    if (id == 32874 || id == 33004 || id == 32818 || id == 33018) {
        if (!R.opened) {
            status(L"Open a model first.  Ctrl+O");
            return;
        }
        open_dialog(227, id);
        return;
    }
    if (id == 33022) {
        if (!R.opened) {
            status(L"Open a model first.  Ctrl+O");
            return;
        }
        if (!app.loaded) {
            after_load = 33022;
            after_side = app.side;
            after_pass = -1;
            start_job(app.side, 0);
            return;
        }
        open_dialog(180, id);
        return;
    }
    int dlg = link_id(commands, id, 0);
    if ((dlg == 111 || dlg == 147 || dlg == 154 || dlg == 175 || dlg == 372 || dlg == 334 || dlg == 235 ||
         dlg == 360 || id == 32972 || id == 32969 || id == 32933 || id == 32943 || id == 32991 || id == 32912 ||
         id == 32914 || id == 32788 || id == 32789 || id == 33011 || id == 33012) &&
        !app.loaded) {
        status(L"Load an image first.  Teach > Load image");
        return;
    }
    if (!R.opened && (dlg == 227 || dlg == 146 || dlg == 143 || dlg == 178 || id == 32958 || id == 57603 ||
                      id == 57604 || id == 32931 || (id >= 32771 && id <= 32775))) {
        status(L"Open a model first.  Ctrl+O");
        return;
    }
    if (dlg) {
        if (dlg == 111)
            app.live = app.auto_run = false;
        open_dialog(dlg, id);
        return;
    }
    switch (id) {
        case 57665:
            PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
            break;
        case 57600:
        case 57602:
            if (confirm_change()) {
                close_model();
                status(L"Ready");
            }
            break;
        case 57603:
        case 32771:
        case 32773:
        case 32774:
        case 32775: {
            int section = id == 57603 ? 0 : id;
            if (recipe_save(&R, NULL, section)) {
                status(L"Saved %ls  |  %ls", section ? L"section" : L"sandbox copy", R.last_write);
                menu_refresh();
                update_title();
            } else
                status(L"Sandbox save failed. Check permissions and mask dimensions.");
            break;
        }
        case 57604:
            open_dialog(PICKER, id);
            break;
        case 57606:
        case 57607:
            print_view(id == 57606);
            break;
        case 57609:
            open_dialog(PREVIEW, id);
            break;
        case 32872:
            save_positions();
            break;
        case 32927:
            open_dialog(179, id);
            break;
        case 57634:
        case 57637:
            clipboard_action(id == 57637);
            break;
        case 32933:
        case 32943:
        case 32991:
        case 32959:
            start_job(id == 32959 ? app.side : id == 32933 ? 0 : id == 32943 ? 1 : 2, 1);
            break;
        case 32931:
            app.auto_run = true;
            app.live = false;
            start_job(app.side, 1);
            break;
        case 32981:
            if (R.opened) {
                app.live = true;
                app.auto_run = false;
                start_job(app.side, 0);
            } else
                status(L"Open an offline source.");
            break;
        case 32930:
        case 32996:
        case 32941:
        case 32942:
        case 32987:
        case 32993:
        case 32995:
            if (R.demo < 0) {
                status(L"No acquisition device. Use Load image for offline strips.");
                break;
            }
            if (id == 32993 || id == 32995)
                after_load = 32912;
            start_job(id == 32942 || id == 32995 ? 1 : id == 32987 ? 2 : 0, 0);
            break;
        case 32983: {
            if (!im->data) {
                status(L"Auto Focus requires a motion controller.");
                break;
            }
            double energy = 0;
            int count = 0;
            for (int y = 1; y < im->h; y += 4)
                for (int x = 1; x < im->w; x += 4) {
                    int i = y * im->w + x;
                    energy += abs(im->data[i] - im->data[i - 1]) + abs(im->data[i] - im->data[i - im->w]);
                    count++;
                }
            status(L"Offline focus metric %.3f   |   No motion controller", energy / max_i(1, count));
            break;
        }
        case 32972:
            app.toolbar_mode = 1;
            open_dialog(111, id);
            break;
        case 32973:
            app.toolbar_mode = 2;
            app.hide_hist = false;
            open_dialog(106, id);
            open_dialog(216, id);
            refresh();
            break;
        case 32912:
        case 32788:
            fmt(path, L"%ls\\Image\\ST%02d\\%ls-%llu", app.sandbox, R.machine, R.name, GetTickCount64());
            if (image_count() != R.passes) {
                status(L"Load a recipe with the same number of passes before saving the series.");
                break;
            }
            if (image_series(&R, app.img, app.side, path))
                status(L"Saved image series  |  %ls", path);
            else
                status(L"Image series export failed.");
            break;
        case 32914:
        case 32789:
        case 33011:
        case 33012: {
            Box b = {0, 0, im->w, im->h};
            if (id == 33011 || id == 33012) {
                if (!V.roi.w || V.roi_pass != V.active) {
                    status(app.ko ? L"ROI가 올바르지 않습니다." : L"Invalid ROI.");
                    break;
                }
                b = V.roi;
                if (id == 33012) {
                    b.x = 0;
                    b.w = im->w;
                }
            }
            fmt(path, L"%ls-%ls-%d.png", R.name, prefix[app.side], V.active);
            if (pick_file(app.hwnd, path, true, L"Image\0*.png;*.jpg;*.bmp;*.tif\0\0", L"png", app.sandbox))
                status(image_save(im, b, path) ? L"Saved %ls" : L"Could not write %ls", path);
            break;
        }
        case 33005:
        case 33006:
            if (id == 33005 && !app.loaded && !app.results.valid) {
                status(L"Load an image or run an inspection first.");
                break;
            }
            if (id == 33005)
                fmt(path, L"%ls-%ls.zip", R.name, prefix[app.side]);
            if (pick_file(app.hwnd, path, id == 33005, L"Image archive or report\0*.zip;*.csv\0\0", L"zip",
                          app.sandbox)) {
                if (archive_io(path, id == 33005))
                    status(L"Archive / report  |  %ls", path);
                else
                    status(app.ko ? L"압축파일이 아닙니다." : L"Invalid report.");
            }
            break;
        case 32956:
            clear_images();
            dialog_refresh();
            status(L"Image windows cleared.");
            break;
        case 32962:
            app.hide_hist = !app.hide_hist;
            refresh();
            break;
        case 33016:
            app.gray = !app.gray;
            refresh();
            break;
        case 32955:
            view_reset(&V);
            refresh();
            break;
        case 32978:
        case 32979:
        case 32980:
            V.view = id - 32978;
            V.active = max_i(0, V.view - 1);
            refresh();
            break;
        case 32969: {
            Box edge;
            app.edges = !app.edges;
            if (measure_edges(im, &edge))
                status(L"Edge X   %d - %d", edge.x, edge.x + edge.w - 1);
            else
                status(L"No edges.");
            break;
        }
        case 32957: {
            Str error = validate(&R, app.side);
            status(L"%ls", error ? error : L"Strip data valid.");
            if (!app.test && !app.headless)
                MessageBoxW(app.hwnd, app.status, L"Validate strip data",
                            MB_OK | (error ? MB_ICONWARNING : MB_ICONINFORMATION));
            break;
        }
        case 32958:
            status(save_vs(&R) ? L"Saved to Workspace\\VSData" : L"!! VS data overflow");
            break;
        case 32801:
            link_open();
            break;
        case 33019:
            if (!app.results.valid)
                status(L"No inspection result available.");
            else if (!link_send(4) || !link_send(9))
                status(L"Handler disconnected. Result not sent.");
            else
                status(L"Result sent to Handler.");
            break;
        case 32966:
        case 33008:
            COPY(app.role, L"Operator");
            update_title();
            status(L"Logged out.");
            break;
        case 33025:
            open_dialog(255, id);
            break;
        default:
            status(L"Command %d unavailable.", id);
    }
}

// Accept one recipe/archive or an ordered set of pass images. Keep all
// old channel buffers and the verdict until the complete selection decodes.
static bool host_import_files(Str const *paths, int count, int first) {
    if (app.job || !paths || count < 1 || count > MAX_PASSES)
        return false;
    for (int i = 0; i < count; i++) {
        Str ext = wcsrchr(paths[i], L'.');
        bool recipe = is_recipe_ext(ext);
        bool review = ext && (!_wcsicmp(ext, L".zip") || !_wcsicmp(ext, L".csv"));
        if (recipe || review) {
            if (count != 1) {
                status(L"Open recipes and reports separately from pass images.");
                return false;
            }
            Path full;
            DWORD len = GetFullPathNameW(paths[i], PATH_CAP, full, NULL);
            if (!len || len >= PATH_CAP)
                return false;
            if (recipe)
                return change_model(full, -1, app.station, app.bot);
            bool valid = archive_io(full, false);
            status(valid ? L"Loaded archive / report" : L"Invalid archive / report");
            return valid;
        }
    }
    if (!R.opened) {
        status(L"Open a recipe first.");
        return false;
    }
    if (count == image_count())
        first = 0;
    if (first < 0 || first >= image_count() || count > image_count() - first) {
        status(L"Too many images for the selected starting channel.");
        return false;
    }
    for (int i = 0; i < count; i++) {
        DWORD len = GetFullPathNameW(paths[i], PATH_CAP, batch.base[first + i], NULL);
        if (!len || len + 4 > PATH_CAP) {
            status(L"Image path is too long.");
            return false;
        }
    }
    batch.first = first;
    batch.count = count;
    app.auto_run = app.live = false;
    app.job = 5;
    app.target = app.side;
    app.editing = -1;
    *app.error = 0;
    SDL_AtomicSet(&app.cancel, 0);
    for (Dialog *d = app.dialogs; d; d = d->next)
        EnableWindow(d->hwnd, FALSE);
    status(L"Decoding %d channel(s). Press Esc to cancel.", count);
    app.worker = SDL_CreateThread(worker, "AOI pass import", (void *)(intptr_t)1);
    if (!app.worker) {
        COPY(app.error, L"Cannot start the import worker.");
        finish_job();
        return false;
    }
    return true;
}
static void handle_drop(HDROP drop) {
    UINT count = DragQueryFileW(drop, 0xffffffff, NULL, 0);
    if (!count || count > MAX_PASSES) {
        status(L"Drop up to 12 channel images at a time.");
        return;
    }
    int first = V.active;
    POINT pos;
    if (DragQueryPoint(drop, &pos) && !V.view) {
        int base = V.active / 3 * 3;
        for (int i = 0; i < 3; i++)
            if (base + i < image_count() && inside(app.layout.panes[i], pos.x, pos.y))
                first = base + i;
    }
    Path names[MAX_PASSES];
    Str files[MAX_PASSES];
    for (UINT i = 0; i < count; i++) {
        if (DragQueryFileW(drop, i, NULL, 0) >= PATH_CAP || !DragQueryFileW(drop, i, names[i], PATH_CAP)) {
            status(L"Cannot read the dropped file name.");
            return;
        }
        files[i] = names[i];
    }
    import_files(files, (int)count, first);
}
static void capture_window(void) {
    paint_main();
    if (!app.surface.dc) {
        status(L"Display is unavailable.");
        return;
    }
    RECT rc;
    GetWindowRect(app.hwnd, &rc);
    Surface frame = {0};
    surface_init(&frame, rc.right - rc.left, rc.bottom - rc.top);
    Path file;
    fmt(file, L"%ls\\%ls-window-%llu.png", app.sandbox, R.name, GetTickCount64());
    SendMessageW(app.hwnd, WM_PRINT, (WPARAM)frame.dc, PRF_NONCLIENT | PRF_CLIENT);
    status(save_surface(&frame, file) ? L"Window snapshot  |  %ls" : L"Cannot save %ls", file);
    surface_free(&frame);
}
static bool keyboard(WPARAM key) {
    if (GetKeyState(VK_CONTROL) & 0x8000) {
        switch (key) {
            case 'N':
                command(57600);
                break;
            case 'O':
                command(57601);
                break;
            case 'S':
                command(57603);
                break;
            case 'P':
                command(57607);
                break;
            case 'C':
                command(57634);
                break;
            case 'V':
                command(57637);
                break;
            case 'T':
                command(32913);
                break;
            case 'L':
                command(32909);
                break;
            case 'I':
                command(32959);
                break;
            case 'D':
                open_dialog(ATLAS, 0);
                break;
            default:
                return false;
        }
        return true;
    }
    if (app.editing >= 0 && !app.job) {
        int i = app.editing, *v = &R.gv[i];
        if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9)
            key = key - VK_NUMPAD0 + '0';
        if (key >= '0' && key <= '9')
            *v = clamp((app.edit_first ? 0 : *v) * 10 + (int)key - '0', 0, 255);
        else if (key == VK_BACK)
            *v /= 10;
        else if (key == VK_UP || key == VK_DOWN)
            *v = clamp(*v + (key == VK_UP ? 1 : -1), 0, 255);
        else if (key == VK_TAB) {
            app.editing = (i + 1) % 5;
            app.edit_first = true;
            refresh();
            return true;
        } else {
            app.editing = -1;
            refresh();
            return true;
        }
        app.edit_first = false;
        R.dirty = true;
        inspection_changed();
        refresh();
        return true;
    }
    switch (key) {
        case VK_F1:
            open_dialog(ATLAS, 0);
            break;
        case VK_F2:
            open_dialog(OPTICS, 0);
            break;
        case VK_F3:
            open_dialog(179, 0);
            break;
        case VK_F4:
            open_dialog(STITCH, 0);
            break;
        case VK_F5:
            command(32959);
            break;
        case VK_F12:
            capture_window();
            break;
        case VK_F6:
            V.active = (V.active + image_count() + ((GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1)) %
                       max_i(1, image_count());
            if (V.view)
                V.view = V.active + 1;
            refresh();
            break;
        case VK_HOME:
            command(32955);
            break;
        case VK_ESCAPE:
            if (app.job || app.auto_run || app.live)
                command(32932);
            else {
                V.roi = (Box){0};
                refresh();
            }
            break;
        case VK_NEXT:
        case VK_PRIOR:
            focus_defect(clamp(app.selected + (key == VK_NEXT ? 1 : -1), 0, max_i(0, app.results.n - 1)));
            break;
        default:
            return false;
    }
    return true;
}
static LRESULT CALLBACK main_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    (void)id;
    (void)ref;
    switch (msg) {
        case WM_COMMAND:
            command(LOWORD(wp));
            return 0;
        case WM_DROPFILES: {
            HDROP drop = (HDROP)wp;
            handle_drop(drop);
            DragFinish(drop);
            return 0;
        }
        case WM_CLOSE:
            if (app.worker) {
                SDL_AtomicSet(&app.cancel, 1);
                finish_job();
            }
            if (confirm_change())
                app.quit = true;
            return 0;
        case WM_REFRESH:
            if (app.job == 3) {
                app.transform.progress = (int)wp;
                refresh();
            }
            return 0;
        case WM_DONE:
            finish_job();
            return 0;
        case WM_KEYDOWN:
            if (keyboard(wp))
                return 0;
            break;
        case WM_PRINT: {
            HDC dc = (HDC)wp;
            POINT pos = {0};
            RECT rc;
            if (lp & PRF_NONCLIENT) {
                DefWindowProcW(hwnd, msg, wp, PRF_NONCLIENT);
                GetWindowRect(hwnd, &rc);
                ClientToScreen(hwnd, &pos);
                pos.x -= rc.left;
                pos.y -= rc.top;
            }
            if ((lp & PRF_CLIENT) && app.surface.dc)
                BitBlt(dc, pos.x, pos.y, app.surface.w, app.surface.h, app.surface.dc, 0, 0, SRCCOPY);
            return 0;
        }
        case WM_PRINTCLIENT:
            if (app.surface.dc)
                BitBlt((HDC)wp, 0, 0, app.surface.w, app.surface.h, app.surface.dc, 0, 0, SRCCOPY);
            return 0;
        case WM_DPICHANGED:
            if (!app.test) {
                int cw = 1280, ch = 800;
                SDL_GetRendererOutputSize(app.renderer, &cw, &ch);
                app.dpi = HIWORD(wp);
                app.ui_scale = aoi_calc_scale(hwnd, cw, ch);
                ui_rebuild_fonts();
                refresh();
            }
            return 0;
        case WM_SIZE:
            if (!app.test && wp != SIZE_MINIMIZED) {
                int nw = LOWORD(lp), nh = HIWORD(lp);
                double ns = aoi_calc_scale(hwnd, nw, nh);
                if (fabs(ns - app.ui_scale) > 0.04) {
                    app.ui_scale = ns;
                    ui_rebuild_fonts();
                }
            }
            refresh();
            break;
        case WM_PAINT:
            refresh();
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT && app.mousex < app.layout.dock.x &&
                app.mousey >= app.layout.panes[0].y && app.mousey < app.layout.status.y) {
                SetCursor(LoadCursorW(NULL, IDC_CROSS));
                return 1;
            }
            break;
        case WM_MOUSEWHEEL: {
            POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            pointer_event(msg, pt.x, pt.y, GET_WHEEL_DELTA_WPARAM(wp));
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
            pointer_event(msg, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_CAPTURECHANGED:
            V.drag = 0;
            app.pressed = 0;
            refresh();
            break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
static HFONT make_font(Str face, int height, int weight, int italic) {
    return CreateFontW(-height, 0, 0, 0, weight, italic, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                       face);
}
static void host_ui_rebuild_fonts(void) {
    if (app.font) DeleteObject(app.font);
    if (app.bold) DeleteObject(app.bold);
    if (app.italic) DeleteObject(app.italic);
    if (app.mono) DeleteObject(app.mono);
    if (app.small) DeleteObject(app.small);
    if (app.tool) DeleteObject(app.tool);
    if (app.test) {
        app.font = make_font(L"Tahoma", 12, 400, 0);
        app.bold = make_font(L"Tahoma", 11, 700, 0);
        app.italic = make_font(L"Arial", 14, 700, 1);
        app.mono = make_font(L"Consolas", 13, 700, 0);
        app.small = make_font(L"Tahoma", 11, 400, 0);
        app.tool = make_font(L"Arial", 11, 700, 1);
    } else {
        app.font = make_font(L"Malgun Gothic", ui_px(14), 400, 0);
        app.bold = make_font(L"Malgun Gothic", ui_px(13), 700, 0);
        app.italic = make_font(L"Malgun Gothic", ui_px(15), 700, 1);
        app.mono = make_font(L"Consolas", ui_px(14), 700, 0);
        app.small = make_font(L"Malgun Gothic", ui_px(12), 400, 0);
        app.tool = make_font(L"Malgun Gothic", ui_px(12), 700, 0);
    }
    surface_free(&app.toolbar_cache);
}
static void aoi_host_register_app(void) {
    AoiHost *h = aoi_host_ptr();
    h->refresh = host_refresh;
    h->command = host_command;
    h->pick_file = host_pick_file;
    h->update_title = host_update_title;
    h->invalidate_results = host_invalidate_results;
    h->inspection_changed = host_inspection_changed;
    h->clear_images = host_clear_images;
    h->start_job = host_start_job;
    h->start_transform = host_start_transform;
    h->finish_job = host_finish_job;
    h->confirm_change = host_confirm_change;
    h->change_model = host_change_model;
    h->close_model = host_close_model;
    h->import_files = host_import_files;
    h->ui_rebuild_fonts = host_ui_rebuild_fonts;
    h->set_after_load = host_set_after_load;
    h->open_for_side = host_open_for_side;
}
static bool initialize(HINSTANCE instance) {
    app.instance = instance;
    app.station = 1;
    app.pending_pass = -1;
    app.ko = true;
    app.editing = app.selected = -1;
    COPY(app.role, L"Operator");
    GetModuleFileNameW(NULL, app.root, LEN(app.root));
    parent(app.root);
    if (app.test)
        path_join(app.root, app.root, L"self-test");
    Path override;
    DWORD n = GetEnvironmentVariableW(L"AOI_WORKSPACE", override, PATH_CAP);
    if (n && n < PATH_CAP && !app.test)
        COPY(app.work, override);
    else
        path_join(app.work, app.root, L"Workspace");
    path_join(app.sandbox, app.work, L"Sandbox");
    if (!mkdirs(app.sandbox))
        return false;
    // Locate read-only ATIVision root if present beside app or project root.
    if (!app.test) {
        Path probe = {0}, data_sub = {0};
        path_join(probe, app.root, L"ATIVision");
        path_join(data_sub, probe, L"Data");
        if (GetFileAttributesW(data_sub) != INVALID_FILE_ATTRIBUTES) {
            COPY(app.ati_root, probe);
        } else {
            COPY(probe, app.root);
            for (int up = 0; up < 4 && !*app.ati_root; up++) {
                parent(probe);
                Path cand;
                path_join(cand, probe, L"ATIVision");
                path_join(data_sub, cand, L"Data");
                if (GetFileAttributesW(data_sub) != INVALID_FILE_ATTRIBUTES)
                    COPY(app.ati_root, cand);
            }
        }
    }
    path_join(app.settings, app.sandbox, L"Studio.ini");
    if (!exists(app.settings)) {
        const u8 bom[] = {0xff, 0xfe};
        write_bytes(app.settings, bom, 2);
    }
    Str dirs[] = {L"History", L"Log\\StripInfo", L"Temp", L"Data\\ST01", L"Image\\ST01", L"VSData"};
    for (int i = 0; i < LEN(dirs); i++) {
        Path p;
        path_join(p, app.work, dirs[i]);
        mkdirs(p);
    }
    INITCOMMONCONTROLSEX init = {sizeof(init), ICC_WIN95_CLASSES | ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&init);
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER))
        return false;
    SDL_SetHint(SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int w = app.test ? 1440 : min_i(1536, work.right - work.left - 36),
        h = app.test ? 860 : min_i(950, work.bottom - work.top - 94);
    int x = SDL_WINDOWPOS_CENTERED, y = SDL_WINDOWPOS_CENTERED;
    wchar_t pos[100];
    if (!app.test && GetPrivateProfileStringW(L"Windows", L"Main", L"", pos, LEN(pos), app.settings)) {
        int sx, sy, sw, sh;
        if (swscanf(pos, L"%d%d%d%d", &sx, &sy, &sw, &sh) == 4 &&
            MonitorFromPoint((POINT){sx + 40, sy + 40}, MONITOR_DEFAULTTONULL)) {
            x = sx;
            y = sy;
            w = clamp(sw, 830, 8192);
            h = clamp(sh, 550, 4320);
        }
    }
    app.window = SDL_CreateWindow("AOI Inspection Studio", x, y, max_i(830, w), max_i(550, h),
                                  SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    if (!app.window)
        return false;
    SDL_SetWindowMinimumSize(app.window, 830, 550);
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(app.window, &info))
        return false;
    app.hwnd = info.info.win.window;
    SendMessageW(app.hwnd, WM_SETICON, ICON_SMALL,
                 (LPARAM)LoadImageW(instance, MAKEINTRESOURCEW(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                    GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    SendMessageW(app.hwnd, WM_SETICON, ICON_BIG,
                 (LPARAM)LoadImageW(instance, MAKEINTRESOURCEW(101), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
                                    GetSystemMetrics(SM_CYICON), LR_SHARED));
    menu_refresh();
    if (!app.test)
        app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_ACCELERATED);
    if (!app.renderer)
        app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_SOFTWARE);
    if (!app.renderer)
        return false;
    SetWindowSubclass(app.hwnd, main_proc, 1, 0);
    DragAcceptFiles(app.hwnd, TRUE);
    app.dpi = aoi_window_dpi(app.hwnd);
    {
        int cw = w, ch = h;
        SDL_GetRendererOutputSize(app.renderer, &cw, &ch);
        app.ui_scale = aoi_calc_scale(app.hwnd, cw, ch);
    }
    host_ui_rebuild_fonts();
    layout_init();
    if (!app.test)
        app.toolbar_variant = clamp(GetPrivateProfileIntW(L"Windows", L"Toolbar", 0, app.settings), 0, 2);
    R.optics = clamp(GetPrivateProfileIntW(L"Mode", L"Optics", 0, app.settings), 0, 2);
    change_model(NULL, 0, 1, 0);
    COPY(app.status, L"Ready");
    return true;
}
static void shutdown_app(void) {
    if (app.worker) {
        SDL_AtomicSet(&app.cancel, 1);
        SDL_WaitThread(app.worker, NULL);
    }
    ipc_close();
    link_close();
    close_dialogs();
    clear_images();
    recipe_free(&R);
    image_free(&app.clip);
    for (int i = 0; i < MAX_PASSES; i++)
        image_free(&app.incoming[i]);
    surface_free(&app.surface);
    surface_free(&app.toolbar_cache);
    layout_free();
    DeleteObject(app.font);
    DeleteObject(app.bold);
    DeleteObject(app.mono);
    DeleteObject(app.tool);
    DeleteObject(app.italic);
    DeleteObject(app.small);
    if (printer_mode)
        GlobalFree(printer_mode);
    if (printer_names)
        GlobalFree(printer_names);
    RemoveWindowSubclass(app.hwnd, main_proc, 1);
    SetMenu(app.hwnd, NULL);
    DestroyMenu(app.menu);
    if (app.texture)
        SDL_DestroyTexture(app.texture);
    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);
    SDL_Quit();
}
static void event_loop(void) {
    while (!app.quit) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                app.quit = true;
                break;
            }
            bool handled = false;
            if (msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST)
                for (Dialog *d = app.dialogs; d; d = d->next) {
                    if (d->hwnd == msg.hwnd || IsChild(d->hwnd, msg.hwnd)) {
                        bool global_key =
                            msg.wParam == VK_F5 || msg.wParam == VK_F12 ||
                            (msg.wParam == VK_ESCAPE && (app.job || app.auto_run || app.live)) ||
                            ((GetKeyState(VK_CONTROL) & 0x8000) && msg.wParam == 'S' && d->canvas);
                        if (msg.message == WM_KEYDOWN && global_key)
                            handled = keyboard(msg.wParam);
                        else if (msg.message == WM_KEYDOWN && msg.wParam == VK_F6 && d->canvas) {
                            View *v = &d->view;
                            v->active =
                                (v->active + image_count() + ((GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1)) %
                                max_i(1, image_count());
                            if (v->view)
                                v->view = v->active + 1;
                            InvalidateRect(d->canvas, NULL, FALSE);
                            handled = true;
                        } else
                            handled = IsDialogMessageW(d->hwnd, &msg);
                        break;
                    }
                }
            if (!handled) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        if (app.quit)
            break;
        ipc_poll();
        link_poll();
        if ((app.auto_run || app.live) && !app.job && SDL_GetTicks64() >= app.next_run)
            start_job(app.side, app.auto_run);
        if (app.dirty) {
            app.dirty = false;
            paint_main();
        }
        MsgWaitForMultipleObjectsEx(0, NULL, 50, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)show;
    (void)cmd;
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv)
        return 2;
    app.test = argc == 2 && !wcscmp(argv[1], L"--self-test");
    aoi_host_register_app();
    aoi_ui_register_host();
    aoi_io_register_host();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (!initialize(instance)) {
        LocalFree(argv);
        CoUninitialize();
        if (!app.test)
            MessageBoxW(NULL, L"Cannot initialize SDL2 or create the workspace.", L"AOI Inspection Studio",
                        MB_ICONERROR);
        return 2;
    }
    int result = 0;
    if (app.test) {
        LocalFree(argv);
        result = self_test();
    } else {
        Str files[MAX_PASSES + 1];
        int count = 0;
        for (int i = 1; i < argc; i++) {
            if (!wcscmp(argv[i], L"--ipc"))
                app.ipc = true;
            else if (!wcscmp(argv[i], L"--headless"))
                app.headless = app.ipc = true;
            else if (++count <= LEN(files))
                files[count - 1] = argv[i];
        }
        if (count > LEN(files))
            status(L"Too many input files.");
        else if (count) {
            Str ext = wcsrchr(files[0], L'.');
            if (count > 1 && is_recipe_ext(ext)) {
                if (import_files(files, 1, 0))
                    import_files(files + 1, count - 1, 0);
            } else if (count <= MAX_PASSES)
                import_files(files, count, 0);
            else
                status(L"Too many channel images.");
        }
        LocalFree(argv);
        if (app.ipc && !ipc_open()) {
            status(L"Cannot open IPC. Check for another engine instance.");
            result = 4;
        } else {
            if (!app.headless)
                SDL_ShowWindow(app.window);
            refresh();
            event_loop();
        }
    }
    shutdown_app();
    CoUninitialize();
    return result;
}
