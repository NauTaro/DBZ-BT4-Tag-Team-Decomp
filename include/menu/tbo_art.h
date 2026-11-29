/* Tenkaichi Budokai Online: its pictures, drawn by the renderer at their own resolution. Each is tbo/ui/<name>.png
   next to the program; the game asks for one by its number (src/menu/port_tbo.c), the renderer reads and keeps it
   (port/src/gs/gs_draw.c, tbo_texture). Plain C, no other headers: both sides include it. The pictures are made by
   port/build/ml/tbo_assets.py from the Flow art in online_design/elements. */
#ifndef TBO_ART_H
#define TBO_ART_H

#define TBO_ART_LIST(X) \
    X(TBO_BG, "bg")                         /* the tournament grounds, 16:9 */ \
    X(TBO_CREST, "crest")                   /* the tournament's crest */ \
    X(TBO_HOSTS_MIC_WAVE, "hosts_mic_wave") /* Goten and Trunks, one picture per pose */ \
    X(TBO_HOSTS_BINOCULARS, "hosts_binoculars") \
    X(TBO_HOSTS_ARMS_CROSSED, "hosts_arms_crossed") \
    X(TBO_HOSTS_PUZZLED, "hosts_puzzled") \
    X(TBO_HOSTS_CHEER, "hosts_cheer") \
    X(TBO_HOSTS_THUMBS_UP, "hosts_thumbs_up") \
    X(TBO_KIT_SEL, "kit_sel")               /* the interface pieces: the chosen bar, */ \
    X(TBO_KIT_BAR, "kit_bar")               /* a bar, */ \
    X(TBO_KIT_DIALOG, "kit_dialog")         /* the hosts' box, */ \
    X(TBO_KIT_WINDOW, "kit_window")         /* a window, */ \
    X(TBO_KIT_GOLD, "kit_gold")             /* the gold capsule, */ \
    X(TBO_KIT_STEEL, "kit_steel")           /* the steel capsule */ \
    X(TBO_BTN_CROSS, "btn_cross")           /* the pad's buttons, in the order of the prompts' kinds */ \
    X(TBO_BTN_SQUARE, "btn_square") \
    X(TBO_BTN_TRIANGLE, "btn_triangle") \
    X(TBO_BTN_LEFTRIGHT, "btn_leftright") \
    X(TBO_BTN_CIRCLE, "btn_circle") \
    X(TBO_BTN_START, "btn_start") \
    X(TBO_TAG_HUD_PREVIEW, "tag_hud_preview") \
    X(TBO_TAG_HUD_FACES, "tag_hud_faces") \
    X(TBO_KIT_BAR_COMPACT, "kit_bar_compact") \
    X(TBO_KIT_SEL_COMPACT, "kit_sel_compact") \
    X(TBO_RADAR, "radar")                   /* the Dragon Radar of the search: its frames, 11 a row (src/menu/port_tbo.c Tb_Radar) */ \
    X(TBO_TAG_ART, "tag_team_art") \
    X(TBO_TAG_ICON, "tag_team_icon") \
    X(TBO_TAG_LOGO, "tag_team_logo") \
    X(TBO_TAG_BUTTONS_EN, "tag_team_buttons_en") \
    X(TBO_TAG_BUTTONS_ES, "tag_team_buttons_es") \
    X(TBO_TAG_BUTTONS_PT, "tag_team_buttons_pt") \
    X(TBO_TAG_LOGO_OFF, "tag_team_logo") \
    X(TBO_DISCORD, "discord") \
    X(TBO_BTN_XBOX_A, "btn_xbox_a") \
    X(TBO_BTN_XBOX_B, "btn_xbox_b") \
    X(TBO_BTN_XBOX_X, "btn_xbox_x") \
    X(TBO_BTN_XBOX_Y, "btn_xbox_y") \
    X(TBO_BTN_XBOX_MENU, "btn_xbox_menu") \
    X(TBO_BTN_XBOX_LB, "btn_xbox_lb") \
    X(TBO_BTN_XBOX_LT, "btn_xbox_lt") \
    X(TBO_BTN_XBOX_LS, "btn_xbox_ls") \
    X(TBO_BTN_XBOX_RB, "btn_xbox_rb") \
    X(TBO_BTN_XBOX_RT, "btn_xbox_rt") \
    X(TBO_BTN_XBOX_RS, "btn_xbox_rs") \
    X(TBO_DIOS_CLIPS, "dios_tube_clips") \
    X(TBO_DIOS_CRT, "dios_tube_crt") \
    X(TBO_DIOS_STUDIO, "dios_tube_studio") \
    X(TBO_DIOS_BADGES, "dios_tube_badges") \
    X(TBO_FUKKATSU_TITLE, "fukkatsu_title") \
    X(TBO_FUKKATSU_BEERUS, "fukkatsu_beerus") \
    X(TBO_FUKKATSU_VEGETA, "fukkatsu_vegeta") \
    X(TBO_FUKKATSU_FRIEZA, "fukkatsu_frieza") \
    X(TBO_FUKKATSU_GOKU, "fukkatsu_goku")

/* The game and renderer exchange these IDs in GS packets. Appending PNGs
   must not renumber the IDs used by existing menu objects. */
#define TBO_MAIN_ONLINE_OFF 60
#define TBO_MAIN_ONLINE_ON 61
#define TBO_MAIN_TAG_OFF 62
#define TBO_MAIN_TAG_ON 63
#define TBO_TAG_MOVIE 64
#define TBO_MAIN_TAG_EMBLEM 65
#define TBO_DIOS_GIF 66

#define TBO_ART_ENUM(id, name) id,
enum { TBO_ART_LIST(TBO_ART_ENUM) TBO_ART_COUNT };
#undef TBO_ART_ENUM
typedef char TboArtIdsMustNotOverlapMainMenu[(TBO_ART_COUNT <= TBO_MAIN_ONLINE_OFF) ? 1 : -1];

/* The texture format that marks a draw as one of these pictures (a reserved PSM value the GS has no format for and
   the game never uses); the picture's number is in the palette address (CBP), the size given is 1024 x 1024 so
   that UVs 0..1024 cover the whole picture whatever its own size. */
#define TBO_PSM 0x05
#define TBO_TEX0(picture) (1ULL | (1ULL << 14) | ((unsigned long long)TBO_PSM << 20) | (10ULL << 26) | \
                          (10ULL << 30) | (1ULL << 34) | ((unsigned long long)(picture) << 37))

/* The lines of letters (port/src/gs/tbo_text.c) are drawn the same way: numbers TBO_TEXT_BASE and on, one per line
   the screens write, the picture made from a TrueType font of the font list. */
#define TBO_TEXT_BASE 0x100
#define TBO_TEXT_SLOTS 128

/* Native artwork for the first-run language selector, decoded from the player's EU disc. */
#define TBO_LANG_BG 0x200
#define TBO_LANG_ARROW_LEFT 0x201
#define TBO_LANG_ARROW_RIGHT 0x202
#define TBO_RANKED_BALL_BASE 0x220 /* empty, then one through seven stars */

#endif
