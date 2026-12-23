#include "aoi.h"
#include "catalog.inc"
const Template *lookup(int id) {
    for (int i = 0; i < LEN(templates); i++)
        if (templates[i].id == id)
            return templates + i;
    return NULL;
}
int link_id(const Link *t, int page, int id) {
    for (; t->page; t++)
        if (t->page == page && t->id == id)
            return t->target;
    return 0;
}
void menu_refresh(void) {
    HMENU stack[4] = {CreateMenu()};
    for (const MenuItem *item = menu_items; item->level >= 0; item++) {
        HMENU m = stack[item->level];
        Str title = app.ko && *item->ko ? item->ko : item->en;
        if (!*title) {
            AppendMenuW(m, MF_SEPARATOR, 0, NULL);
            continue;
        }
        if (!item->id) {
            HMENU sub = CreatePopupMenu();
            stack[item->level + 1] = sub;
            AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, title);
        } else if (item->id == 57616) {
            HMENU sub = CreatePopupMenu();
            AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, title);
            for (int i = 0; i < 16; i++) {
                Path file;
                wchar_t key[24];
                fmt(key, L"File%d", i);
                GetPrivateProfileStringW(L"Recent", key, L"", file, LEN(file), app.settings);
                if (!*file)
                    break;
                AppendMenuW(sub, MF_STRING, 57616 + i, file);
            }
            if (!GetMenuItemCount(sub))
                AppendMenuW(sub, MF_GRAYED, 0, L"(Empty)");
        } else
            AppendMenuW(m, MF_STRING, item->id, title);
    }
    SetMenu(app.hwnd, stack[0]);
    if (app.menu)
        DestroyMenu(app.menu);
    app.menu = stack[0];
    DrawMenuBar(app.hwnd);
}
