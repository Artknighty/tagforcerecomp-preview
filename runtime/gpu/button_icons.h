/* In-game button prompts for the selected controller layout (PlayStation / Xbox / Nintendo / Keyboard).
 * The overlay is drawn over the decoded texture pixels at runtime, so no game artwork or generated texture pack is stored in the
 * repository. In Original mode PlayStation keeps the original PSP glyphs; in the Enhanced package (whose button sheets are Xbox
 * style) the runtime redraws PlayStation symbols too. Nintendo swaps the X/Y face buttons (triangle -> X, square -> Y); Keyboard
 * draws keycaps with the keys currently bound in Controls ([bindings] in tagforce_recomp.ini). */
#pragma once
#include <stdint.h>

enum ButtonIconTheme {
    BUTTON_ICONS_PLAYSTATION = 0,
    BUTTON_ICONS_XBOX = 1,
    BUTTON_ICONS_NINTENDO = 2,
    BUTTON_ICONS_KEYBOARD = 3
};

int button_icons_theme(void);                         /* [graficos] icones_controle (TF_BUTTON_ICONS overrides) */
void button_icons_set_theme(int theme);               /* selects and saves the theme; the caller drops the GPU texture cache */
bool button_icons_sheet(uint32_t hash);               /* true for any of the five button-icon sheets, whatever the theme */
bool button_icons_target(uint32_t hash);              /* true if the current theme redraws this texture directly (PlayStation keeps the plain PSP textures in Original mode) */
void button_icons_apply(int w, int h, uint32_t *rgba, uint32_t hash);   /* RGBA 0xAABBGGRR, in place; works for every theme when hash is a sheet */
