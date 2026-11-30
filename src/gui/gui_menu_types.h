#ifndef HHC_GUI_MENU_TYPES_H
#define HHC_GUI_MENU_TYPES_H

/**
 *  requirements for adding menu IDs:
 *      - menu ID enum entry.
 *      - gui_menus.c: write debug name in internal array.
 *      - gui_menus.c: add capabilities in internal array.
 *      - gui_menus.c: write menu level in internal array.
 */
typedef enum hhc_menu_id
{
    MENU_ID_NONE,
    MENU_ID_TITLE,
    MENU_ID_PAUSE,
    MENU_ID_WORLD_LOAD,
    MENU_ID_INVENTORY,
    MENU_ID_COUNT
} hhc_menu_id;

#endif /* HHC_GUI_MENU_TYPES_H */
