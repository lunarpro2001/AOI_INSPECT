#include "aoi.h"
#include <objbase.h>

// Only one background job owns incoming[] at a time. Collect the UI state
// before dispatch. The worker never touches an HWND or a dialog object.
static struct {
    HWND owner;
    int dialog, pass, side, reference;
    bool active_image, bright[5];
    int levels[5], mean;
} request;
static const int edits[2][5] = {{2274, 2275, 2276, 2277, 2278}, {2279, 2280, 1020, 1021, 1027}};

static void calibrate(const Image *im) {
    // Five lateral bands are an offline illumination measurement only.
    // Integer accumulators cover all pixels, including partial final bands.
    uint64_t sums[5] = {0}, counts[5] = {0};
    for (int y = 0; y < im->h; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        const u8 *row = im->data + (size_t)y * im->w;
        for (int k = 0; k < 5; k++) {
            int first = im->w * k / 5, end = im->w * (k + 1) / 5;
            unsigned sum = 0, n = 0;
            int threshold = request.bright[k] ? request.reference : 0;
            for (int x = first; x < end; x++) {
                if (row[x] >= threshold) {
                    sum += row[x];
                    n++;
                }
            }
            counts[k] += n;
            sums[k] += sum;
        }
    }
    for (int k = 0; k < 5; k++)
        request.levels[k] = counts[k] ? (int)((sums[k] + counts[k] / 2) / counts[k]) : 0;
    request.mean = (int)lround(im->mean);
}
static int preview_worker(void *unused) {
    (void)unused;
    int p = request.pass;
    const Image *im = app.img + p;
    if (!request.active_image) {
        HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        if (!load_pass(app.incoming + p, &R, request.side, p)) {
            fmt(app.error, L"Image unavailable for %ls-%d.", prefix[request.side], p);
        }
        if (SUCCEEDED(hr))
            CoUninitialize();
        im = app.incoming + p;
    }
    if (!*app.error && request.dialog == 296)
        calibrate(im);
    PostMessageW(app.hwnd, WM_DONE, 0, 0);
    return 0;
}
void preview_start(Dialog *d, int side, int pass) {
    if (app.job || side < 0 || side > 1 || (unsigned)pass >= MAX_PASSES)
        return;
    bool active_image = side == app.side && app.img[pass].data;
    if (!active_image && (!R.opened || pass >= R.passes)) {
        status(L"No matching pass in the current recipe.");
        return;
    }
    request.owner = d->hwnd;
    request.dialog = d->id;
    request.pass = pass;
    request.side = side;
    request.active_image = active_image;
    request.reference = side && R.gv[1] ? R.gv[1] : R.gv[0];
    if (d->id == 296)
        for (int k = 0; k < 5; k++)
            request.bright[k] = checked(d, (side ? 1028 : 1022) + k);
    app.job = 4;
    app.target = side;
    *app.error = 0;
    app.editing = -1;
    app.auto_run = app.live = false;
    SDL_AtomicSet(&app.cancel, 0);
    for (Dialog *dlg = app.dialogs; dlg; dlg = dlg->next)
        EnableWindow(dlg->hwnd, FALSE);
    status(L"%ls-%d   |   %ls   |   Esc to cancel", prefix[side], pass,
           d->id == 275 ? L"Loading preview" : L"Measuring illumination");
    app.worker = SDL_CreateThread(preview_worker, "AOI offline preview", NULL);
    if (!app.worker) {
        COPY(app.error, L"Cannot start the preview worker.");
        finish_job();
    }
}
void preview_finish(void) {
    Dialog *d = find_dialog(request.dialog);
    int p = request.pass, side = request.side;
    if (!d || d->hwnd != request.owner) {
        image_free(app.incoming + p);
        status(L"Preview closed.");
        return;
    }
    image_free(&d->cam);
    d->cam = app.incoming[p];
    app.incoming[p] = (Image){0};
    d->mode = side;
    d->layer = p;
    if (d->id == 296) {
        for (int k = 0; k < 5; k++)
            set_int(d, edits[side][k], request.levels[k]);
        set_int(d, 2287 + side, request.mean);
        status(L"%ls-%d  |  Mean %d GV  |  %d  %d  %d  %d  %d  |  Offline", prefix[side], p, request.mean,
               request.levels[0], request.levels[1], request.levels[2], request.levels[3], request.levels[4]);
        update_title();
        InvalidateRect(GetDlgItem(d->hwnd, 2281), NULL, TRUE);
    } else {
        status(L"%ls-%d  |  Preview loaded", prefix[side], p);
        InvalidateRect(d->hwnd, NULL, TRUE);
    }
}
void illumination_reset(Dialog *d, int side) {
    for (int k = 0; k < 5; k++) {
        int bright = (side ? 1028 : 1022) + k;
        CheckDlgButton(d->hwnd, bright, BST_UNCHECKED);
        set_number(&R, 296, bright, 0);
        set_int(d, edits[side][k], 128);
    }
    set_int(d, 2287 + side, 128);
    if (d->mode == side)
        image_free(&d->cam);
    InvalidateRect(GetDlgItem(d->hwnd, 2281), NULL, TRUE);
    status(L"%ls illumination settings reset.", side_names[side]);
    update_title();
}
