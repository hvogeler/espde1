#include "button_style.h"
#include "../colors.h"

void make_default_style(lv_style_t *style)
{
    lv_style_init(style);

    lv_style_set_radius(style, 5);

    lv_style_set_bg_opa(style, LV_OPA_100);
    lv_style_set_bg_color(style, lv_color_hex(CLR_DEFAULT_BG));
    // lv_style_set_bg_grad_color(style, lv_palette_darken(LV_PALETTE_BLUE, 2));
    // lv_style_set_bg_grad_dir(style, LV_GRAD_DIR_VER);

    lv_style_set_border_opa(style, LV_OPA_30);
    lv_style_set_border_width(style, 2);
    lv_style_set_border_color(style, lv_color_hex(CLR_TEXT_FG));

    lv_style_set_shadow_width(style, 0);
    // lv_style_set_shadow_color(style, lv_palette_main(LV_PALETTE_GREY));
    // lv_style_set_shadow_offset_y(style, 0);

    lv_style_set_outline_opa(style, LV_OPA_COVER);
    lv_style_set_outline_color(style, lv_color_hex(CLR_SEPARATOR));

    lv_style_set_text_color(style, lv_color_hex(CLR_TEXT_FG));
    lv_style_set_pad_all(style, 10);
}

void make_pressed_style(lv_style_t *style)
{
    /*Init the pressed style*/
    lv_style_init(style);

    /*Add a large outline when pressed*/
    lv_style_set_outline_width(style, 30);
    lv_style_set_outline_opa(style, LV_OPA_TRANSP);

    // lv_style_set_translate_y(style, 5);
    lv_style_set_shadow_offset_y(style, 0);
    lv_style_set_bg_color(style, lv_palette_darken(LV_PALETTE_BLUE, 2));
    lv_style_set_bg_grad_color(style, lv_palette_darken(LV_PALETTE_BLUE, 4));

    /*Add a transition to the outline*/
    // static lv_style_transition_dsc_t trans;
    // static lv_style_prop_t props[] = {LV_STYLE_OUTLINE_WIDTH, LV_STYLE_OUTLINE_OPA, 0};
    // lv_style_transition_dsc_init(&trans, props, lv_anim_path_linear, 300, 0, NULL);

    // lv_style_set_transition(style, &trans);
}
