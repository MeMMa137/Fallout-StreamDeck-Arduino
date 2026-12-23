SET(SOURCES ui_Screen1.c
    ui_Screen2.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_img_overview_png.c
    ui_img_shortcut_png.c
    ui_img_gif2_frame_0_png.c
    ui_img_gif2_frame_3_png.c)

add_library(ui ${SOURCES})
