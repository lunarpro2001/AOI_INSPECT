#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <wchar.h>

#if defined(_WIN32)
#ifdef AOI_BUILD_CORE
#define AOI_CORE_API __declspec(dllexport)
#else
#define AOI_CORE_API __declspec(dllimport)
#endif
#else
#define AOI_CORE_API
#endif

#define LEN(x) ((int)(sizeof(x) / sizeof((x)[0])))
#define fmt(b, ...) swprintf((b), LEN(b), __VA_ARGS__)
#define PATH_CAP 1024
#define MAX_NG 8192
#define MAX_PASSES 12
// Preserve the original first nine banks. Later triplets live only in .studio.
static inline int bank_for(int side, int pass) {
    return 9 * (pass / 3) + 3 * side + pass % 3;
}
static inline int bank_side(int bank) {
    return (bank % 9) / 3;
}
static inline int bank_pass(int bank) {
    return 3 * (bank / 9) + bank % 3;
}
#define MAX_OBJECTS 90000
#define WM_REFRESH (WM_APP + 1)
#define WM_DONE (WM_APP + 2)
enum { ATLAS = 10000, PICKER, OPTICS, REPORT, ZOOM, PREVIEW, EXTENSIONS, STITCH };
typedef unsigned char u8;
typedef const wchar_t *Str;
typedef wchar_t Path[PATH_CAP];
typedef struct {
    int x, y, w, h;
} Box;
static inline int min_i(int a, int b) {
    return a < b ? a : b;
}
static inline int max_i(int a, int b) {
    return a > b ? a : b;
}
static inline int clamp(int a, int l, int h) {
    return a < l ? l : a > h ? h : a;
}
static inline bool inside(Box b, int x, int y) {
    return x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h;
}
static inline RECT rect(Box b) {
    return (RECT){b.x, b.y, b.x + b.w, b.y + b.h};
}
static inline Box bounds(int x0, int y0, int x1, int y1) {
    return (Box){min_i(x0, x1), min_i(y0, y1), abs(x1 - x0) + 1, abs(y1 - y0) + 1};
}
static inline void copystr(wchar_t *dst, int n, Str s) {
    if (n > 0) {
        wcsncpy(dst, s, n - 1);
        dst[n - 1] = 0;
    }
}
#define COPY(dst, s) copystr(dst, LEN(dst), s)
typedef struct {
    int level, id;
    Str en, ko;
} MenuItem;
typedef struct {
    int id;
    Str a, b, red, tip;
} Toolbar;
typedef struct {
    int page, id, target;
} Link;
typedef struct {
    int id;
    Str name;
} Tab;
typedef struct {
    Str name, row[3], unit[3];
    int show[100], hide[100], disable[100];
} Mode;
enum {
    CT_STATIC,
    CT_GROUPBOX,
    CT_EDIT,
    CT_CHECKBOX,
    CT_RADIO,
    CT_BUTTON,
    CT_COMBO,
    CT_LIST,
    CT_LISTVIEW,
    CT_SPIN,
    CT_OTHER,
    CT_TAB
};
typedef struct {
    int id, type, x, y, w, h;
    Str text;
} Control;
typedef struct {
    int id, w, h, start, n;
    Str name;
} Template;
AOI_CORE_API extern const MenuItem menu_items[];
AOI_CORE_API extern const Toolbar toolbar[];
AOI_CORE_API extern const Link subdialogs[], commands[];
AOI_CORE_API extern const Tab tabs[10];
AOI_CORE_API extern const Mode modes[20];
AOI_CORE_API extern const Control controls[];
AOI_CORE_API extern const Template templates[159];
AOI_CORE_API extern Str ko_defects[8], defect_names[14], side_names[3], prefix[3], demos[4], presets[6];
const Template *lookup(int id);
int link_id(const Link *t, int page, int id);
void menu_refresh(void);

typedef struct {
    int w, h;
    u8 *data, *small;
    HANDLE map;
    int hist[256];
    double mean;
    // Active inspection rectangle for a generated fixture. Never inferred
    // from the currently selected recipe or from the image dimensions.
    Box demo_area;
} Image;
typedef struct {
    int x0, x1, y;
} Span;
typedef struct {
    Box box;
    int bank, mode, layer, uid, span, nspan;
    size_t start, end;
    bool removed, selected, disabled, reversed, full_board;
    int arg[3], options;
    int edge_pt_off, edge_pt_cnt;
    u8 *reference; // sample grid for taught fiducials, owned by Masks
} Object;
typedef struct {
    u8 *raw;
    size_t length, countpos[9], tail[9];
    bool ati_format;
    Object *obj;
    int n, cap;
    Span *spans;
    int used, alloc;
    POINT *edge_pts;
    int edge_used, edge_alloc;
} Masks;
typedef struct {
    int page, id;
    wchar_t text[96];
} Value;
typedef struct {
    int machine, bot, optics, demo, passes, vw, vh;
    int sin[77], ipd[48], vsd[64], guide[24], unit[8], threads[20], dx[12], dy[12];
    int ipd_side[4][48];
    int ipset_side[4];
    int origin_side[3][4];
    int pitch_side[3][2];
    int unit_side[3][8];
    int gv[5], upper, lower, ipset, converted;
    int priority[14];
    bool opened, dirty, ati_format;
    int bin_ok_count;
    int bin_sizes[19];
    wchar_t name[160], image_name[160];
    Path source, images, save, last_write;
    Masks masks;
    Value *values;
    int count, capacity;
} Recipe;
typedef struct {
    int p, rank, block, area;
    Box box;
} Defect;
enum { REF_SIZE = 16, REF_N = REF_SIZE * REF_SIZE };
typedef struct {
    int dx, dy, hits, anchors;
    double confidence;
    // Rotation (degrees) and rigid map from reference pixels to live pixels.
    // For a pure translation use the integer dx, dy fast path.
    double degrees, cosine, sine, tx, ty;
} Alignment;
static inline void aligned_point(const Alignment *a, int x, int y, int *u, int *v) {
    if (!a->degrees) {
        *u = x + a->dx;
        *v = y + a->dy;
        return;
    }
    *u = (int)lround(a->cosine * x - a->sine * y + a->tx);
    *v = (int)lround(a->sine * x + a->cosine * y + a->ty);
}
static inline Box aligned_box(Box b, const Alignment *a) {
    if (!a->degrees) {
        b.x += a->dx;
        b.y += a->dy;
        return b;
    }
    int x0 = INT_MAX, y0 = INT_MAX, x1 = INT_MIN, y1 = INT_MIN;
    for (int corner = 0; corner < 4; corner++) {
        int x, y;
        aligned_point(a, b.x + ((corner & 1) ? b.w - 1 : 0), b.y + ((corner & 2) ? b.h - 1 : 0), &x, &y);
        x0 = min_i(x, x0);
        x1 = max_i(x, x1);
        y0 = min_i(y, y0);
        y1 = max_i(y, y1);
    }
    return (Box){x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}
enum { CODE_LENGTH = 256, MAX_CODES = 64 };
typedef struct {
    int pass;
    bool customer;
    Box box;
    wchar_t text[CODE_LENGTH];
} MatrixRead;
bool read_matrix(const Image *im, Box b, wchar_t out[CODE_LENGTH]);
void draw_demo_code(Image *im, int model, int side);
typedef struct {
    Defect items[MAX_NG];
    MatrixRead codes[MAX_CODES];
    int reads;
    Alignment alignment[MAX_PASSES];
    int n, blocks, ms, side;
    bool overflow, valid, has_checks;
    wchar_t error[200];
} Results;
typedef struct {
    int active, mx, my, gv, ox, oy, drag, sx, sy, px, py, modifying;
    double zoom;
    double pzoom[MAX_PASSES];
    int pox[MAX_PASSES], poy[MAX_PASSES];
    Box roi;
    int roi_pass, view;
} View;
static inline double view_pzoom(const View *v, int p) {
    if (p >= 0 && p < MAX_PASSES && v->pzoom[p] > 0.1)
        return v->pzoom[p];
    return v->zoom > 0.1 ? v->zoom : 1.0;
}
static inline int view_pox(const View *v, int p) {
    if (p >= 0 && p < MAX_PASSES && v->pzoom[p] > 0.1)
        return v->pox[p];
    return v->ox;
}
static inline int view_poy(const View *v, int p) {
    if (p >= 0 && p < MAX_PASSES && v->pzoom[p] > 0.1)
        return v->poy[p];
    return v->oy;
}
static inline void view_set_pane(View *v, int p, double z, int ox, int oy) {
    if (z < 0.5)
        z = 0.5;
    if (z > 64.0)
        z = 64.0;
    if (p >= 0 && p < MAX_PASSES) {
        v->pzoom[p] = z;
        v->pox[p] = ox;
        v->poy[p] = oy;
    }
    if (p == v->active || p < 0) {
        v->zoom = z;
        v->ox = ox;
        v->oy = oy;
    }
}
static inline void view_sync_active(View *v) {
    int p = v->active;
    if (p >= 0 && p < MAX_PASSES && v->pzoom[p] > 0.1) {
        v->zoom = v->pzoom[p];
        v->ox = v->pox[p];
        v->oy = v->poy[p];
    } else if (v->zoom < 0.1) {
        v->zoom = 1.0;
    }
}
static inline void view_reset(View *v) {
    v->zoom = 1.0;
    v->ox = v->oy = 0;
    for (int i = 0; i < MAX_PASSES; i++) {
        v->pzoom[i] = 1.0;
        v->pox[i] = 0;
        v->poy[i] = 0;
    }
}
typedef struct {
    Box bar, tool[50], coord, copy, paste, group, panes[3], dock, reject, grid, hist, profile, params, field[5],
        page, status, lang, atlas, model;
} Layout;
typedef struct {
    HDC dc;
    HBITMAP bitmap, old;
    void *bits;
    int w, h;
} Surface;
typedef struct Dialog {
    HWND hwnd, canvas, tab;
    HFONT font;
    int id, page, command, w, h, mode, layer, action, scroll, total;
    bool init, all;
    Box panes[3];
    View view;
    int removed[512], replacements[512], nremoved;
    Image cam;
    int ip_pair;
    int ip_work[48];
    double ip_ncc;
    int side;
    int dpi;
    double scale;
    struct Dialog *next;
} Dialog;
typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    HWND hwnd;
    HMENU menu;
    HINSTANCE instance;
    HFONT font, bold, mono, italic, small, tool;
    Surface surface, toolbar_cache;
    Layout layout;
    Path root, work, sandbox, settings, ati_root;
    wchar_t status[512], history[32000], tcp_log[16000], role[32];
    Recipe recipe;
    Image img[MAX_PASSES], clip;
    View view;
    Results results;
    Dialog *dialogs;
    int side, review_passes, rv_page, selected, hover, pressed, editing, edit_num, station, bot, preset,
        toolbar_mode, toolbar_variant, dpi, pending_pass;
    double ui_scale;
    int mousex, mousey;
    bool test, quit, dirty, loaded, ko, hide_hist, gray, edges, auto_run, live, edit_first, clip_view,
        show_mask;
    View copied;
    Uint64 next_run, hover_start;
    SDL_Thread *worker;
    SDL_atomic_t cancel;
    int job, target;
    struct {
        int channel, op, dy, progress;
        double parameter;
    } transform;
    bool ipc, headless;
    uint32_t frame_seq, insp_seq;
    Image incoming[MAX_PASSES];
    Results pending;
    wchar_t error[256];
} App;
typedef struct AoiHost {
    void (*refresh)(void);
    void (*command)(int id);
    bool (*pick_file)(HWND owner, Path path, bool save, Str filter, Str ext, Str dir);
    void (*update_title)(void);
    void (*invalidate_results)(void);
    void (*inspection_changed)(void);
    void (*clear_images)(void);
    void (*start_job)(int side, int inspect);
    void (*start_transform)(int op, double parameter, int dy);
    void (*finish_job)(void);
    bool (*confirm_change)(void);
    bool (*change_model)(Str file, int demo, int station, int bot);
    void (*close_model)(void);
    bool (*import_files)(Str const *paths, int count, int first);
    void (*ui_rebuild_fonts)(void);
    void (*set_after_load)(int cmd);
    void (*open_for_side)(int target_cmd, int side, int pass);

    void (*dialog_refresh)(void);
    Dialog *(*open_dialog)(int id, int cmd);
    Dialog *(*find_dialog)(int id);
    void (*close_dialogs)(void);
    void (*paint_main)(void);
    void (*focus_defect)(int index);
    void (*surface_init)(Surface *s, int w, int h);
    void (*surface_free)(Surface *s);
    HWND (*widget)(Dialog *d, Str cls, int id, Str text, DWORD style, int x, int y, int w, int h);
    int (*field_int)(Dialog *d, int id);
    void (*set_int)(Dialog *d, int id, int n);
    bool (*checked)(Dialog *d, int id);
    void (*radio)(Dialog *d, int id);
    bool (*canvas_input)(Dialog *d, UINT msg, int x, int y, int delta);
    void (*pointer_event)(UINT msg, int x, int y, int delta);

    void (*link_open)(void);
    void (*link_close)(void);
    void (*link_poll)(void);
    bool (*link_send)(int id);
    bool (*ipc_open)(void);
    void (*ipc_close)(void);
    void (*ipc_poll)(void);
    bool (*engine_bridge_ping)(wchar_t *out_title, int cap);
    bool (*engine_bridge_run_parity)(const Recipe *r, int side, int *out_defects, wchar_t *out_msg, int cap);
    bool (*serial_fields)(Dialog *d, bool save);
    void (*serial_send)(Str port, Str text, int delay);
} AoiHost;
AOI_CORE_API App *aoi_app_ptr(void);
AOI_CORE_API AoiHost *aoi_host_ptr(void);
AOI_CORE_API int aoi_window_dpi(HWND hwnd);
AOI_CORE_API double aoi_calc_scale(HWND hwnd, int client_w, int client_h);
AOI_CORE_API double aoi_dialog_scale(HWND hwnd);
AOI_CORE_API int ui_px(int px);
#ifndef AOI_DEFINE_APP
#define app (*aoi_app_ptr())
#endif
#define R (app.recipe)
#define V (app.view)

void aoi_ui_register_host(void);
void aoi_io_register_host(void);
void aoi_set_after_load(int cmd);
void aoi_open_for_side(int target_cmd, int side, int pass);
void geometry_side(Recipe *r, int side);
void ui_rebuild_fonts(void);
void status(Str format, ...);
void refresh(void);
void command(int id);
bool pick_file(HWND owner, Path path, bool save, Str filter, Str ext, Str dir);
void update_title(void);
void invalidate_results(void);
void inspection_changed(void);
static inline int image_count(void) {
    App *a = aoi_app_ptr();
    return a->review_passes ? a->review_passes : a->recipe.passes;
}
void clear_images(void);
void start_job(int side, int inspect);
void start_transform(int op, double parameter, int dy);
void finish_job(void);
bool confirm_change(void);
bool change_model(Str file, int demo, int station, int bot);
void close_model(void);
void apply_preset(int idx, bool save);
void path_join(Path out, Str base, Str file);
void parent(Path path);
bool mkdirs(Str path);
bool exists(Str name);
bool write_bytes(Str path, const void *data, size_t n);
u8 *read_bytes(Str path, size_t *n, size_t limit);
bool recipe_load(Recipe *r, Str path, int demo, int machine, int bot, int optics);
void recipe_free(Recipe *r);
bool recipe_save(Recipe *r, Str newname, int section);
bool save_vs(const Recipe *r);
void geometry(Recipe *r);
Str validate(const Recipe *r, int side);
Str value(const Recipe *r, int page, int id, Str fallback);
int number(const Recipe *r, int page, int id, int fallback);
void set_value(Recipe *r, int page, int id, Str s);
void set_number(Recipe *r, int page, int id, int n);
bool config_io(Recipe *r, Str path, bool save, int section);
void add_recent(Str path);
void trigger_defaults(Recipe *r);
bool extension_io(Recipe *r, Str stem, bool save, int only);
void extension_page(Dialog *d);
bool extension_apply(Dialog *d);
bool add_span(Masks *m, Object *o, Span span);
bool mask_load(Masks *m, Str path, int vh);
bool mask_save(Masks *m, Str path, int vh);
void mask_free(Masks *m);
int mask_add(Masks *m, int bank, int mode, int layer, Box b, const int *args);
int mask_bitmap(Masks *m, int bank, int layer, Box roi, const Image *im, int threshold);
int mask_remap(Masks *m, int source, Box dest, int layer, const int *args);
bool mask_hit(const Masks *m, const Object *o, int x, int y);
bool image_make(Image *im, int w, int h);
void image_free(Image *im);
void image_stats(Image *im);
void row_stats(const Image *im, int y, double avg[4]);
bool image_load(Image *im, Str file);
bool image_save(const Image *im, Box b, Str file);
bool save_surface(Surface *s, Str path);
bool load_pass(Image *im, const Recipe *r, int side, int p);
bool image_load_slices(Image *im, Str base);
bool image_load_slices_oriented(Image *im, Str base, bool flip_bottom_up);
bool is_recipe_ext(Str ext);
int avd_layer_to_ctl(int layer_id);
int ctl_to_avd_layer(int ctl_id);
bool engine_bridge_ping(wchar_t *out_title, int cap);
bool engine_bridge_run_parity(const Recipe *r, int side, int *out_defects, wchar_t *out_msg, int cap);
bool import_files(Str const *paths, int count, int first);
bool image_crop(Image *dst, const Image *src, Box b);
bool image_op(Image *im, int op, double param, int y);
bool transform_image(const Image *im, Image *dest, int op, double param, int y);
bool image_series(const Recipe *r, Image *images, int side, Str dst);
double seam_search(const Image *a, const Image *b, int *dx, int *dy, int radius);
bool stitched_image(const Recipe *r, const Image *images, Image *dst, int div, bool equalize);
void stitch_init(Dialog *d);
void stitch_action(Dialog *d, int id);
void stitch_draw(Dialog *d, HDC dc);
int sample(const Image *im, int x, int y);
enum { REGION_CONFIGURED = 1, REGION_DARK = 2, REGION_BRIGHT = 4, REGION_ABSENT = 8, REGION_DIMENSION = 16 };
bool teach_reference(Object *o, const Image *im);
bool measure_slot(const Recipe *r, const Image *im, int side, Box b, int *width, int *height);
void inspect_region(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b, int ref);
int column_at(const Recipe *r, int bank, int x, int y, const Alignment *a);
bool align_pass(const Recipe *r, const Image *im, int bank, Alignment *align);
void inspect_features(const Recipe *r, const Image *im, int p, Results *out);
void record_defect(const Recipe *r, Results *out, int p, Box b, int area, int rank);
void inspect(const Recipe *r, Image *img, int side, Results *out);
bool report_io(Str file, bool save);
bool archive_io(Str file, bool save);
bool measure_edges(const Image *im, Box *edge);
void layout_init(void);
void layout_free(void);
void layout_build(Layout *l, int w, int h);
void surface_init(Surface *s, int w, int h);
void surface_free(Surface *s);
void paint_main(void);
void draw_panes(HDC dc, Box panes[3], View *v, Dialog *d);
void preview_start(Dialog *d, int side, int pass);
void preview_finish(void);
void illumination_reset(Dialog *d, int side);
void viewer_init(Dialog *d);
void viewer_draw(Dialog *d, HDC dc);
void viewer_click(Dialog *d, int id, int code);
bool viewer_input(Dialog *d, UINT msg, WPARAM wp, LPARAM lp);
typedef struct {
    int dark, high, minimum[2];
} Limits;
bool layer_enabled(const Recipe *r, int side, int layer);
Limits thresholds(const Recipe *r, int side, int layer, bool demo);
int tolerance_default(int page, int id);
void tolerance_units(Dialog *d, int toggle);
void draw_image(HDC dc, Box dest, const Image *im, Box src);
void fill(HDC dc, Box b, COLORREF color);
void frame(HDC dc, Box b, COLORREF color);
void label(HDC dc, Box b, Str text, COLORREF color, HFONT font, int align);
void line(HDC dc, int x, int y, int x1, int y1, COLORREF color);
void pointer_event(UINT msg, int x, int y, int delta);
bool canvas_input(Dialog *d, UINT msg, int x, int y, int delta);
void focus_defect(int index);
Dialog *find_dialog(int id);
Dialog *open_dialog(int id, int cmd);
void close_dialogs(void);
void dialog_refresh(void);
HWND widget(Dialog *d, Str cls, int id, Str text, DWORD style, int x, int y, int w, int h);
int field_int(Dialog *d, int id);
void set_int(Dialog *d, int id, int n);
bool checked(Dialog *d, int id);
void radio(Dialog *d, int id);
void paint_editor_init(Dialog *d);
void paint_editor_action(Dialog *d, int id);
void table_init(Dialog *d);
bool table_click(Dialog *d, int id, int code);
bool cam_apply(Dialog *teach);
bool cam_match(Dialog *teach, Str path, Str image, bool flip);
bool cam_save_correction(Dialog *teach, Str file);
void teach_init(Dialog *d);
void teach_panel(Dialog *d);
void teach_action_mode(Dialog *d, int action);
void teach_pick(Dialog *d, const Object *o);
void teach_probe(Dialog *d, int pass, int x, int y);
bool teach_visible(const Dialog *d, const Object *o, bool display_all);
bool teach_click(Dialog *d, int id, int code);
void teach_draw(Dialog *d, HDC dc);
void draw_markers(HDC dc, Dialog *d, int pass, Box pane, double scale);
void teach_status(Dialog *d);
void teach_select(Dialog *d, int id);
void commit_roi(Dialog *d);
bool ipc_open(void);
void ipc_close(void);
void ipc_poll(void);
void link_open(void);
void link_close(void);
void link_poll(void);
bool link_send(int id);
bool serial_fields(Dialog *d, bool save);
void serial_send(Str port, Str text, int delay);
void ip_init(Dialog *d);
bool ip_click(Dialog *d, int id, int code);
bool ip_canvas_input(Dialog *d, UINT msg, int x, int y, int delta);
void ip_draw_panes(HDC dc, Dialog *d);
void ip_draw_loupe(Dialog *d, DRAWITEMSTRUCT *di);
void ip_resize(Dialog *d);
bool ip_apply(Dialog *d);
double ip_refine(Dialog *d);
bool ip_set_point(Dialog *d, int which, int lx, int iy);
void ip_sync_fields(Dialog *d);
int edit_flag_ext(int id);
int self_test(void);
