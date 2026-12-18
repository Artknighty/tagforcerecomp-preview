/* Native language layer (see lang.cpp).
 * [graficos] idioma selects the game text language (same values the Settings > Graphics screen and the launcher use):
 *   0 = English          (the game's own English files, GetLanguage = 1)
 *   1 = Portugues (BR)   (English files swapped for ptbr/, GetLanguage = 1)
 *   2 = Deutsch          (GetLanguage = 2)
 *   3 = Francais         (GetLanguage = 3)
 *   4 = Italiano         (GetLanguage = 4)
 *   5 = Espanol          (GetLanguage = 5)
 *   6 = Japanese         (GetLanguage = 0)
 * 0 and 1 keep the meaning they had before the native languages were exposed, so old ini files and TF_LANG=1 still select
 * English and PT-BR. Native languages use the game's own archives (title_menu_*.ehp, card database, messages); PT-BR, whose
 * files are placed in ptbr/ next to the executavel with the same layout as the ISO, replaces the English ones by LBA. */
#pragma once
#include <stdint.h>
#include <stdio.h>

int lang_get(void);                         /* 0 English, 1 Portugues (BR), 2 Deutsch, 3 Francais, 4 Italiano, 5 Espanol, 6 Japanese */
void lang_set(int lang);                    /* saves [graficos] idioma and re-indexes ptbr/ */
int lang_native(void);                      /* system language the game sees (0 Japanese, 1 English, 2 German, 3 French, 4 Italian, 5 Spanish) */
void lang_init(void);                       /* after mods_init(): installs the native-language hook and indexes ptbr/ when PT-BR is selected */
bool lang_has_files(void);                  /* true after lang_init() found at least one translated file */
bool lang_open(uint32_t lba, FILE **fp, uint64_t *base, uint64_t *size);
bool lang_size(uint32_t lba, uint64_t *size);
void lang_patch_raw(uint32_t lba, uint8_t *buf, uint32_t nsectors);   /* fixes sizes in ISO directory records */
