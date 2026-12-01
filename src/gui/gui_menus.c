#include "deps/fossil/common/limits.h"

#include "deps/fossil/assets/assets.h"
#include "deps/fossil/engine/engine.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/ui/ui.h"

#include "../settings/settings.h"

#include "../h/main.h"
#include "../h/assets.h"
#include "../h/config_internal.h"

#include "gui.h"
#include "gui_callbacks.h"
#include "gui_menus.h"

#include <stdio.h>
#include <string.h>

#define GUI_MENU_STACK_CAP 16
#define GUI_MENU_STACK_LAST ((GUI_MENU_STACK_CAP) - 1)

#define MENU_TITLE_BUTTON_ROW_COUNT 3
#define MENU_PAUSE_BUTTON_ROW_COUNT 3

enum ui_element_menu_container_index
{
    UI_ELEMENT_MENU_CONTAINER_TITLE,
    UI_ELEMENT_MENU_CONTAINER_PAUSE,
    UI_ELEMENT_MENU_CONTAINER_COUNT
};

enum ui_element_menu_button_index
{
    UI_ELEMENT_MENU_BUTTON_TITLE_SINGLEPLAYER,
    UI_ELEMENT_MENU_BUTTON_TITLE_MULTIPLAYER,
    UI_ELEMENT_MENU_BUTTON_TITLE_SETTINGS,
    UI_ELEMENT_MENU_BUTTON_TITLE_QUIT,
    UI_ELEMENT_MENU_BUTTON_PAUSE_RESUME,
    UI_ELEMENT_MENU_BUTTON_PAUSE_SETTINGS,
    UI_ELEMENT_MENU_BUTTON_PAUSE_QUIT_TO_TITLE,
    UI_ELEMENT_MENU_BUTTON_COUNT
}; /* ui_element_menu_button_index */

/* ---- section: declarations ----------------------------------------------- */

/**
 *  @internal
 */
static str str_menu_id_name_internal[MENU_ID_COUNT][FSL_ID_CAP] =
{
    "none",
    "title",
    "pause",
    "world load",
    "inventory"
};

static str str_button_text_internal[UI_ELEMENT_MENU_BUTTON_COUNT][FSL_ID_CAP] =
{
    "Singleplayer\r",
    "Multiplayer\r",
    "Settings\r",
    "Quit\r",
    "Resume\r",
    "Settings\r",
    "Quit to Title Screen\r"
};

/**
 *  @brief define capabilities of every menu.
 *
 *  @internal
 */
static u32 gui_menu_capability_def_internal[MENU_ID_COUNT] =
{
    /* none */
    FLAG_MENU_USE_PLAYER_CAMERA,

    /* title */
    FLAG_MENU_USE_CURSOR |
        FLAG_MENU_CAN_PAUSE,

    /* pause */
    FLAG_MENU_USE_CURSOR |
        FLAG_MENU_CAN_PAUSE,

    /* world_load */
    FLAG_MENU_CAN_PAUSE,

    /* inventory */
    FLAG_MENU_USE_CURSOR |
        FLAG_MENU_CAN_PAUSE
};

static u32 gui_menu_level_def_internal[MENU_ID_COUNT] = {0};

/**
 *  @brief stack of opened menus.
 *
 *  @internal
 */
static struct /* menu_stack_internal */
{
    i32 i;  /* stack cursor */

    /**
     *  index 0 is always @ref MENU_ID_NONE, opened menus start on index 1.
     */
    hhc_menu_id buf[GUI_MENU_STACK_CAP];
} menu_stack_internal = {0};

static struct /* menu_core_internal */
{
    struct /* request */
    {
        b8 menu_open;
        hhc_menu_id menu_open_id;
    } request;

} menu_core_internal = {0};

static fsl_ui_element_container ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_COUNT] = {0};
static fsl_ui_element_button ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_COUNT] = {0};
static fsl_ui_element_rectangle ui_element_rectangle_menu_dim = {0};

static v2i32 menu_button_size = {256, 32};
static i32 menu_button_spacing = 4;
static f32 menu_button_font_size = 12.0f;

/* ---- section: signatures ------------------------------------------------- */

static void gui_menu_stack_push_internal(hhc_menu_id menu_id);
static void gui_menu_stack_pop_internal(void);

static void ui_button_click_func_menu_title_singleplayer(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_title_multiplayer(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_title_settings(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_title_quit(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_pause_resume(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_pause_settings(fsl_ui_event event, void *data);
static void ui_button_click_func_menu_pause_quit_to_title(fsl_ui_event event, void *data);

/* ---- section: implementation --------------------------------------------- */

void gui_menus_init(void)
{
    /* container menu title buttons */
    fsl_ui_element_type_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            FSL_UI_ELEMENT_TYPE_CONTAINER);
    fsl_ui_element_position_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            render->size.x / 2, render->size.y / 2, 0, 0, 0, 0);
    fsl_ui_element_size_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            0, 0, menu_button_size.x, menu_button_size.y * MENU_TITLE_BUTTON_ROW_COUNT);
    fsl_ui_element_alignment_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            0, 0);
    fsl_ui_element_scale_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_bake(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE]);

    /* container menu pause buttons */
    fsl_ui_element_type_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            FSL_UI_ELEMENT_TYPE_CONTAINER);
    fsl_ui_element_position_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            render->size.x / 2, render->size.y / 2, 0, 0, 0, 0);
    fsl_ui_element_size_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            0, 0, menu_button_size.x, menu_button_size.y * MENU_PAUSE_BUTTON_ROW_COUNT);
    fsl_ui_element_alignment_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            0, 0);
    fsl_ui_element_scale_set(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_bake(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE]);

    /* menu title buttons */
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SINGLEPLAYER],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            ui_button_click_func_menu_title_singleplayer);
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_MULTIPLAYER],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            ui_button_click_func_menu_title_multiplayer);
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SETTINGS],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            ui_button_click_func_menu_title_settings);
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_QUIT],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE],
            ui_button_click_func_menu_title_quit);

    /* menu pause buttons */
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_RESUME],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            ui_button_click_func_menu_pause_resume);
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_SETTINGS],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            ui_button_click_func_menu_pause_settings);
    ui_button_init(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_QUIT_TO_TITLE],
            &ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE],
            ui_button_click_func_menu_pause_quit_to_title);

    /* menu dim rectangle */
    fsl_ui_element_type_set(&ui_element_rectangle_menu_dim,
            FSL_UI_ELEMENT_TYPE_RECTANGLE);
    fsl_ui_element_size_set(&ui_element_rectangle_menu_dim,
            render->size.x, render->size.y, 0, 0);
    fsl_ui_element_tint_rgba_set(&ui_element_rectangle_menu_dim, 0.0f, 0.0f, 0.0f, 0.3f);
    fsl_ui_element_bake(&ui_element_rectangle_menu_dim);

    /* ---- setup menu levels ----------------------------------------------- */

    gui_menu_level_def_internal[MENU_ID_NONE] = 0;
    gui_menu_level_def_internal[MENU_ID_TITLE] = 1;
    gui_menu_level_def_internal[MENU_ID_PAUSE] = 1;
    gui_menu_level_def_internal[MENU_ID_WORLD_LOAD] = 1;
    gui_menu_level_def_internal[MENU_ID_INVENTORY] = 1;

    gui_menu_title_update();
    gui_menu_pause_update();
    gui_menus_bake();
    gui_request_menu_open(MENU_ID_TITLE);
}

void gui_menus_bake(void)
{
    u32 i = 0;

    for (i = 0; i < UI_ELEMENT_MENU_CONTAINER_COUNT; ++i)
    {
        fsl_ui_element_position_set(&ui_element_container_menu[i],
                render->size.x / 2, render->size.y / 2, 0, 0, 0, 0);
        fsl_ui_element_scale_set(&ui_element_container_menu[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_container_menu[i]);
    }

    for (i = 0; i < UI_ELEMENT_MENU_BUTTON_COUNT; ++i)
    {
        fsl_ui_element_scale_set(&ui_element_button_menu[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_button_menu[i]);
    }

    fsl_ui_element_size_set(&ui_element_rectangle_menu_dim,
            render->size.x, render->size.y, 0, 0);
    fsl_ui_element_bake(&ui_element_rectangle_menu_dim);
}

void ui_button_init_func(fsl_ui_element *element, fsl_ui_element *parent,
        fsl_ui_event_func click_func)
{
    fsl_texture *texture = fsl_mem_handle_get(hhc_texture_buf);

    fsl_ui_element_type_set(element, FSL_UI_ELEMENT_TYPE_BUTTON);
    fsl_ui_element_texture_set(element, &texture[TEXTURE_BUTTON]);
    fsl_ui_element_uv_set(element, 0, 0,
            texture[TEXTURE_BUTTON].size.x,
            texture[TEXTURE_BUTTON].size.y);
    fsl_ui_element_scale_set(element, settings.gui_scale, settings.gui_scale);
    fsl_ui_element_corner_size_set(element, 8);
    fsl_ui_element_callback_set(element, FSL_UI_EVENT_TYPE_ENTER, ui_button_enter_func, NULL);
    fsl_ui_element_callback_set(element, FSL_UI_EVENT_TYPE_LEAVE, ui_button_leave_func, NULL);
    fsl_ui_element_callback_set(element, FSL_UI_EVENT_TYPE_CLICK, click_func, NULL);
    fsl_ui_element_callback_set(element, FSL_UI_EVENT_TYPE_HOLD, ui_button_hold_func, NULL);
    fsl_ui_element_callback_set(element, FSL_UI_EVENT_TYPE_RELEASE, ui_button_release_func, NULL);

    if (parent)
        fsl_ui_element_attach(parent, element);

    fsl_ui_element_bake(element);
}

void ui_button_update_func(fsl_ui_element *element, i32 pos_x, i32 pos_y,
        i32 size_x, i32 size_y, i32 align_x, i32 align_y)
{
    fsl_ui_element_position_set(element, 0, 0, 0, 0, pos_x, pos_y);
    fsl_ui_element_size_set(element, 0, 0, size_x, size_y);
    fsl_ui_element_alignment_set(element, align_x, align_y);
}

void gui_menu_title_update(void)
{
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SINGLEPLAYER],
            0, 0,
            menu_button_size.x,
            menu_button_size.y,
            -1, -1);
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_MULTIPLAYER],
            0, menu_button_spacing,
            menu_button_size.x,
            menu_button_size.y,
            -1, -3);
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SETTINGS],
            0, menu_button_spacing * 2,
            menu_button_size.x / 2 - menu_button_spacing / 2,
            menu_button_size.y,
            -1, -5);
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_QUIT],
            menu_button_spacing, menu_button_spacing * 2,
            menu_button_size.x / 2 - menu_button_spacing / 2,
            menu_button_size.y,
            -3, -5);
}

void gui_menu_pause_update(void)
{
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_RESUME],
            0, 0,
            menu_button_size.x,
            menu_button_size.y,
            -1, -1);
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_SETTINGS],
            0, menu_button_spacing,
            menu_button_size.x,
            menu_button_size.y,
            -1, -3);
    ui_button_update(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_QUIT_TO_TITLE],
            0, menu_button_spacing * 2,
            menu_button_size.x,
            menu_button_size.y,
            -1, -5);
}

void gui_menu_title_draw(void)
{
    fsl_ui_quad *quad = NULL;
    u32 i = 0;

    gui_menu_title_update();
    fsl_ui_element_draw(&ui_element_rectangle_menu_dim);
    fsl_ui_element_draw(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_TITLE]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SINGLEPLAYER]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_MULTIPLAYER]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_SETTINGS]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_TITLE_QUIT]);

    fsl_text_start(hhc_font_buf[FONT_MONO_BOLD],
            menu_button_font_size * settings.gui_scale, 0, FALSE);

    for (i = 0; i < 4; ++i)
    {
        quad = &ui_element_button_menu[i].header.transform.baked;
        fsl_text_push(str_button_text_internal[i],
                quad->pos.x + quad->size.x / 2.0f,
                quad->pos.y + quad->size.y / 2.0f,
                FSL_TEXT_ALIGN_CENTER, FSL_TEXT_ALIGN_CENTER, 0,
                ui_element_button_menu[i].header.event.hover ?
                UI_TINT_TEXT_BUTTON_HOVER : UI_TINT_TEXT_BUTTON_DEFAULT);
        fsl_text_render(TRUE, UI_TINT_TEXT_BUTTON_SHADOW);
    }

    fsl_ui_stop();
}

void gui_menu_pause_draw(void)
{
    fsl_ui_quad *quad = NULL;
    u32 i = 0;

    gui_menu_pause_update();
    fsl_ui_element_draw(&ui_element_rectangle_menu_dim);
    fsl_ui_element_draw(&ui_element_container_menu[UI_ELEMENT_MENU_CONTAINER_PAUSE]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_RESUME]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_SETTINGS]);
    fsl_ui_element_draw(&ui_element_button_menu[UI_ELEMENT_MENU_BUTTON_PAUSE_QUIT_TO_TITLE]);

    fsl_text_start(hhc_font_buf[FONT_MONO_BOLD],
            menu_button_font_size * settings.gui_scale, 0, FALSE);

    for (i = 4; i < 7; ++i)
    {
        quad = &ui_element_button_menu[i].header.transform.baked;
        fsl_text_push(str_button_text_internal[i],
                quad->pos.x + quad->size.x / 2.0f,
                quad->pos.y + quad->size.y / 2.0f,
                FSL_TEXT_ALIGN_CENTER, FSL_TEXT_ALIGN_CENTER, 0,
                ui_element_button_menu[i].header.event.hover ?
                UI_TINT_TEXT_BUTTON_HOVER : UI_TINT_TEXT_BUTTON_DEFAULT);
        fsl_text_render(TRUE, UI_TINT_TEXT_BUTTON_SHADOW);
    }

    fsl_ui_stop();
}

/* ---- section: implementation: menu state --------------------------------- */

void gui_cursor_enable(void)
{
    i32 input_mode = glfwGetInputMode(render->window, GLFW_CURSOR);

    glfwSetInputMode(render->window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    if (input_mode != GLFW_CURSOR_NORMAL)
        gui_cursor_center();
}

void gui_cursor_disable(void)
{
    if (!gui_menu_id_get() && !core.flag.super_debug)
    {
        gui_cursor_center();
        glfwSetInputMode(render->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
}

void gui_cursor_center(void)
{
    glfwSetCursorPos(render->window, render->size.x / 2.0f, render->size.y / 2.0f);
    fsl_request_mouse_delta_skip();
}

hhc_menu_id gui_menu_id_get(void)
{
    return menu_stack_internal.buf[menu_stack_internal.i];
}

void gui_request_menu_back(void)
{
    core.request.menu_back = TRUE;
}

void gui_menu_back_request_respond(void)
{
    if (!core.request.menu_back)
        return;

    core.request.menu_back = FALSE;
    gui_request_menu_open(MENU_ID_NONE);
}

static void gui_menu_stack_push_internal(hhc_menu_id menu_id)
{
    menu_stack_internal.i = gui_menu_level_def_internal[menu_id];
    menu_stack_internal.buf[menu_stack_internal.i] = menu_id;
}

static void gui_menu_stack_pop_internal(void)
{
    if (menu_stack_internal.i <= 0)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY,
                0,
                "Failed to Pop Menu Stack, Buffer `menu_stack_internal.buf` Empty\n");
        menu_stack_internal.i = 0;
        return;
    }

    if (menu_stack_internal.i >= GUI_MENU_STACK_LAST)
        menu_stack_internal.i = GUI_MENU_STACK_LAST;

    --menu_stack_internal.i;
}

void gui_request_menu_open(hhc_menu_id menu_index)
{
    if (menu_index < MENU_ID_NONE || menu_index >= MENU_ID_COUNT)
    {
        LOGERROR(FSL_ERR_OUT_OF_BOUNDS,
                0,
                fsl_logger_stringf("Failed to Send 'Menu Open' Request for Menu '%u', Index Out of Bounds\n", menu_index));
        return;
    }

    menu_core_internal.request.menu_open = TRUE;
    menu_core_internal.request.menu_open_id = menu_index;
}

void gui_menu_open_request_respond(void)
{
    b8 use_cursor = FALSE;
    b8 menu_is_open = menu_stack_internal.i ? TRUE : FALSE;
    b8 menu_main = FALSE;
    hhc_menu_id menu_id = menu_core_internal.request.menu_open_id;
    hhc_menu_id menu_curr = menu_stack_internal.buf[menu_stack_internal.i];

    if (!menu_core_internal.request.menu_open)
        return;

    menu_core_internal.request.menu_open = FALSE;
    menu_core_internal.request.menu_open_id = MENU_ID_NONE;

    if (menu_curr == MENU_ID_TITLE ||
            menu_curr == MENU_ID_PAUSE ||
            menu_curr == MENU_ID_WORLD_LOAD)
        menu_main = TRUE;

    switch (menu_id)
    {
        case MENU_ID_NONE:
            if (menu_is_open)
            {
                gui_menu_stack_pop_internal();
                if (menu_stack_internal.i == 0)
                    core.flag.paused = FALSE;
            }
            break;

        case MENU_ID_TITLE:
            gui_menu_stack_push_internal(menu_id);
            core.flag.paused = TRUE;
            core.flag.world_loaded = FALSE;
            use_cursor = TRUE;
            break;

        case MENU_ID_PAUSE:
            if (core.flag.world_loaded)
            {
                if (menu_is_open)
                {
                    gui_menu_stack_pop_internal();
                    if (menu_stack_internal.i == 0)
                        core.flag.paused = FALSE;
                }
                else
                {
                    gui_menu_stack_push_internal(menu_id);
                    core.flag.paused = TRUE;
                    use_cursor = TRUE;
                }
            }
            break;

        case MENU_ID_WORLD_LOAD:
            gui_menu_stack_push_internal(menu_id);
            core.request.world_load = TRUE;
            break;

        case MENU_ID_INVENTORY:
            if (menu_is_open)
            {
                if (!menu_main)
                    gui_menu_stack_pop_internal();
            }
            else
            {
                gui_menu_stack_push_internal(menu_id);
                use_cursor = TRUE;
            }
            break;

        default:
            break;
    }

    if (use_cursor)
        gui_cursor_enable();
    else
        gui_cursor_disable();

    if (MODE_INTERNAL_PRINT_MENU_STACK)
        gui_menu_stack_print();
}

void gui_menu_stack_print(void)
{
    i32 i = 0;
    hhc_menu_id menu_id = MENU_ID_NONE;

    printf("menu stack {\n");
    for (; i < GUI_MENU_STACK_CAP; ++i)
    {
        menu_id = menu_stack_internal.buf[i];
        printf("    [%u][id: %u]: %s %s\n", i, menu_id, str_menu_id_name_internal[menu_id],
                i == menu_stack_internal.i ? "<-" : "");
    }
    printf("%s\n", "};");
}

/* ---- section: implementation: callback ----------------------------------- */

static void ui_button_click_func_menu_title_singleplayer(fsl_ui_event event, void *data) /* TODO: make this function */
{
    ui_button_click_func(event, data);

    gui_request_menu_open(MENU_ID_WORLD_LOAD);
}

static void ui_button_click_func_menu_title_multiplayer(fsl_ui_event event, void *data) /* TODO: make this function */
{
    ui_button_click_func(event, data);
}

static void ui_button_click_func_menu_title_settings(fsl_ui_event event, void *data) /* TODO: make this function */
{
    ui_button_click_func(event, data);

    core.request.menu_settings_enter = TRUE;
}

static void ui_button_click_func_menu_title_quit(fsl_ui_event event, void *data)
{
    ui_button_click_func(event, data);

    fsl_request_engine_close();
}

static void ui_button_click_func_menu_pause_resume(fsl_ui_event event, void *data)
{
    ui_button_click_func(event, data);
    gui_request_menu_open(MENU_ID_NONE);
}

static void ui_button_click_func_menu_pause_settings(fsl_ui_event event, void *data) /* TODO: make this function */
{
    ui_button_click_func(event, data);

    core.request.menu_settings_enter = TRUE;
}

static void ui_button_click_func_menu_pause_quit_to_title(fsl_ui_event event, void *data) /* TODO: make this function */
{
    ui_button_click_func(event, data);

    gui_request_menu_open(MENU_ID_TITLE);
}
