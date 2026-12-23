#include "aoi.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wshadow"
#define CLAY_IMPLEMENTATION
#include "clay.h"
#pragma GCC diagnostic pop

static void *memory;
static void layout_error(Clay_ErrorData e) {
    SDL_Log("%.*s", e.errorText.length, e.errorText.chars);
}
void layout_init(void) {
    uint32_t bytes = Clay_MinMemorySize();
    memory = malloc(bytes);
    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(bytes, memory);
    Clay_Initialize(arena, (Clay_Dimensions){1280, 800}, (Clay_ErrorHandler){layout_error});
}
void layout_free(void) {
    free(memory);
}
static Box location(Clay_ElementId id) {
    Clay_BoundingBox b = Clay_GetElementData(id).boundingBox;
    int x = lroundf(b.x), y = lroundf(b.y);
    return (Box){x, y, (int)lroundf(b.x + b.width) - x, (int)lroundf(b.y + b.height) - y};
}
#define GROW CLAY_SIZING_GROW(0)
#define FIX(x) CLAY_SIZING_FIXED(x)
#define ROW(name, height) CLAY({.id = CLAY_ID(name), .layout = {.sizing = {GROW, FIX(height)}}})
#define BOX(name, width)                                                                                       \
    CLAY({.id = CLAY_ID(name), .layout = {.sizing = {FIX(width), GROW}}}) {}
#define GET(name) location(CLAY_ID(name))
void layout_build(Layout *l, int w, int h) {
    *l = (Layout){0};
    int dock = app.toolbar_mode == 2 ? clamp(w / 3, ui_px(344), ui_px(500)) : clamp(w / 4, ui_px(328), ui_px(440));
    int wrap = w < ui_px(1150) && app.toolbar_variant != 1;
    int bar = wrap ? ui_px(86) : ui_px(46);
    int status_h = ui_px(24);
    int coord_h = ui_px(27);
    int grid = app.hide_hist ? h - bar - ui_px(56) : clamp((h - bar - status_h) * 42 / 100, ui_px(110), dock * 88 / 100);
    int toolw = wrap ? clamp((w - ui_px(92)) / 20, ui_px(32), ui_px(44)) : clamp((w - ui_px(118)) / 33, ui_px(31), ui_px(44));
    Clay_SetLayoutDimensions((Clay_Dimensions){(float)w, (float)h});
    Clay_SetPointerState((Clay_Vector2){(float)app.mousex, (float)app.mousey}, app.pressed > 0);
    Clay_BeginLayout();
    CLAY({.id = CLAY_ID("studio"), .layout = {.sizing = {GROW, GROW}, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
        CLAY({.id = CLAY_ID("tools"),
              .layout = {.sizing = {GROW, FIX(bar)},
                         .layoutDirection = CLAY_TOP_TO_BOTTOM,
                         .padding = {3, 3, 3, 3},
                         .childGap = 2}}) {
            int i = 0;
            for (int row = 0; row <= wrap; row++) {
                CLAY({.id = CLAY_IDI("tb", row), .layout = {.sizing = {GROW, GROW}, .childGap = 1}}) {
                    for (; toolbar[i].id != -2; i++) {
                        if (wrap && !row && i && toolbar[i].id == -1)
                            break;
                        if ((app.toolbar_variant == 1 && i > 3) ||
                            (app.toolbar_variant == 2 && toolbar[i].id == 33010))
                            continue;
                        if (app.toolbar_variant == 2 && toolbar[i].id == 32929) {
                            CLAY({.id = CLAY_ID("extra_sep"), .layout = {.sizing = {FIX(ui_px(6)), GROW}}}) {}
                        }
                        int width = toolbar[i].id > 0 ? toolw : ui_px(6);
                        CLAY({.id = CLAY_IDI("cmd", i), .layout = {.sizing = {FIX(width), GROW}}}) {}
                    }
                }
            }
        }
        CLAY({.id = CLAY_ID("main"), .layout = {.sizing = {GROW, GROW}}}) {
            CLAY({.id = CLAY_ID("workspace"),
                  .layout = {.sizing = {GROW, GROW}, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
                CLAY({.id = CLAY_ID("coords"),
                      .layout = {.sizing = {GROW, FIX(coord_h)}, .padding = {4, 4, 3, 3}, .childGap = 4}}) {
                    BOX("readout", ui_px(330));
                    BOX("copy", ui_px(62));
                    BOX("paste", ui_px(62));
                    if (image_count() > 3) {
                        BOX("channels", ui_px(90));
                    }
                }
                CLAY({.id = CLAY_ID("images"), .layout = {.sizing = {GROW, GROW}}}) {
                    for (int i = 0; i < 3; i++)
                        CLAY({.id = CLAY_IDI("pass", i), .layout = {.sizing = {GROW, GROW}}}) {}
                }
            }
            CLAY({.id = CLAY_ID("dock"),
                  .layout = {.sizing = {FIX(dock), GROW},
                             .padding = CLAY_PADDING_ALL(3),
                             .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
                ROW("reject", ui_px(26)) {}
                CLAY({.id = CLAY_ID("grid"), .layout = {.sizing = {GROW, FIX(grid)}}}) {}
                if (!app.hide_hist) {
                    ROW("histhead", ui_px(48)) {}
                    CLAY({.id = CLAY_ID("hist"), .layout = {.sizing = {GROW, GROW}}}) {}
                    ROW("proflabel", ui_px(20)) {}
                    CLAY({.id = CLAY_ID("profile"), .layout = {.sizing = {GROW, GROW}}}) {}
                    ROW("params", ui_px(122)) {}
                }
            }
        }
        ROW("status", status_h) {
            CLAY({.layout = {.sizing = {GROW, GROW}}}) {}
            BOX("model", clamp(w / 4, ui_px(228), ui_px(380)));
            BOX("lang", ui_px(44));
            BOX("atlas", ui_px(96));
            BOX("num", ui_px(46));
        }
    }
    Clay_EndLayout();
    l->bar = GET("tools");
    for (int i = 0; toolbar[i].id != -2; i++) {
        if ((app.toolbar_variant == 1 && i > 3) || (app.toolbar_variant == 2 && toolbar[i].id == 33010))
            continue;
        l->tool[i] = location(CLAY_IDI("cmd", i));
    }
    if (app.toolbar_variant == 2)
        l->tool[49] = GET("extra_sep");
    if (image_count() > 3)
        l->group = GET("channels");
    l->coord = GET("readout");
    l->copy = GET("copy");
    l->paste = GET("paste");
    for (int i = 0; i < 3; i++)
        l->panes[i] = location(CLAY_IDI("pass", i));
    l->dock = GET("dock");
    l->reject = GET("reject");
    l->grid = GET("grid");
    l->page = (Box){w - ui_px(56), l->reject.y + ui_px(3), ui_px(48), ui_px(20)};
    if (!app.hide_hist) {
        l->hist = GET("hist");
        l->profile = GET("profile");
        l->params = GET("params");
        l->hist.x += 7;
        l->hist.w -= 14;
        l->profile.x += 7;
        l->profile.w -= 14;
        for (int i = 0; i < 5; i++)
            l->field[i] = (Box){l->params.x + l->params.w * (1 + i % 2) / 2 - ui_px(60),
                                l->params.y + ui_px(5) + i / 2 * ui_px(24), ui_px(52), ui_px(20)};
    }
    l->status = GET("status");
    l->lang = GET("lang");
    l->atlas = GET("atlas");
    l->model = GET("model");
}
