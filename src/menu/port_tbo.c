#include "../../port/include/tag_team_handoff59.h"
#include "../../port/include/tag_team.h"
#include <stdio.h>
extern int Port_TagTeams(int,int),Port_TagSlot(int,int,int),Port_TagSlots(void),Port_TagTeam(int),Port_TagTeamIndex(int),Port_TagTeamCount(int),Port_TagTeamSlots(int),Port_TagCanStart(void);
#include "common.h"
#include "../../port/src/gs/online_language.h"
#include "../../port/src/gs/match_supabase.h"
#include "../../port/src/gs/supabase_signal.h"
#include "menu/menu_e.h"
#include "menu/menu_d.h"
#include "menu/port_modui.h"
#include "battle/tag_team_native.h"
#include "sys/pad.h"
#include "sys/save.h"

#ifdef PORT
#include <stdlib.h>
/*
 * PC only: "Tenkaichi Budokai Online", the main menu's item 11 (menu_a.c). The port's screen mode (port_screen.c)
 * runs this screen. Its own look for online play, after the mockups of online_design: every picture, piece,
 * letter and button is its own (tbo/ui/*.png, drawn by the renderer at full resolution; see "the pictures" below).
 *
 * The hub lists seven modes. What runs today is what the netcode of port/src/gs/net.c and net_lobby.c can do (the same
 * as the Dragon Net Battle window, without the window):
 *   Quick Match   a stranger from the matchmaking service's queue; the search shows a Dragon Radar; square: "Train
 *                 While Waiting" leaves for the Ultimate Training menu with the search still on (net.c polls it each
 *                 blank and starts the match from wherever the game is when the rival comes);
 *   Lobby         a lobby of up to eight (net_lobby.c): Open Lobby gets a code for the others, Host by Address opens
 *                 it on this PC's port (setting net_port) instead. Playing a friend is a lobby of two: its page has
 *                 the rules, rematches, spectators' places and tournaments (0.1.39: lobbies replaced the rooms of two);
 *   Join          a pad keypad (the PC keyboard types too) for a lobby's code; its second row, By Address, joins a
 *                 lobby by its owner's address and port (Join by Address, without the matchmaking service). A
 *                 spectator is a lobby's member in a spectator's place: there is no Watch of its own;
 *   Profile       the name the others see.
 * Everything the Dragon Net Battle window does is here; the window itself is only in F1 > Online > Advanced.
 * Ranked uses authenticated result agreement. Its current scoring/season rules
 * come from the service; installing the client does not activate a new season.
 * Once both players are there the session is the game's own versus mode (character select, the fight, results).
 */

/* The PC keyboard (port/src/gs/gs_input.c): on a keypad it types (a character at a time: 8 backspace, 13 enter,
   27 escape (back), 0 none) and the arrow keys and the controller move on it. On the other screens it is the pad,
   and Esc asks to close the game, as everywhere. */
extern void PortTbo_TextMode(int on);
extern int PortTbo_TextRead(void);
extern void PortTbo_Copy(const char *text); /* onto the clipboard ("Copy Code") */
extern void PortTbo_Paste(void);            /* the clipboard's code, typed (Join's PASTE) */
extern void PortTbo_PasteText(void);        /* the clipboard's plain characters, typed (Join by Address's PASTE) */
extern void PortTbo_CommunityBounds(int active, float left, float top, float right, float bottom);
extern int PortTbo_CommunityTake(void);
extern void PortTbo_OpenCommunity(void);
extern int Bt4Signal_Ban(char *,size_t);
extern int PortChat_PlayerMuted(const char *name),PortChat_PlayerMute(const char *name,int on);

/* The game's windows of every menu (battle/view_a_b.c, view_a_c.c), made from the Duel menu's data as
   DuelMenu_Init makes them: the heading's window (IconWin: the cloud swirls in the corners and the line under the
   heading) and the message window (MsgWin: the teal box with the meander corners). */
extern void MsgWin_SetText(void *text); /* (the rest: menu/menu_a.h) */
extern void IconWin_PortHideWords(void);
extern void MsgWin_PortDrawString(u16 *str); /* (battle/view_a_b.c) the box with a line of ours, in the game's font */
extern void MsgWin_PortDrawStringHd(u16 *str);
extern unsigned PortTbo_TextGeneration(void);
extern s32 MsgWin_PortLineRoom(s32 right);
extern void MsgWin_PortSameTop(void);
extern s32 Font_GetWidth(u16 *str); /* (battle/col_c.c) a line's width in the game's font */
#define Port_TextMode PortTbo_TextMode
#define Port_TextRead PortTbo_TextRead
static void Tb_EscQuit(s32 on) {
    (void)on;
}
static s32 Tb_EscTake(void) {
    return 0;
}

/* The fighters' names (Train While Waiting's choice), by character id. */
static const char *const sTbNames[] = {
    "Goku (Early)",
    "Goku (Med)",
    "Goku (Med) Super Saiyan",
    "Goku (End)",
    "Goku (End) Super Saiyan",
    "Goku (End) Super Saiyan 2",
    "Goku (End) Super Saiyan 3",
    "Goku (GT)",
    "Goku (GT) Super Saiyan",
    "Goku (GT) Super Saiyan 3",
    "Goku (GT) Super Saiyan 4",
    "Kid Goku",
    "Great Ape",
    "Kid Gohan",
    "Teen Gohan",
    "Teen Gohan Super Saiyan",
    "Teen Gohan Super Saiyan 2",
    "Gohan",
    "Gohan Super Saiyan",
    "Gohan Super Saiyan 2",
    "Great Saiyaman",
    "Ultimate Gohan",
    "Piccolo (Early)",
    "Piccolo (End)",
    "Nail",
    "Krillin",
    "Yamcha",
    "Tien",
    "Chiaotzu",
    "Vegeta (Scouter)",
    "Vegeta (Scouter) Great Ape",
    "Vegeta",
    "Vegeta Super Saiyan",
    "Super Vegeta",
    "Vegeta (2nd Form)",
    "Vegeta (2nd Form) Super Saiyan",
    "Vegeta (2nd Form) Super Saiyan 2",
    "Majin Vegeta",
    "Vegeta (2nd Form) Super Saiyan 4",
    "Trunks (Sword)",
    "Trunks (Sword) Super Saiyan",
    "Trunks",
    "Trunks Super Saiyan",
    "Super Trunks",
    "Kid Trunks",
    "Kid Trunks Super Saiyan",
    "Goten",
    "Goten Super Saiyan",
    "Gotenks",
    "Gotenks Super Saiyan",
    "Gotenks Super Saiyan 3",
    "Vegito",
    "Super Vegito",
    "Super Gogeta",
    "Gogeta Super Saiyan 4",
    "Mr Satan",
    "Videl",
    "Great Saiyaman 2",
    "Supreme Kai",
    "Kibito Kai",
    "Yajirobe",
    "Paikuhan",
    "Tapion",
    "Pan",
    "Uub",
    "Majuub",
    "Master Roshi",
    "Master Roshi Full Power",
    "Grandpa Gohan",
    "Namu",
    "Hatchan",
    "King Vegeta",
    "King Vegeta Great Ape",
    "Bardock",
    "Bardock Great Ape",
    "Celipa",
    "Celipa Great Ape",
    "Raditz",
    "Raditz Great Ape",
    "Saibamen",
    "Nappa",
    "Nappa Great Ape",
    "Zarbon",
    "Zarbon Transformed",
    "Dodoria",
    "Cui",
    "Ginyu",
    "Recoome",
    "Burter",
    "Jeice",
    "Guldo",
    "Frieza 1st Form",
    "Frieza 2nd Form",
    "Frieza 3rd Form",
    "Frieza Final Form",
    "Frieza 100% Power",
    "Mecha Frieza",
    "King Cold",
    "Appule",
    "Frieza Soldier",
    "Android 16",
    "Android 17",
    "Android 18",
    "Android 19",
    "Android 2",
    "Cell 1st Form",
    "Cell 2nd Form",
    "Perfect Cell",
    "Super Perfect Cell",
    "Cell Jr",
    "Babidi",
    "Dabura",
    "Majin Buu",
    "Evil Buu",
    "Super Buu",
    "Super Buu Gotenks Absorbed",
    "Super Buu Gohan Absorbed",
    "Kid Buu",
    "Garlic Jr",
    "Super Garlic Jr",
    "Wheelo",
    "Turles",
    "Turles Great Ape",
    "Slug",
    "Slug Giant",
    "Sauza",
    "Cooler",
    "Cooler Final Form",
    "Metal Cooler",
    "Android 13",
    "Android 13 Fusion",
    "Broly",
    "Broly Super Saiyan",
    "Broly Legendary Super Saiyan",
    "Zangya",
    "Bojack",
    "Bojack 100% Power",
    "Janemba",
    "Super Janemba",
    "Hildegarn",
    "Baby Vegeta",
    "Super Baby 1",
    "Super Baby 2",
    "Super Baby Great Ape",
    "Super 17",
    "Nuova Shenron",
    "Shin Shenron",
    "Omega Shenron",
    "Taopaipai",
    "Cyborg Tao",
    "General Blue",
    "Akuman",
    "Pilaf Machine",
    "Pilaf Machine Fusion",
    "Tambourine",
    "Demon King Piccolo",
    "Arale",
    "Chichi",
    "Spopovich",
    "Future Gohan",
    "Future Gohan Super Saiyan",
};
#include "menu/tbo_art.h"
#include "menu/tbo_sizes.h"
#include "bt4_rank_art.h"
#include "menu/port_screen.h"

extern void Job_Run(void);
extern void Gfx_BeginFrame(void);
extern void Gfx_EndFrame(s32 arg);
extern void Port_MenuPage(int screen); /* port/src/gs_marker.c: widescreen menus */
extern void Dma_Flush(void);
extern void Dma_ResetBuffers(void);
extern void File_Stub264D90(void);
extern void ColorFade_StartIn(s32 r, s32 g, s32 b, s32 frames);
extern void ColorFade_StartOut(s32 r, s32 g, s32 b, s32 frames);
extern void ColorFade_Update(void);
extern void ColorFade_Draw(void);
extern s32 ColorFade_IsInDone(void);
extern s32 ColorFade_IsOutDone(void);
extern s32 sceGsSyncPath(s32 mode, u16 timeout);

/* port/src/gs/net.c, state.c, plat_settings.c */
extern void Port_NetOptions(int rollback, int delay);
extern void Port_NetAutomaticOptions(void);
extern int Port_OnlinePresence(int active);
extern void Port_TagModeOptions(int,int);
extern int Port_TagFreeForAll(void),Port_TagQueueWaiting(int);
extern void Port_NetRulesSet(int type, int dp, int time);
extern const char *Port_NetNameGet(void);
extern void Port_UiProfileHeader(const char *name, s32 left, s32 top, s32 right, s32 bottom, s32 dragonBalls);
extern void Port_NetNameSave(const char *name);
extern int Port_LobbyStartCode(int host, const char *code);
extern const char *Port_NetLanAddress(void);                        /* this PC's address on its own network, "" not known */
extern void Port_SettingText(const char *name, const char *def, char *out, int size);
extern void Port_SettingTextSave(const char *name, const char *value);
extern int Port_LobbyPoll(void);
extern void Port_LobbyCancel(void);
extern void Port_LobbyLaunch(void);
extern int Port_NetSessionsEnded(void); /* gs/net.c */
extern int Port_NetTakeRankedRequeue(void);
extern const char *Port_LobbyCode(void);
extern const char *Port_LobbyError(void);
extern const char *Port_OnlineBlocked(void); /* (gs/net.c) the line that says why, while an update is under way; NULL: online is on */
extern int Port_LobbyOther(void);
extern void Port_LobbyBackground(int on);
extern int Port_LobbyInBackground(void);
extern int Port_RollCan(void);
extern void Port_LobbyHelloAsk(void);              /* asks the matchmaking service whether this release is new enough */
extern int Port_LobbyRelease(int *min, int *latest); /* this release's number; the oldest let in (0: not known) */
extern int Port_LobbyStartQuick(int queue);   /* a quick match: 0 one on one, 1 teams (the service's queues S, T) */
extern void Port_LobbyQueuesAsk(void);        /* asks how many wait in each queue */
extern void Port_LobbyQuickArea(const char *area); /* what the next quick match looks for: "auto", "any" or a region */
extern int Port_LobbyWiden(void);             /* a quick match that waits (Auto): seconds after which it looks everywhere, 0 not said */
extern const char *Port_LobbyRivalRegion(void); /* the rival's region's name, "" not known */
extern int Port_LobbyQueueWaiting(int queue); /* ... as last heard, -1 if not known */
extern void Port_NetSpeedSet(int percent);
extern int Port_NetSpeedStandard(void);
extern void Port_NetNameSet(const char *name);
extern void Battle_ClearWork(void);
extern void BattleSetup_SetRule(s32 screenMode, s32 mode, s32 bgm, s32 timeLimit, s32 announcer, s32 stage, s32 unk10);
extern void BattleSetup_SetSide(s32 sideNo, s32 control, s32 pad, s32 memberCount, s32 unk1FC, s32 unk200, s32 lead, void *unk);
extern void BattleSetup_SetMember(s32 sideNo, s32 idx, s32 chara, s32 costume, s32 variant, s32 cpuLevel, f32 health, void *items);
extern void BattleSetup_Finish(void);
extern int Port_DataFingerprint(unsigned long long *out); /* plat_fprint.c: 1 known, 0 being worked out, -1 not done */
extern int Port_DataFingerprintNeed(void);               /* the same, and started if this run had not */
extern int Port_DataFingerprintOriginal(void);           /* 1 the data the game computes with is the original disc's */
extern const char *Port_DataFingerprintText(void);
extern int Port_Setting(const char *name, int def);
extern void Port_SettingSave(const char *name, int value);
extern void Port_SettingsWrite(void);
#include "../../port/src/gs/net_lobby.h" /* the lobby (Port_LobbyView, Port_LobbyDo ...): plain C, its view has no pointers */

/* TAG TEAM has its own transport. It never joins the existing two-peer pool. */
extern int Port_TagConnect(const char *server),Port_TagNetwork(void),Port_TagChatCount(void);
extern int Port_TagCopyCode(void),Port_TagJoinCode(const char *code);
extern int Port_TagMovePlayer(int from,int to);
extern int Port_TagDataFingerprint(unsigned long long *out);
extern const char *Port_TagEndpoint(void),*Port_TagChatLine(int i);
extern void Port_TagInitialTeams(int,int),Port_TagChatSend(const char *);
extern void Port_TagClose(void), Port_TagPoll(void);
extern void Port_TagOpen(int size, int time, int delay, const char *name, unsigned long long content);
extern void Port_TagCPUOptions(int fill, int difficulty);
extern int Port_TagHumans(void), Port_TagCPU(int seat), Port_TagDifficulty(int seat);
extern void Port_TagJoin(const char *code, const char *name, unsigned long long content);
extern void Port_TagCommand(int command, int a, int b);
extern int Port_TagPhase(void), Port_TagCount(void), Port_TagCapacity(void), Port_TagSeat(void), Port_TagTurn(void), Port_TagHost(void);
extern int Port_TagDraftPending(void);
extern const char *Port_TagPlayerName(int seat), *Port_TagCode(void), *Port_TagError(void);
/* the screens */
#define TB_HUB 0
#define TB_CREATE 1
#define TB_JOIN 2
#define TB_WAIT 3
#define TB_PROFILE 4
#define TB_NAME 5
#define TB_QUICK 6
#define TB_SPAR 7 /* Train While Waiting: the fighters of the sparring fight */
#define TB_BLOCK 8 /* "Cannot Go Online": this game's data is not the disc's */
#define TB_TAG 9
#define TB_TAG_ROOM 10
#define TB_LOBBY 11 /* native online lobby; Tag Team retains its own two screens */
#define TB_ADDR 12 /* Join by Address: keep its mode separate from Tag Team and lobby screens */
#define TB_BRACKET 13 /* native lobby tournament bracket */
#define TB_RANKED 14
#define TB_TAG_OPTIONS 15
#define TB_TAG_HEALTH 16
#define TB_TAG_RECOVERY 17
#define TB_TAG_FUSION 18
#define TB_TAG_BATTLE_RULES 19
#define TB_TAG_SHARED 20
#define TB_TRAINING 21
#define TB_TUTORIAL 22
#define TB_OPEN_ROOMS 23
#define TB_ROOM_PRIVACY 24
#define TB_ROOM_MENU 25
#define TB_DIOS_TUBE 26
#define TB_ONLINE_RULES 27
#define TB_BANNED 28
#include "bt4_dios_tube.h"
#include "bt4_replay_video.h"

#define TB_FIGHTERS 161
#define TB_TOURNAMENT_STAGE 4 /* the World Tournament Stage, at noon */

/* the hub's modes, in the order of the list */
#define HUB_QUICK 0
#define HUB_RANKED 1
#define HUB_CREATE 2
#define HUB_ROOMS 3
#define HUB_TAG 4
#define HUB_TOURNAMENT 5
#define HUB_PROFILE 6
#define HUB_TRAINING 7
#define HUB_DIOS_TUBE 8
#define HUB_ONLINE_RULES 9
#define HUB_COUNT 10

/* Create Room's rows */
#define CR_METHOD 0
#define CR_BATTLE 1
#define CR_TIME 2
#define CR_SPEED 3
#define CR_ROLL 4
#define CR_DELAY 5
#define CR_ADDR 6
#define CR_HP 7
#define CR_OPEN 8
#define CR_COUNT 9
#define CR_Y 78.0f
#define CR_STEP 29.0f

/* Profile's rows */
/* (the input delay and the rollback are the room's: Create Room sets them; a joiner gets the host's, a quick match
   has its own) */
#define PR_NAME 0
#define PR_COUNT 1

#define TB_CHAT_MAX 60 /* a line of the lobby's chat */
#define KEY_COLS 9
#define KEY_ROWS 4
#define CODE_LEN 6
#define ADDR_LEN 47
#define ADDR_ROWS 5
#define ADDR_PORT 7000

typedef struct TbKeyBtn {
    char *label;
    s32 c0;
    s32 c1;
    s32 act;
    s32 row;
} TbKeyBtn;
#define TB_KEY_DELETE 1
#define TB_KEY_OK 2
#define TB_KEY_CASE 3
#define TB_KEY_SPACE 4
#define TB_KEY_PASTE 5
#define TB_KEY_ADDR 7
#define JOIN_BTN_OK 2
#define ADDR_BTN_OK 2
static const TbKeyBtn sTbAddrBtn[3] = {{"DELETE", 0, 2, TB_KEY_DELETE}, {"PASTE", 3, 5, TB_KEY_PASTE}, {"JOIN", 6, 8, TB_KEY_OK}};
static char sTbAddrKeys[ADDR_ROWS][KEY_COLS + 1] = {"123456789", "0.:-abcde", "fghijklmn", "opqrstuvw", "xyz      "};
static s32 Tb_PadUpdate(s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb);

typedef struct TboScreen {
    s32 createAddress;
    s32 tagFreeForAll,tagQuick,tagQuickStarted,quickFromTag,tagSetup,tagPreset;
    s32 tagLeft,tagRight,tagRoomCur,tagRoomAction;
    s32 tagCur, tagSize, tagJoin, tagTestSent, tagCPU, tagDifficulty, tagAttacks,tagDelay;
    s32 tagChatTyping,tagChatLen,tagMoving;char tagChat[160];
    s32 tagSection;
    struct { s32 left,right,time,cpu,difficulty,preset; } tagRules[2];
    s32 frames;
    s32 mode;
    s32 modeT;
    s32 leaving;
    s32 train;          /* it is left for the Ultimate Training, the room still open */
    s32 note;
    char noteLine[96];
    s32 say;
    s32 oldTold;
    char sayLine[256];
    s32 hubCur;
    s32 loginOpen, loginRow, loginField, loginMouse, loginReturn, loginReady;
    char loginName[20], loginPassword[129];
    s32 rankedCur, rankedPage;
    s32 nicknameState, nicknameRequired, nicknameSaving;
    f32 hubY;           /* where the hub's cursor plate is drawn: it glides */
    /* the host's choices (kept in the settings) */
    s32 battle;         /* 0 one on one, 1 teams of up to five */
    s32 speed;          /* online game speed, saved with the lobby rules */
    s32 port;           /* Host by Address's listening port */
    s32 time;           /* 0..4: 60, 90, 180, 240 seconds, no limit */
    s32 delay;          /* -1 automatic, else frames */
    s32 roll;           /* 0 off, 2..8 frames, 10 automatic */
    s32 crCur;
    s32 prCur;
    /* the keypad */
    char code[CODE_LEN + 1];
    s32 codeLen;
    s32 keyCol;
    s32 keyRow;         /* KEY_ROWS and on: the rows of buttons (DELETE / JOIN ...) */
    /* Join by Address */
    char addr[ADDR_LEN + 1];
    s32 addrLen;
    /* the search */
    s32 host;           /* this side joins a lobby's code (0), a quick match (2) */
    s32 waitFrom;       /* frames when the search began */
    s32 found;          /* the other player is there: the match is starting */
    s32 launchIn;       /* ... in this many frames (the page says so first: the session holds the last picture shown) */
    s32 ended;          /* Port_NetSessionsEnded when it started: a change says the match has been played */
    s32 waitBack;       /* the screen a cancelled search goes back to */
    /* Quick Match */
    s32 queue;          /* 0 one on one, 1 teams */
    s32 region;         /* where to look: 0 Auto (the nearest first), 1..7 only that region, 8 Anywhere (QK_REGIONS) */
    s32 qkCur;
    s32 asked;          /* frames when the queues were last asked about */
    /* Train While Waiting */
    s32 spMe;           /* your fighter */
    s32 spFoe;          /* your sparring partner */
    s32 spCur;
    s32 blockBack;      /* the screen "No Quick Match" goes back to */
    s32 typing;         /* the PC keyboard types (circle on a keypad); else its keys are the pad's, as everywhere */
    s32 lower;          /* the name pad shows small letters */
    /* typing the name */
    char typed[129];
    s32 typedLen;
    /* the lobby (TB_LOBBY) */
    s32 lbCol;          /* 0 the places, 1 the right side (the rules, the buttons) */
    s32 lbPlace;        /* the place under the cursor */
    s32 lbRight;        /* the right side's item under the cursor: a rule 0..4, a button 5..8 */
    s32 lbPicked;       /* the owner: the place whose member is being moved (Move), -1 none */
    s32 lbPop;          /* a window over the page: 0 none, LB_POP_ */
    s32 lbPopCur;
    s32 lbPopPlace;     /* (the place the owner's window is about) */
    s32 lbChat;         /* the keypad for a line of chat is up */
    s32 lbPopT;         /* frames since the window over the page opened */
    s32 lbPopClose;     /* frames left of its going (it slides out, then is gone) */
    s32 lbHostPose;     /* the hosts of the page the lobby's came from, who leave as it comes in (-1 none) */
    f32 lbHostX;
    f32 lbHostH;
    s32 lbHostT;        /* frames since they began to go */
    s32 lbSeenState;    /* the lobby's state last frame (reached: the page's windows come in then) */
    u32 lbTourSeen;     /* the lobby's tournaments so far, as this page last saw (a new one: its bracket is shown) */
    u32 lbReadyGen;
    s32 lbReadyRound;
    s32 lbTournamentRequest;
    s32 brCur;          /* the bracket page's button under the cursor */
    s32 brPage;         /* -1 follows the match in focus */
    char chat[TB_CHAT_MAX + 1];
    s32 chatLen;
} TboScreen;

static TboScreen *sTb;
static s32 sPracticeRow, sTutorialRow, sTutorialBack;
static s32 sRoomMenuRow, sDirectoryRow, sDirectoryTop, sPrivacyRow, sPrivacyBack, sPrivacyTournament;
static Bt4PublicDirectory sRooms;
static char *sPrivacyActions[]={"By Code","Open Room"};
static char *sRoomMenuActions[]={"Public Rooms","Private Rooms"};
static char *sRoomKinds[]={"Duel","Tournament","Tag Team"};
#define DIRECTORY_ROWS 8
static PortLobbyView sTbLv; /* (the lobby's page: what it shows this frame) */
static s32 sTbBgKind;  /* what the search left open for "Train While Waiting" is: 0 joining a code, 2 a quick match */
static s32 sTbBgQueue;
static s32 sTbBgFrames; /* how long it had been searching when the sparring fight began; the sign counts on from it */
s32 gPortTboSpar;       /* the battle that runs is Train While Waiting's sparring fight (its sign, its pause menu) */
static char sTbBgCode[CODE_LEN + 1];
static f32 Tb_Beat(s32 period);
/* A format with a number in it ("%d FRAME") in the chosen language, for sprintf (the translation file's line keeps
   its %d slots, or it is not used: port/src/gs/menu_translation.c). */
static char *Tb_Fmt(char *format) {
    static char buf[4][160];
    static s32 k;
    extern int Port_TrLine(const char *original, char *out, int size);

    format=(char *)PortOnline_Text(format);
    k = (k + 1) & 3;
    return Port_TrLine(format, buf[k], 160) ? buf[k] : format;
}

static char *sTbHubName[]={"Quick Match","Ranked","Create Match","Public Rooms","Tag Team","Tournament","Profile","Training","Dios Tube","Online Rules"};
static const s32 sTbHubReady[]={1,1,1,1,1,1,1,1,1,1};
static char *sTbHubSay[]={
    "Search for an opponent in a public queue.",
    "View your competitive season, rating and the global leaderboard.",
    "Open a lobby, choose the rules and invite players or spectators.",
    "Browse public rooms or join a private room with its code.",
    "Build two teams for simultaneous battles with players and CPU fighters.",
    "Create an online tournament for up to 32 players. Follow the bracket and watch the matches.",
    "Set the name other players see.",
    "Practice against the CPU and learn Tag Team mechanics.",
    "Consulta las mejores peleas de las ultimas 24 horas."
};
static s32 sDiosTubeRow;
static u32 sDiosTubeLikes;
static Bt4DiosCatalog sDiosTubeCatalog;
static s32 sDiosTubeFetching;
static s32 sDiosTubeExport;

static void Tb_DiosTubeMove(s32 count) {
    const u32 pressed=gPad[0].gamePressed;
    const u32 repeat=gPad[0].gameRepeat;
    const s32 old=sDiosTubeRow, page=old/5, slot=old%5;
    if(pressed&(PADG_L1|PADG_R1))sDiosTubeRow=page?slot:5+slot;
    else if(repeat&(PADG_RIGHT|PADG_RIGHT2))sDiosTubeRow=(old+1)%count;
    else if(repeat&(PADG_LEFT|PADG_LEFT2))sDiosTubeRow=(old+count-1)%count;
    else if(repeat&(PADG_UP|PADG_UP2|PADG_DOWN|PADG_DOWN2))
        sDiosTubeRow=page*5+(slot<3?(slot==0?3:4):slot-2);
    if(sDiosTubeRow>=count)sDiosTubeRow=pressed&(PADG_L1|PADG_R1)&&count<=5?old:count-1;
    if(sDiosTubeRow!=old)Snd_PlaySe(1,0);
}
extern s32 Bt4_DiosTubePrepareReplay(const Bt4DiosReplay *source);
static void Tb_LobbyOpen(void);
static void Tb_LobbyCreate(s32 byCode,s32 listed);
static void Tb_JoinTry(void);
/* Quick Match's Region: what the player chooses, and what the matchmaking service is told (port/matchmaking/worker.js:
   Auto takes the nearest first and everyone after 25 seconds; a region players placed in it first and everyone
   after 40; Anywhere whoever waits longest). */
#define QK_REGIONS 9
#define QK_REGION_WIDEN 40 /* a region's search takes everyone after this many seconds (the service's REGION_WIDEN_SECONDS) */
static char *sTbRegionName[QK_REGIONS] = {"AUTO", "NORTH AMERICA", "SOUTH AMERICA", "EUROPE", "MIDDLE EAST", "AFRICA", "ASIA", "OCEANIA", "ANYWHERE"};
static char *sTbRegionArea[QK_REGIONS] = {"auto", "NA", "SA", "EU", "ME", "AF", "AS", "OC", "any"};
static char *sTbTime[5] = {"60 seconds", "90 seconds", "180 seconds", "240 seconds", "No limit"};
static char *sTagDifficulty[5]={"Very easy","Easy","Normal","Hard","Very hard"};
static char *sTagTime[5]={"60 s","90 s","180 s","240 s","No limit"};
static char *sTbDifficulty[5] = {"VERY EASY", "EASY", "NORMAL", "HARD", "VERY HARD"};
static char sTbKeys[KEY_ROWS][KEY_COLS + 1] = {"ABCDEFGHI", "JKLMNOPQR", "STUVWXYZ0", "123456789"};

/* ---------------------------------------------------------------------------------------------- small things */
static f32 Tb_Beat(s32 period) {
    s32 k = sTb->frames % period;

    return (f32)(k * 2 < period ? k * 2 : (period - k) * 2) / (f32)period;
}

static f32 Tb_In(s32 delay) {
    f32 t = (f32)(sTb->modeT - delay) / 16.0f;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    t = 1.0f - t;
    return 1.0f - t * t * t;
}

static void Tb_Note(char *line) {
    Ps_Copy(sTb->noteLine, line, 96);
    sTb->note = 150;
}

/* A line too long for a note (the network's reasons, gs/net.c): the hosts say it in their box for ten seconds. */
static void Tb_Say(const char *line) {
    Ps_Copy(sTb->sayLine, line, 256);
    sTb->say = line[0] != 0 ? 600 : 0;
}

static void Tb_SetMode(s32 mode) {
    sTb->typing = mode == TB_JOIN || mode == TB_NAME || mode == TB_ADDR; /* the keyboard types on a keypad (elsewhere I is triangle ...) */
    Port_TextMode(sTb->typing);
    if (sTb->mode != mode) { /* (the page that is up again, as when the rival comes on the search: it does not come in anew) */
        if (sTb->mode == TB_HUB) PortTbo_CommunityBounds(0, 0, 0, 0, 0);
        sTb->modeT = 0;
        if(mode==TB_TAG_ROOM){sTb->note=0;sTb->noteLine[0]=0;}
    }
    sTb->mode = mode;
}

static void Tb_SaveChoices(void) {
    Port_SettingSave("tbo_battle", sTb->battle);
    Port_SettingSave("tbo_time", sTb->time);
    Port_SettingSave("net_speed_host", sTb->speed);
    Port_SettingSave("net_port", sTb->port);
    Port_SettingSave("net_delay2", sTb->delay);
    Port_SettingSave("net_rollback2", sTb->roll);
    Port_SettingsWrite();
}

static void Tb_LoadChoices(void) {
    sTb->tagSize = Port_Setting("tag_team_size", 2);
    sTb->tagAttacks=1;
    sTb->tagCPU = Port_Setting("tag_team_cpu", 1) == 1;
    sTb->tagDifficulty = Port_Setting("tag_team_difficulty", 2);
    if (sTb->tagDifficulty < 0 || sTb->tagDifficulty > 4) sTb->tagDifficulty = 2;
    if (sTb->tagSize < 2 || sTb->tagSize > 5) sTb->tagSize = 2;
    sTb->tagLeft=Port_Setting("tag_team_left",sTb->tagSize);sTb->tagRight=Port_Setting("tag_team_right",sTb->tagSize);
    if(sTb->tagLeft<1||sTb->tagRight<1||sTb->tagLeft>5||sTb->tagRight>5)sTb->tagLeft=sTb->tagRight=2;
    sTb->battle = Port_Setting("tbo_battle", 0);
    sTb->time = Port_Setting("tbo_time", 3);
    sTb->delay = Port_Setting("net_delay2", -1);
    sTb->roll = Port_RollCan() ? Port_Setting("net_rollback2", 10) : 0;
    sTb->speed = Port_Setting("net_speed_host", Port_NetSpeedStandard());
    sTb->port = Port_Setting("net_port", ADDR_PORT);
    if (sTb->battle < 0 || sTb->battle > 4) {
        sTb->battle = 0;
    }
    if (sTb->speed < 100 || sTb->speed > 150) {
        sTb->speed = Port_NetSpeedStandard();
    }
    if (sTb->port < 1024 || sTb->port > 65535) {
        sTb->port = ADDR_PORT;
    }
    Port_SettingText("net_join_addr", "", sTb->addr, ADDR_LEN + 1);
    sTb->addrLen = Ps_Len(sTb->addr);
    if (sTb->time < 0 || sTb->time > 4) {
        sTb->time = 3;
    }
    if (sTb->delay < -1 || sTb->delay > 6) {
        sTb->delay = -1;
    }
    if (sTb->roll < 0 || sTb->roll > 10) {
        sTb->roll = 10;
    }
    sTb->roll &= ~1;
    sTb->queue = Port_Setting("bt4_quick_mode", 0);
    if(sTb->queue<0||sTb->queue>3)sTb->queue=0;
    sTb->region = Port_Setting("tbo_region", 0);
    if (sTb->region < 0 || sTb->region >= QK_REGIONS) {
        sTb->region = 0;
    }
    sTb->spMe = Port_Setting("tbo_spar_me", 0);
    sTb->spFoe = Port_Setting("tbo_spar_foe", 31);
    if (sTb->spMe < 0 || sTb->spMe >= TB_FIGHTERS) {
        sTb->spMe = 0;
    }
    if (sTb->spFoe < 0 || sTb->spFoe >= TB_FIGHTERS) {
        sTb->spFoe = 31;
    }
}

static void Tb_DelayText(char *out, s32 delay) {
    if (delay < 0) {
        sprintf(out, "Automatic");
    } else {
        sprintf(out, delay == 1 ? Tb_Fmt("%d FRAME") : Tb_Fmt("%d FRAMES"), (int)delay); /* (two lines to translate: not every language adds an S) */
    }
}

static void Tb_RollText(char *out, s32 roll) {
    if (!Port_RollCan()) {
        sprintf(out, "Unavailable");
    } else if (roll == 10) {
        sprintf(out, "Automatic");
    } else if (roll <= 0) {
        sprintf(out, "Off");
    } else {
        sprintf(out, Tb_Fmt("UP TO %d FRAMES"), (int)roll);
    }
}

/* ---------------------------------------------------------------------------------------------- the rule */
/* Online matches are only between two matching BT4 B14 Rev2 builds. Fighter mods are switched off by themselves while a session
   runs (plat_mods.c); what is checked here is the rest of the data the game computes with, against the original
   disc (the gameplay fingerprint, plat_fprint.c: files added under gamedata/mods count). Returns 1 when a search may
   start; else the note or the "Cannot Go Online" window says why. */
static s32 Tb_Vanilla(s32 quick) {
    s32 state = Port_DataFingerprintNeed();
    const char *off = Port_OnlineBlocked();

    if (off != NULL) {
        Snd_PlaySe(1, 2);
        Tb_Note((char *)off);
        return 0;
    }
    if (state < 0) {
        sTb->blockBack=sTb->mode;Snd_PlaySe(1,2);Tb_SetMode(TB_BLOCK);return 0;
    }
    if (state != 1) {
        Tb_Note("CHECKING YOUR GAME DATA AGAINST THE DISC... TRY AGAIN IN A MOMENT");
        return 0;
    }
    if (!quick || Port_DataFingerprintOriginal() == 1) {
        return 1;
    }
    sTb->blockBack = sTb->mode;
    Snd_PlaySe(1, 2);
    Tb_SetMode(TB_BLOCK);
    return 0;
}

static void Tb_BlockUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(0, sTb->blockBack==TB_TAG||(sTb->blockBack==TB_JOIN&&sTb->tagJoin)?"Back":"Back");
    if (live && (pad->gamePressed & (PADG_CROSS | PADG_CIRCLE | PADG_TRIANGLE))) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(sTb->blockBack);
    }
}

/* ---------------------------------------------------------------------------------------------- the search */
/* The waiting page, for whatever was begun. */
static void Tb_Searching(s32 host) {
    sTb->host = host;
    sTb->waitFrom = sTb->frames;
    sTb->found = 0;
    sTb->say = 0;
    sTb->waitBack = sTb->mode;
    Tb_SetMode(TB_WAIT);
}

/* Join: the code typed is looked up at the matchmaking service. A lobby's (every code since 0.1.39) makes this game
   its member (Port_LobbyPoll's 5: the lobby's page); a code of a game of two from a release before is refused by
   the service as another version. */
static void Tb_BeginSearch(void) {
    s32 state;

    if (!Tb_Vanilla(0)) {
        return;
    }
    Port_NetOptions(-1, -1); /* (a match of two would take the host's choices from its answer) */
    Port_NetNameGet(); /* (the saved name is the one sent) */
    state = Port_LobbyStartCode(0, sTb->code);
    if (state < 0) {
        Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");
        return;
    }
    Tb_Searching(0);
}

/* Join by Address's text: the address, and the port after its last colon (ADDR_PORT when none is typed). 0, with a
   note, when it cannot be used. */
static s32 Tb_AddrSplit(char *where, s32 *port) {
    s32 colon = -1;
    s32 k;

    for (k = 0; k < sTb->addrLen; k++) {
        if (sTb->addr[k] == ':') {
            colon = k;
        }
    }
    Ps_Copy(where, sTb->addr, ADDR_LEN + 1);
    *port = ADDR_PORT;
    if (colon >= 0) {
        s32 n = 0;

        where[colon] = 0;
        for (k = colon + 1; k < sTb->addrLen; k++) {
            if (sTb->addr[k] < '0' || sTb->addr[k] > '9' || n > 65535) {
                n = 0;
                break;
            }
            n = n * 10 + (sTb->addr[k] - '0');
        }
        if (n < 1 || n > 65535) {
            Snd_PlaySe(1, 2);
            Tb_Note("THE PORT AFTER THE COLON IS A NUMBER FROM 1 TO 65535");
            return 0;
        }
        *port = n;
    }
    if (where[0] == 0) {
        Snd_PlaySe(1, 2);
        Tb_Note("TYPE THE OWNER'S ADDRESS FIRST, AS 192.168.1.20 OR 192.168.1.20:7000");
        return 0;
    }
    Port_SettingTextSave("net_join_addr", sTb->addr); /* (offered again next time) */
    Port_SettingsWrite();
    return 1;
}

/* Join by Address: the lobby whose owner hosts on that address and port (New Lobby's Host by Address there), without
   the matchmaking service (Port_LobbyJoin). Its page opens at once: "Joining the Lobby" until the owner answers. A
   game of another release says so (net_lobby.c: the owner's refusal; a 0.1.38 game of two answers a spectator's
   question, which says it). */
static void Tb_AddrJoin(void) {
    static char where[ADDR_LEN + 1]; /* (static: handed to the network's side) */
    s32 port;

    if (!Tb_Vanilla(0) || !Tb_AddrSplit(where, &port)) {
        return;
    }
    Snd_PlaySe(1, 1);
    Port_LobbyCancel();
    Port_NetNameSet(Port_NetNameGet());
    Port_LobbyJoin(where, port);
    Port_LobbyView(&sTbLv);
    Tb_LobbyOpen();
}

/* What the search says (each frame on the screens that wait): the rival came (the match starts), or it failed.
   Returns 1 when the screen that called has nothing more to do this frame. */
static void Tb_RankedStart(void);

static s32 Tb_SearchNews(void) {
    s32 state;

    /* The session is over: the game is back as it was when it was asked for (the rival had just come), so these
       screens are again where they were then. The match has been played: back to the first page. */
    if (sTb->found && Port_NetSessionsEnded() != sTb->ended) {
        sTb->found = 0;
        if (Port_NetTakeRankedRequeue() && sTb->waitBack == TB_RANKED) {
            Port_LobbyCancel(); /* retire the previous descriptor before a fresh queue */
            Tb_SetMode(TB_RANKED);
            Tb_RankedStart();
        } else Tb_SetMode(TB_HUB);
        return 1;
    }
    if (sTb->found && sTb->launchIn > 0) {
        /* The session begins at the game's next blank, from the game's first moment, and holds the picture that
           was shown last while it starts: a few frames of "YOUR RIVAL IS HERE!" first, so that is the picture
           (launched at once, it was the search's, "SEARCHING..."). */
        if (--sTb->launchIn == 0) {
            Port_LobbyLaunch();
        }
        return 1;
    }
    state = sTb->found ? 2 : Port_LobbyPoll();
    if (state == 2 && !sTb->found) {
        sTb->found = 1;
        sTb->launchIn = 4;
        sTb->ended = Port_NetSessionsEnded();
        Snd_PlaySe(1, 1);
        Tb_SetMode(TB_WAIT);
        return 1;
    }
    if (state == 5 && !sTb->found) { /* the code was a lobby's: this game is its member now (gs/net_lobby.c) */
        Snd_PlaySe(1, 1);
        Tb_LobbyOpen();
        return 1;
    }
    if (state <= 0 && !sTb->found) {
        if (state == -3) {
            Tb_Say(Port_LobbyError()); /* (in the box: the network's reasons are long; whole lines of the catalog, sTbNetLines) */
            Tb_Note("THE CONNECTION WAS REFUSED");
        } else if (state == -4) {
            Tb_Note("THE TWO GAMES COULD NOT REACH EACH OTHER, EVEN THROUGH THE RELAY");
        } else if (state == -2) {
            Tb_Note("THE OTHER GAME IS ANOTHER VERSION: BOTH NEED THE SAME RELEASE");
        } else if (state < 0) {
            Tb_Note("THE SEARCH COULD NOT BE STARTED");
        }
        Port_LobbyCancel();
        Tb_SetMode(sTb->waitBack == TB_WAIT || sTb->waitBack == TB_SPAR ? TB_HUB : sTb->waitBack);
        return 1;
    }
    return sTb->found;
}

/* Host by Address: what the others type (this PC's address on its network and the lobby's port), "" while not
   known. */
static char *Tb_HostAddr(s32 port) {
    static char text[64];
    const char *lan = Port_NetLanAddress();

    char num[16];

    text[0] = 0;
    if (lan[0] != 0) { /* (no %s of the network's text through sprintf: the 32-bit pointers) */
        sprintf(num, ":%d", (int)port);
        Ps_Copy(text, lan, 48);
        Ps_Cat(text, num, 64);
    }
    return text;
}

static void Tb_WaitUpdate(s32 live) {
    Pad *pad = &gPad[0];

    if (!sTb->found) {
        Ps_Prompt(1, "Train While Waiting");
        Ps_Prompt(4, "Cancel");
    }
    if (Tb_SearchNews()) {
        return;
    }
    if (!live || sTb->found) {
        return;
    }
    if (pad->gamePressed & PADG_SQUARE) { /* the fighters of the sparring fight first; the search goes on */
        Snd_PlaySe(1, 1);
        sTb->spCur = 2;
        Tb_SetMode(TB_SPAR);
    } else if (pad->gamePressed & (PADG_CIRCLE | PADG_TRIANGLE)) {
        Snd_PlaySe(1, 2);
        Port_LobbyCancel();
        sTb->say = 0;
        Tb_SetMode(sTb->waitBack == TB_WAIT ? TB_HUB : sTb->waitBack);
    }
}

/* ---------------------------------------------------------------------------------------------- Train While Waiting */
static char *Tb_Fighter(s32 chara) {
    static char name[TB_FIGHTERS][48];
    static u8 got[TB_FIGHTERS];

    if (chara < 0 || chara >= TB_FIGHTERS) {
        return "-";
    }
    if (!got[chara]) {
        /* (not `?:` between the table's entry and a literal: the 32-bit pointer build read the entry as 8 bytes) */
        if (chara < (s32)(sizeof(sTbNames) / sizeof(sTbNames[0]))) {
            Ps_Copy(name[chara], sTbNames[chara], 48);
        } else {
            Ps_Copy(name[chara], "?", 48);
        }
        got[chara] = 1;
    }
    return name[chara];
}

static void Tb_SparUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 *who;

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->spCur == 2 ? "Start Training" : "Next");
    Ps_Prompt(2, "Back");
    if (Tb_SearchNews()) {
        return;
    }
    if (!live) {
        return;
    }
    Ps_Move(&sTb->spCur, 3);
    who = sTb->spCur == 0 ? &sTb->spMe : sTb->spCur == 1 ? &sTb->spFoe : NULL;
    if (who != NULL) {
        s32 step = Ps_Side();

        if (pad->gameRepeat & PADG_R1) {
            step = 10;
        } else if (pad->gameRepeat & PADG_L1) {
            step = -10;
        }
        if (step != 0) {
            *who = (*who + step + TB_FIGHTERS * 4) % TB_FIGHTERS;
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        if (sTb->spCur == 2 || (pad->gamePressed & PADG_START)) { /* the search stays open: net.c polls it from here on */
            Snd_PlaySe(1, 1);
            Port_SettingSave("tbo_spar_me", sTb->spMe);
            Port_SettingSave("tbo_spar_foe", sTb->spFoe);
            Port_SettingsWrite();
            Port_LobbyBackground(1);
            sTbBgKind = sTb->host;
            sTbBgQueue = sTb->queue;
            sTbBgFrames = sTb->frames - sTb->waitFrom;
            Ps_Copy(sTbBgCode, sTb->code, CODE_LEN + 1);
            sTb->train = 1;
            sTb->leaving = 1;
            ColorFade_StartOut(0, 0, 0, 0x14);
        } else {
            Snd_PlaySe(1, 0);
            sTb->spCur++;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_WAIT);
    }
}

/* ---------------------------------------------------------------------------------------------- Quick Match */
static void Tb_QuickStart(void) {
    s32 state;

    Port_RankedSearch(0);
    if (!Tb_Vanilla(1)) {
        return;
    }
    if(!sTb->quickFromTag){
        Port_SettingSave("tbo_queue",sTb->queue);
        Port_SettingSave("tbo_region",sTb->region);
        Port_SettingsWrite();
    }
    if(sTb->quickFromTag){
        unsigned long long content=0;
        s32 tagQueue=sTb->queue;
        s32 size;
        if(tagQueue<1||tagQueue>3)tagQueue=2;
        sTb->queue=tagQueue;Port_SettingSave("bt4_quick_mode",sTb->queue);
        size=tagQueue==1?3:tagQueue==2?2:5;
        if(Port_TagDataFingerprint(&content)!=1)return;
        Port_TagCPUOptions(0,2);
        if(!Port_TagConnect(Port_TagEndpoint())){Tb_Note((char*)Port_TagError());return;}
        Port_TagModeOptions(tagQueue==1,1);
        sTb->tagQuick=size*2;sTb->tagQuickStarted=0;sTb->tagJoin=0;
        Port_TagOpen(size,4,0,Port_NetNameGet(),content);
        Tb_SetMode(TB_TAG_ROOM);return;
    }
    Port_NetSpeedSet(Port_NetSpeedStandard());
    Port_NetRulesSet(sTb->queue, 0, 4); /* (a queue's rules: its battle type, no time limit, the standard speed) */
    Port_NetAutomaticOptions();
    Port_NetNameSet(Port_NetNameGet());
    Port_LobbyQuickArea(sTbRegionArea[sTb->region]);
    state = Port_LobbyStartQuick(sTb->queue);
    if (state < 0) {
        Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");
        return;
    }
    sTb->host = 2;
    sTb->waitFrom = sTb->frames;
    sTb->found = 0;
    sTb->waitBack = TB_QUICK;
    Tb_SetMode(TB_WAIT);
}

static void Tb_QuickUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->qkCur == 2 ? "Search" : "Next");
    Ps_Prompt(2, "Back");
    if (sTb->frames - sTb->asked > 1800) { /* how many wait in each queue, asked again every half minute */
        sTb->asked = sTb->frames;
        Port_LobbyQueuesAsk();
    }
    if (!live) {
        return;
    }
    Ps_Move(&sTb->qkCur, 3);
    if (sTb->qkCur == 0 && Ps_Side() != 0) {
        if(sTb->quickFromTag)sTb->queue = 1+(sTb->queue-1 + Ps_Side() + 3) % 3;
        else sTb->queue = !sTb->queue;
        Snd_PlaySe(1, 0);
    } else if (sTb->qkCur == 1 && Ps_Side() != 0 && !sTb->quickFromTag) {
        sTb->region = (sTb->region + Ps_Side() + QK_REGIONS) % QK_REGIONS;
        Snd_PlaySe(1, 0);
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        if (sTb->qkCur == 2 || (pad->gamePressed & PADG_START)) {
            Snd_PlaySe(1, 1);
            Tb_QuickStart();
        } else {
            Snd_PlaySe(1, 0);
            sTb->qkCur++;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(sTb->quickFromTag?TB_TAG:TB_HUB);
    }
}

/* ---------------------------------------------------------------------------------------------- Join by Address */
/* The lobby owner's address and port, as Dragon Net Battle's Join tab took them: typed on the keypad (or the PC
   keyboard, or pasted), then JOIN (Tb_AddrJoin). The owner opens it with New Lobby's Host by Address. */
static void Tb_AddrAdd(s32 c) {
    if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
    }
    if (((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == ':' || c == '-') && sTb->addrLen < ADDR_LEN) {
        sTb->addr[sTb->addrLen++] = (char)c;
        sTb->addr[sTb->addrLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_AddrBack(void) {
    if (sTb->addrLen > 0) {
        sTb->addr[--sTb->addrLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_AddrUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) { /* the PC keyboard: an address, backspace, enter, escape */
        if (c == 13) {
            Tb_AddrJoin();
            return;
        } else if (c == 27) {
            Snd_PlaySe(1, 2);
            Tb_SetMode(TB_JOIN);
            return;
        } else if (c == 8) {
            Tb_AddrBack();
        } else {
            Tb_AddrAdd(c);
        }
    }
    c = Tb_PadUpdate(ADDR_ROWS, sTbAddrKeys, sTbAddrBtn, 3);
    if (c > 0) {
        Tb_AddrAdd(c);
    } else if (c == -TB_KEY_PASTE) { /* the copied address in place of what is typed (it comes with the next frames) */
        sTb->addrLen = 0;
        sTb->addr[0] = 0;
        Snd_PlaySe(1, 1);
        PortTbo_PasteText();
    } else if (c == -TB_KEY_DELETE) {
        Tb_AddrBack();
    } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
        Tb_AddrJoin();
    } else if (pad->gamePressed & PADG_SQUARE) {
        Tb_AddrBack();
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_JOIN);
    }
}

/* TAG TEAM room setup and live membership. The battle handoff remains gated
 * until the multi-actor loader, cameras and collision pass have been validated. */
enum {TAG_LOCAL=1,TAG_ONLINE,TAG_SPECTATOR,TAG_CAMERA};
static s32 sTagHomeEntry,sTagOfflineMode=1,sTagSettingsRow;
extern int Port_TagStartOffline(int,int,int,int,int,int,int);
extern int Port_TagOption(const char*,int),Port_TagSharedOption(const char*,int),Port_TagSharedSave(const char*,int);
extern int Port_TagSharedHealth(int,int,s32*,int),Port_TagSharedHealthAll(s32 values[2][5][5]),Port_TagSharedReady(void);
extern void Port_TagChoiceItems(int,int,const u16*);
extern unsigned Port_TagBattleRules(void);
extern int Port_TagRoomDelay(void);
extern int Port_TagSetBattleRules(unsigned rules);
extern void Port_TagOpenWithRules(int,int,int,const char *,unsigned long long,unsigned);
extern s16 gBattleTimeLimitTbl[8];
extern s32 Port_SpecialMoveCameras(s32);
extern s32 PortInput_TagTargetMethod(s32 player,s32 method);
extern int PortSpectator_Mode(void),PortSpectator_Speed(void),PortSpectator_Zoom(void),PortSpectator_Target(void);
extern void PortSpectator_SetMode(int),PortSpectator_SetSpeed(int),PortSpectator_SetZoom(int),
            PortSpectator_SetTarget(int),PortSpectator_ResetCamera(void);
enum {TAG_OFF_MODE,TAG_OFF_LEFT,TAG_OFF_RIGHT,TAG_OFF_TIME,TAG_OFF_CPU,TAG_OFF_PRESETS,
      TAG_OFF_RECOVERY,TAG_OFF_HEALTH,TAG_OFF_BATTLE_RULES,TAG_OFF_START,TAG_OFF_ROWS};
enum {TAG_OPT_CINEMA,TAG_OPT_CAMERA,TAG_OPT_TARGET,TAG_OPT_SPEED,TAG_OPT_ZOOM,TAG_OPT_RESET,TAG_OPT_JOINT,TAG_OPT_FUSION,TAG_OPT_ROWS};
enum {TAG_NET_MODE,TAG_NET_LEFT,TAG_NET_RIGHT,TAG_NET_TIME,TAG_NET_CPU,TAG_NET_DIFFICULTY,
      TAG_NET_CREATE,TAG_NET_JOIN,TAG_NET_QUICK,TAG_NET_BATTLE_RULES,TAG_NET_ROWS};
static char *sTagLocalModes[]={"Singleplayer","Two-player","Spectator Mode","Two-player co-op"};
static char *sTagCameras[]={"Game camera","Free camera","Follow fighter","Fight overview"};
static char *sTagOptions[]={"Special-move cinematic cameras","Camera mode","Fighter",
    "Camera speed","Camera zoom","Reset camera","Joint attacks","Cooperative fusion"};
void PortTbo_TagOfflineMode(s32 mode){sTagOfflineMode=mode>=1&&mode<=4?mode:1;}
static s32 Tb_TagOffline(void){return sTb->tagSection==TAG_LOCAL;}
static s32 Tb_TagSpectating(void){return sTagOfflineMode==3;}
static s32 Tb_TagPrivate(void){return sTagHomeEntry&&sTb->tagSection!=TAG_ONLINE;}
static s32 Tb_NicknameCanPlay(void);
static s32 sTagOfflinePresets,sTagOfflineBeans;
static s32 sTagConfigRoom,sTagSharedCur,sTagDetailReturn=TB_TAG;
static s32 Tb_TagCameraFromShared(void){return sTagDetailReturn==TB_TAG_SHARED;}
static s32 Tb_TagCameraRows(void){return Tb_TagCameraFromShared()?TAG_OPT_JOINT:TAG_OPT_ROWS;}
static char *sTagSharedLabels[]={"Battle rules","Custom Presets","Fighter settings","Recovery settings","Joint attacks","Cooperative fusion","Camera mode"};
static s32 Tb_TagSharedLive(void){
    if(!sTagConfigRoom)return 1;Port_TagPoll();
    if(Port_TagPhase()!=1){sTagConfigRoom=0;Tb_SetMode(TB_TAG_ROOM);return 0;}
    return 1;
}
static s32 Tb_TagSharedEditable(void){return !sTagConfigRoom||Port_TagHost();}
static s32 Tb_TagOptionValue(const char *key,s32 fallback){return sTagConfigRoom?Port_TagSharedOption(key,fallback):Port_Setting(key,fallback);}
static void Tb_TagOptionSave(const char *key,s32 value){if(sTagConfigRoom)Port_TagSharedSave(key,value);else Port_SettingSave(key,value);}
static TagHealthRule sTagHealth[2][5];
static s32 sHp35Editor=-1;
static const char *sHp35Prefixes[]={"single","team","dp"};
static s32 sTagHealthSlot, sTagHealthRow, sTagHealthStep;
static s32 sTagFighterPage;
enum {TAG_COMBAT_SLOT,TAG_COMBAT_PRESET,TAG_COMBAT_BOSS,TAG_COMBAT_DAMAGE,
      TAG_COMBAT_RESISTANCE,TAG_COMBAT_APPLY,TAG_COMBAT_RESET,TAG_COMBAT_ROWS};
static const char *const sTagFighterCombatLabels[]={"Fighter slot","Combat preset","Boss mode",
    "Damage dealt","Damage received","Apply to team","Reset fighter"};
extern int Port_TagRulesV2(void);
extern unsigned Port_TagSharedCombat(int,int,unsigned,int);
extern int Port_TagSharedCombatTeam(int,unsigned);
#define TAG_FIGHTER_COMBAT_DEFAULT (100u | (100u<<9))
#define TAG_FIGHTER_COMBAT_BOSS ((1u<<18) | 150u | (50u<<9))
static s32 Tb_TagCombatPreset(unsigned value){
    return value==TAG_FIGHTER_COMBAT_DEFAULT?0:value==TAG_FIGHTER_COMBAT_BOSS?1:2;
}
static unsigned Tb_TagFighterCombat(s32 team,s32 slot,unsigned value,s32 save){
    char key[24];
    if(sTagConfigRoom)return Port_TagSharedCombat(team,slot,value,save);
    snprintf(key,sizeof(key),"tag_combat%d%d",team+1,slot+1);
    if(save){Port_SettingSave(key,value);return value;}
    return (unsigned)Port_Setting(key,TAG_FIGHTER_COMBAT_DEFAULT);
}
enum { TAG_HP_SLOT, TAG_HP_SCALE, TAG_HP_MAX, TAG_HP_PERCENT, TAG_HP_START,
       TAG_HP_FREEZE, TAG_HP_APPLY, TAG_HP_RESET, TAG_HP_ROWS };
static char *sTagHealthLabels[TAG_HP_ROWS] = {
    "Fighter slot", "Health multiplier", "Exact maximum HP", "Starting health",
    "Exact starting HP", "Freeze health", "Apply to team", "Reset fighter"
};
static const s32 sTagHealthSteps[] = {1, 10, 100, 1000, 10000, 100000, 1000000};
static const TagHealthRule sTagHealthDefault = {1, 0, 0, 100, 0};
enum {TAG_REC_TEAM1,TAG_REC_TEAM2,TAG_REC_TIME,TAG_REC_METHOD,TAG_REC_HP,
      TAG_REC_RADIUS,TAG_REC_OPACITY,TAG_REC_CPU,TAG_REC_FUSED_CPU,TAG_REC_BEANS,TAG_REC_ROWS};
static s32 sTagRecoveryRow,sTagFusionRow,sTagFusionTimeEdit,sTagFusionTimeField;
enum {F35_ENABLE,F35_DANCE_ETERNAL,F35_POT_ETERNAL,F35_DANCE_TIME,F35_POT_TIME,F35_CONTROL,F35_HANDOFF_COOLDOWN,F35_SWAP_TIME,F35_PREP_ON,F35_PREP,F35_POTARA_PREP,F35_RADIUS,F35_POTARA_SOURCE,F35_ROWS,F35_VISIBLE=8};
static s32 Tb_TagFusionRows(void){return F35_ROWS;}
static s32 Tb_TagFusionPotaraSource(void){
    s32 value=Tb_TagOptionValue("tag_fusion_potara",0);
    return value>=0&&value<=3?value:0;
}
static s32 Tb_TagFusionFirst(void){
    return sTagFusionRow<F35_VISIBLE?0:sTagFusionRow-F35_VISIBLE+1;
}
static char *sTagFusionLabels[]={"Cooperative fusion","Eternal Fusion Dance","Eternal Potara","Fusion Dance duration","Potara duration",
    "Fusion control","Request cooldown","Control swap interval","Fusion preparation","Fusion Dance preparation","Potara preparation","Preparation radius","Fusion Potara Source"};
static s32 Tb_TagFusionRule(void){return Tb_TagOptionValue("tag_fusion_temporary",0);}
static s32 Tb_TagPotaraDuration(void){
    s32 rule=Tb_TagFusionRule();
    return rule>1&&(rule&4095)>=2?(rule&4095)-1:Tb_TagOptionValue("tag_fusion_seconds",150);
}
static s32 Tb_TagEternalFlags(void){
    s32 rule=Tb_TagFusionRule();
    return (rule&4096)?3:(rule>>13)&3;
}
static s32 Tb_TagPotaraValue(s32 seconds,s32 flags){return (Tb_TagFusionRule()&~32767)+seconds+1+(flags<<13);}
static s32 Tb_TagFusionTime(s32 row){
    if(row==F35_POT_TIME)return Tb_TagPotaraDuration();
    return row==F35_DANCE_TIME?Tb_TagOptionValue("tag_fusion_seconds",150):Tb_TagOptionValue("tag_fusion_swap",20);
}
static void Tb_TagFusionUpdate(s32 live){
    s32 dir,confirm=gPad[0].gamePressed&PADG_CROSS;
    s32 back=gPad[0].gamePressed&PADG_TRIANGLE;
    Ps_Prompt(3,sTagFusionTimeEdit?"Minutes / seconds":"Change");
    Ps_Prompt(0,sTagFusionTimeEdit?"Done":"Confirm");Ps_Prompt(2,"Back");
    if(!Tb_TagSharedLive()||!live)return;
    if(sTagFusionTimeEdit){
        if(confirm||back||!Tb_TagSharedEditable()){sTagFusionTimeEdit=0;return;}
        dir=Ps_Side();
        if(dir)sTagFusionTimeField=dir>0;
        u32 repeat=gPad[0].gameRepeat;
        dir=((repeat&(PADG_UP|PADG_UP2))!=0)-((repeat&(PADG_DOWN|PADG_DOWN2))!=0);
        if(!dir)return;
        s32 row=sTagFusionRow,time=Tb_TagFusionTime(row);
        s32 minutes=time/60,seconds=time%60;
        if(sTagFusionTimeField)seconds=Ps_Wrap(seconds+dir,0,59);
        else minutes=Ps_Wrap(minutes+dir,0,59);
        time=minutes*60+seconds;if(time<1)time=1;
        if(row==F35_POT_TIME)Tb_TagOptionSave("tag_fusion_temporary",Tb_TagPotaraValue(time,Tb_TagEternalFlags()));
        else Tb_TagOptionSave(row==F35_DANCE_TIME?"tag_fusion_seconds":"tag_fusion_swap",time);
        Port_SettingsWrite();Snd_PlaySe(1,0);return;
    }
    if(back){Port_SettingsWrite();Tb_SetMode(sTagDetailReturn);Snd_PlaySe(1,2);return;}
    Ps_Move(&sTagFusionRow,Tb_TagFusionRows());dir=Ps_Side();
    if(!Tb_TagSharedEditable())return;
    s32 row=sTagFusionRow;
    if(row==F35_DANCE_TIME||row==F35_POT_TIME||row==F35_SWAP_TIME){
        s32 flags=Tb_TagEternalFlags();
        if(confirm&&!((row==F35_DANCE_TIME&&(flags&1))||(row==F35_POT_TIME&&(flags&2)))){
            sTagFusionTimeEdit=1;sTagFusionTimeField=0;Snd_PlaySe(1,0);
        }
        return;
    }
    if(!dir&&confirm)dir=1;
    if(!dir)return;
        if(row==F35_DANCE_ETERNAL||row==F35_POT_ETERNAL)
            Tb_TagOptionSave("tag_fusion_temporary",Tb_TagPotaraValue(Tb_TagPotaraDuration(),Tb_TagEternalFlags()^(row==F35_DANCE_ETERNAL?1:2)));
        else if(row==F35_PREP_ON)Tb_TagOptionSave("tag_fusion_prep_enabled",!Tb_TagOptionValue("tag_fusion_prep_enabled",0));
        else if(row==F35_RADIUS)Tb_TagOptionSave("tag_fusion_radius",Ps_Wrap(Tb_TagOptionValue("tag_fusion_radius",40)+dir*5,20,100));
        else if(row==F35_ENABLE)Tb_TagOptionSave("tag_off_fusion",!Tb_TagOptionValue("tag_off_fusion",1));
        else if(row==F35_HANDOFF_COOLDOWN){
            s32 rule=Tb_TagFusionRule(),online=Port_TagNetwork()!=0;
            Tb_TagOptionSave("tag_fusion_temporary",TtHandoff_Set(rule,online,Ps_Wrap(TtHandoff_Index(rule,online)+dir,0,5)));
        }
        else if(row==F35_CONTROL)Tb_TagOptionSave("tag_fusion_control",!Tb_TagOptionValue("tag_fusion_control",0));
        else if(row==F35_POTARA_SOURCE)Tb_TagOptionSave("tag_fusion_potara",Ps_Wrap(Tb_TagFusionPotaraSource()+dir,0,3));
        else if(row==F35_POTARA_PREP){
            s32 seconds=Tb_TagOptionValue("tag_potara_prep",0);
            if(seconds<1)seconds=Tb_TagOptionValue("tag_fusion_prep",4);
            Tb_TagOptionSave("tag_potara_prep",Ps_Wrap(seconds+dir,1,20));
        }
        else if(row==F35_PREP)Tb_TagOptionSave("tag_fusion_prep",Ps_Wrap(Tb_TagOptionValue("tag_fusion_prep",4)+dir,1,20));
    Port_SettingsWrite();Snd_PlaySe(1,0);
}
static char *sTagRecoveryLabels[TAG_REC_ROWS]={"Team 1 revival","Team 2 revival","Revival duration",
    "Revival method","Revived health","Revival radius","Marker opacity","CPU rescue","Fused CPU rescue","Senzu Beans"};
static const char *const sTagRecoveryKeys[TAG_REC_ROWS]={"tag_revive_team1","tag_revive_team2","tag_revive_seconds",
    "tag_revive_charge","tag_revive_health","tag_revive_radius","tag_revive_opacity","tag_revive_cpu","tag_revive_cpu","tag_off_senzu"};
static const s32 sTagRecoveryDefault[TAG_REC_ROWS]={0,0,10,0,25,40,30,1,1,0};
static const s32 sTagRecoveryMin[TAG_REC_ROWS]={0,0,5,0,1,20,10,0,0,0};
static const s32 sTagRecoveryMax[TAG_REC_ROWS]={1,1,20,1,100,100,80,1,1,5};
static void Tb_TagRecoveryUpdate(s32 live){
    Pad *pad=&gPad[0];s32 dir,row=sTagRecoveryRow,value;
    Ps_Prompt(3,"Change");Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");
    if(!live)return;
    if(!Tb_TagSharedLive())return;
    if(pad->gamePressed&PADG_TRIANGLE){Port_SettingsWrite();Tb_SetMode(sTagDetailReturn);Snd_PlaySe(1,2);return;}
    Ps_Move(&sTagRecoveryRow,TAG_REC_ROWS);row=sTagRecoveryRow;dir=Ps_Side();
    if(!dir&&(pad->gamePressed&PADG_CROSS))dir=1;
    if(!dir)return;
    if(!Tb_TagSharedEditable())return;
    value=Tb_TagOptionValue(sTagRecoveryKeys[row],sTagRecoveryDefault[row]);
    if(row==TAG_REC_CPU||row==TAG_REC_FUSED_CPU)value^=row==TAG_REC_CPU?1:2;
    else value=Ps_Wrap(value+dir,sTagRecoveryMin[row],sTagRecoveryMax[row]);
    Tb_TagOptionSave(sTagRecoveryKeys[row],value);
    if(row==TAG_REC_BEANS)sTagOfflineBeans=value;
    Snd_PlaySe(1,0);
}

static void Tb_TagButton(s32 art,f32 x0,f32 y0,f32 x1,f32 y1,s32 alpha){
    Ps_Pill(art,x0,y0,x1,y1,alpha);
}

static void Tb_TagPanel(f32 x0,f32 y0,f32 x1,f32 y1){
    Ps_Panel(TBO_KIT_WINDOW,x0,y0,x1,y1,0x80);
}

static s32 Tb_TagSetting(const char *key,s32 initial,s32 lo,s32 hi){
    s32 value=Port_Setting(key,initial);
    return value<lo||value>hi?initial:value;
}

enum {TAG_RULE_REFEREE, TAG_RULE_STAGE, TAG_RULE_CPU_1, TAG_RULE_CPU_2, TAG_RULE_DELAY, TAG_RULE_ROLLBACK, TAG_RULE_ROWS};
static s32 sTagBattleRuleRow, sTagBattleRuleReturn = TB_TAG;
static s32 sTagNetworkRuleUiDone;
static char *sTagBattleRuleLabels[TAG_RULE_ROWS] = {
    "Referee", "Stage destruction", "Team 1 CPU transformations", "Team 2 CPU transformations", "Minimum Input Delay", "Local Rollback"
};
static const char *const sTagBattleRuleKeys[TAG_RULE_ROWS] = {
    "tag_off_referee", "tag_off_destroy_stage", "tag_off_cpu_forms_1", "tag_off_cpu_forms_2"
};
static const char *const sTagNetworkRuleKeys[TAG_RULE_ROWS] = {
    "tag_net_referee", "tag_net_destroy_stage", "tag_net_cpu_forms_1", "tag_net_cpu_forms_2"
};
static const char *const sTagReferees[] = {
    "Ox-King", "Videl", "Supreme Kai", "Shenron", "Announcer 1", "Announcer 2", "Announcer 3"
};
static const s32 sTagBattleRuleDefault[TAG_RULE_ROWS] = {4, 0, 1, 1};
static const s32 sTagBattleRuleMax[TAG_RULE_ROWS] = {6, 1, 1, 1};

static s32 Tb_TagBattleRuleCount(void) {return Tb_TagOffline()?TAG_RULE_DELAY:TAG_RULE_ROWS;}

static s32 Tb_TagBattleRuleValue(s32 row) {
    if(row==TAG_RULE_ROLLBACK)return Tb_TagSetting("tag_net_rollback",0,0,4);
    if(row==TAG_RULE_DELAY)return sTagBattleRuleReturn==TB_TAG_ROOM?Port_TagRoomDelay():Tb_TagSetting("tag_net_min_delay",0,0,12);
    if(sTagBattleRuleReturn==TB_TAG_ROOM){
        const unsigned rules=Port_TagBattleRules();
        if(row==TAG_RULE_REFEREE)return (rules&7)?(rules&7)-1:4;
        if(row==TAG_RULE_STAGE)return (rules&8)!=0;
        return (rules&(16u<<(row-TAG_RULE_CPU_1)))==0;
    }
    const char *key=Tb_TagOffline()?sTagBattleRuleKeys[row]:sTagNetworkRuleKeys[row];
    return Tb_TagSetting(key, sTagBattleRuleDefault[row], 0, sTagBattleRuleMax[row]);
}

static unsigned Tb_TagNetworkRules(void) {
    unsigned rules=Tb_TagSetting(sTagNetworkRuleKeys[0],4,0,6)+1;
    if(Tb_TagSetting(sTagNetworkRuleKeys[1],0,0,1))rules|=8;
    if(!Tb_TagSetting(sTagNetworkRuleKeys[2],1,0,1))rules|=16;
    if(!Tb_TagSetting(sTagNetworkRuleKeys[3],1,0,1))rules|=32;
    if(Port_Setting("tag_fusion_partner_selection",0))rules|=TT_RULE_MANUAL_FUSION_PARTNER;
    return rules;
}

static void Tb_TagBattleRulesUpdate(s32 live) {
    const s32 room=sTagBattleRuleReturn==TB_TAG_ROOM;
    if(room){
        Port_TagPoll();
        if(Port_TagPhase()!=1){Tb_SetMode(TB_TAG_ROOM);return;}
    }
    const s32 editable=!room||Port_TagHost();
    if(editable||sTagBattleRuleRow==TAG_RULE_ROLLBACK){Ps_Prompt(3, "Change");Ps_Prompt(0, "Confirm");}
    Ps_Prompt(2, "Back");
    if (!live) return;
    if(room&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_NET_RULE_UI_TEST")){
        static s32 tick;++tick;
        if(Port_TagHost()){
            if(tick==10||tick==22)gPad[0].gameRepeat=PADG_DOWN;
            if(tick==16||tick==28)gPad[0].gameRepeat=PADG_RIGHT;
        }else if(tick%9==0)gPad[0].gameRepeat=PADG_RIGHT;
        if(tick==40){extern void Port_TagUiCapture(int);Port_TagUiCapture(21);}
        if(tick==65){gPad[0].gamePressed=PADG_TRIANGLE;sTagNetworkRuleUiDone=1;
            fprintf(stderr,"tag net rules menu: host=%d rules=%u done=1\n",Port_TagHost(),Port_TagBattleRules());}
    }
    if (gPad[0].gamePressed & PADG_TRIANGLE) {
        Port_SettingsWrite();
        Tb_SetMode(sTagDetailReturn==TB_TAG_SHARED?TB_TAG_SHARED:sTagBattleRuleReturn);
        Snd_PlaySe(1, 2);
        return;
    }
    Ps_Move(&sTagBattleRuleRow, Tb_TagBattleRuleCount());
    const s32 row = sTagBattleRuleRow;
    if(!editable&&row!=TAG_RULE_ROLLBACK)return;
    s32 dir = Ps_Side();
    if (!dir && (gPad[0].gamePressed & PADG_CROSS)) dir = 1;
    if (!dir) return;
    if(row==TAG_RULE_ROLLBACK){
        Port_SettingSave("tag_net_rollback",Ps_Wrap(Tb_TagBattleRuleValue(row)+dir,0,4));
        Snd_PlaySe(1,0);
        return;
    }
    if(row==TAG_RULE_DELAY){
        if(!room){
            Port_SettingSave("tag_net_min_delay",Ps_Wrap(Tb_TagBattleRuleValue(row)+dir,0,12));
            Snd_PlaySe(1,0);
        }
        return;
    }
    const s32 next=Ps_Wrap(Tb_TagBattleRuleValue(row)+dir,0,sTagBattleRuleMax[row]);
    if(room){
        unsigned rules=Port_TagBattleRules();
        if(row==TAG_RULE_REFEREE)rules=(rules&~7u)|(next+1);
        else{
            const unsigned bit=row==TAG_RULE_STAGE?8:16u<<(row-TAG_RULE_CPU_1);
            const s32 bitOn=row==TAG_RULE_STAGE?next:!next;
            rules=bitOn?rules|bit:rules&~bit;
        }
        if(!Port_TagSetBattleRules(rules)){Snd_PlaySe(1,2);return;}
    }
    Port_SettingSave(Tb_TagOffline()?sTagBattleRuleKeys[row]:sTagNetworkRuleKeys[row],next);
    Snd_PlaySe(1, 0);
}

static void Tb_TagHealthSettings(s32 save) {
    if(sTagConfigRoom){
        if(save){if(Tb_TagSharedEditable())Port_TagSharedHealthAll((s32 (*)[5][5])sTagHealth);}
        else for(s32 team=0;team<2;++team)for(s32 slot=0;slot<5;++slot)Port_TagSharedHealth(team,slot,(s32*)&sTagHealth[team][slot],0);
        return;
    }
    static const char *const names[] = {"scale", "max", "start", "percent", "freeze"};
    static const s32 low[] = {1, 0, 0, 1, 0}, high[] = {100, TAG_HEALTH_LIMIT, TAG_HEALTH_LIMIT, 100, 1};
    for (s32 team = 0; team < 2; ++team) for (s32 slot = 0; slot < 5; ++slot) {
        TagHealthRule *rule = &sTagHealth[team][slot];
        s32 *values[] = {&rule->multiplier, &rule->maximum, &rule->starting, &rule->percent, &rule->frozen};
        const s32 defaults[] = {1, 0, 0, 100, 0};
        for (s32 field = 0; field < 5; ++field) {
            char key[24];
            snprintf(key, sizeof(key), "%s_hp%d%d_%s", sHp35Editor>=0?sHp35Prefixes[sHp35Editor]:"tag", team + 1, slot + 1, names[field]);
            const s32 saved = Tb_TagSetting(key, defaults[field], low[field], high[field]);
            if (!save) *values[field] = saved;
            else if (*values[field] != saved) Port_SettingSave(key, *values[field]);
        }
    }
}

static void Tb_TagHealthUpdate(s32 live) {
    Pad *pad = &gPad[0];
    Ps_Prompt(3, "Change"); Ps_Prompt(0, "Confirm"); Ps_Prompt(2, "Back");
    if(!sTagFighterPage&&(sTagHealthRow==TAG_HP_MAX||sTagHealthRow==TAG_HP_START)&&Tb_TagSharedEditable()){
        Ps_Prompt(4,"Change step");
        Ps_Prompt(1,"Automatic");
    }
    if (!live) return;
    if(!Tb_TagSharedLive())return;
    if (pad->gamePressed & PADG_TRIANGLE) {
        Tb_TagHealthSettings(1);
        Port_SettingsWrite();
        Tb_SetMode(sTagDetailReturn);
        sHp35Editor=-1;
        Snd_PlaySe(1, 2);
        return;
    }
    if(!Tb_TagSharedEditable()){Tb_TagHealthSettings(0);}
    if(sHp35Editor<0&&(!sTagConfigRoom||Port_TagRulesV2())&&(sTagFighterPage||
       (sTagHealthRow!=TAG_HP_MAX&&sTagHealthRow!=TAG_HP_START))){
        Ps_Prompt(1,sTagFighterPage?"Health":"Combat modifiers");
        if(pad->gamePressed&PADG_SQUARE){
            sTagFighterPage^=1;
            sTagHealthRow=0;
            Snd_PlaySe(1,0);
            return;
        }
    }
    Ps_Move(&sTagHealthRow,sTagFighterPage?TAG_COMBAT_ROWS:TAG_HP_ROWS);
    const s32 direction = Ps_Side(), confirm = (pad->gamePressed & PADG_CROSS) != 0;
    const s32 team = sTagHealthSlot >= sTb->tagLeft;
    const s32 slot = sTagHealthSlot - (team ? sTb->tagLeft : 0);
    TagHealthRule *rule = &sTagHealth[team][slot];
    if(!Tb_TagSharedEditable()&&sTagHealthRow!=TAG_HP_SLOT)return;
    if(sTagFighterPage&&sTagHealthRow!=TAG_HP_SLOT){
        unsigned rule=Tb_TagFighterCombat(team,slot,0,0);
        if(!direction&&!confirm)return;
        if(sTagHealthRow==TAG_COMBAT_PRESET){
            s32 preset=Tb_TagCombatPreset(rule);
            preset=preset==2?(direction<0?1:0):Ps_Wrap(preset+(direction?direction:1),0,1);
            rule=preset?TAG_FIGHTER_COMBAT_BOSS:TAG_FIGHTER_COMBAT_DEFAULT;
        }else if(sTagHealthRow==TAG_COMBAT_APPLY){
            if(confirm){
                s32 count=team?sTb->tagRight:sTb->tagLeft,ok=1;
                if(sTagConfigRoom)ok=Port_TagSharedCombatTeam(team,rule);
                else for(s32 i=0;i<count;++i)Tb_TagFighterCombat(team,i,rule,1);
                if(ok)Tb_Note("Combat settings applied to the selected team.");
                Snd_PlaySe(1,ok?1:2);
            }
            return;
        }else if(sTagHealthRow==TAG_COMBAT_RESET){
            if(!confirm)return;
            rule=TAG_FIGHTER_COMBAT_DEFAULT;
        }else if(sTagHealthRow==TAG_COMBAT_BOSS){
            rule^=1u<<18;
            if((rule&(1u<<18))&&(rule&0x3ffff)==TAG_FIGHTER_COMBAT_DEFAULT)
                rule=(1u<<18)|150u|(50u<<9);
        }else{
            s32 shift=sTagHealthRow==TAG_COMBAT_DAMAGE?0:9;
            s32 value=confirm?100:Ps_Wrap(((rule>>shift)&511)+direction*5,25,400);
            rule=(rule&~(511u<<shift))|((unsigned)value<<shift);
        }
        Tb_TagFighterCombat(team,slot,rule,1);
        Snd_PlaySe(1,0);
        return;
    }
    switch (sTagHealthRow) {
    case TAG_HP_SLOT:
        if (direction) sTagHealthSlot = Ps_Wrap(sTagHealthSlot + direction, 0, sTb->tagLeft + sTb->tagRight - 1);
        break;
    case TAG_HP_SCALE:
        if (direction) rule->multiplier = Ps_Wrap(rule->multiplier + direction, 1, 100);
        if (confirm) rule->multiplier = rule->multiplier < 10 ? 10 : rule->multiplier < 40 ? 40 : rule->multiplier < 100 ? 100 : 1;
        break;
    case TAG_HP_MAX:
    case TAG_HP_START: {
        const s32 stepDir = (pad->gamePressed & (PADG_R1|PADG_CIRCLE)) ? 1 : (pad->gamePressed & PADG_L1) ? -1 : 0;
        sTagHealthStep = Ps_Wrap(sTagHealthStep + stepDir, 0, 6);
        s32 *value = sTagHealthRow == TAG_HP_MAX ? &rule->maximum : &rule->starting;
        if (direction) {
            const s32 edited = *value + direction * sTagHealthSteps[sTagHealthStep];
            *value = edited < 0 ? 0 : edited > TAG_HEALTH_LIMIT ? TAG_HEALTH_LIMIT : edited;
        }
        if (pad->gamePressed & PADG_SQUARE) *value = 0;
        break;
    }
    case TAG_HP_PERCENT:
        if (direction) rule->percent = Ps_Wrap(rule->percent + direction, 1, 100);
        if (confirm) rule->percent = rule->percent > 50 ? 50 : rule->percent > 10 ? 10 : 100;
        break;
    case TAG_HP_FREEZE:
        if (direction || confirm) rule->frozen = !rule->frozen;
        break;
    case TAG_HP_APPLY:
        if (confirm) {
            const s32 count = team ? sTb->tagRight : sTb->tagLeft;
            for (s32 i = 0; i < count; ++i) sTagHealth[team][i] = *rule;
            Tb_Note("Health settings applied to the selected team.");
        }
        break;
    case TAG_HP_RESET:
        if (confirm) *rule = sTagHealthDefault;
        break;
    }
    if (direction || confirm) Snd_PlaySe(1, confirm ? 1 : 0);
}

static void Tb_OpenLogin(s32 returnMode);

static void Tb_TagSection(s32 section){
    sTagConfigRoom=0;sTagDetailReturn=TB_TAG;
    s32 old=Tb_TagOffline()?0:1;
    if(sTb->tagSection==TAG_ONLINE&&section!=TAG_ONLINE&&!getenv("BT4_RENDER_TEST"))
        Port_OnlinePresence(0);
    sTb->tagRules[old].left=sTb->tagLeft;
    sTb->tagRules[old].right=sTb->tagRight;
    sTb->tagRules[old].time=sTb->time;
    sTb->tagRules[old].cpu=sTb->tagCPU;
    sTb->tagRules[old].difficulty=sTb->tagDifficulty;
    sTb->tagRules[old].preset=sTb->tagPreset;
    if(section==TAG_SPECTATOR){sTagOfflineMode=3;section=TAG_LOCAL;}
    sTb->tagSection=section;
    s32 next=Tb_TagOffline()?0:1;
    sTb->tagLeft=sTb->tagRules[next].left;
    sTb->tagRight=sTb->tagRules[next].right;
    sTb->time=sTb->tagRules[next].time;
    sTb->tagCPU=sTb->tagRules[next].cpu;
    sTb->tagDifficulty=sTb->tagRules[next].difficulty;
    sTb->tagPreset=sTb->tagRules[next].preset;
    sTb->tagFreeForAll=sTb->tagPreset==2;
    sTb->tagSetup=section==TAG_ONLINE;
    sTb->tagCur=section==TAG_ONLINE?TAG_NET_QUICK:0;
    sTagSettingsRow=0;
    Tb_SetMode(section==TAG_CAMERA?TB_TAG_OPTIONS:TB_TAG);
    if(section==TAG_ONLINE&&!getenv("BT4_RENDER_TEST")){
        if (!sTb->loginReady) Tb_OpenLogin(TB_TAG);
        else Port_OnlineNicknameBegin();
    }
}

static void Tb_TagOfflineUpdate(s32 live){
    Pad *pad=&gPad[0];
    sTagDetailReturn=TB_TAG;sTagConfigRoom=0;
    s32 dir;
    Ps_Prompt(3,"Change");Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");
    if(!live)return;
    Ps_Move(&sTb->tagCur,TAG_OFF_ROWS);
    dir=Ps_Side();
    if(dir){
        switch(sTb->tagCur){
        case TAG_OFF_MODE:
            sTagOfflineMode=Ps_Wrap(sTagOfflineMode+dir,1,4);
            if(sTagOfflineMode==4&&sTb->tagLeft<2)sTb->tagLeft=2;
            break;
        case TAG_OFF_LEFT:sTb->tagLeft=Ps_Wrap(sTb->tagLeft+dir,sTagOfflineMode==4?2:1,5);break;
        case TAG_OFF_RIGHT:sTb->tagRight=Ps_Wrap(sTb->tagRight+dir,1,5);break;
        case TAG_OFF_TIME:sTb->time=Ps_Wrap(sTb->time+dir,0,4);break;
        case TAG_OFF_CPU:sTb->tagDifficulty=Ps_Wrap(sTb->tagDifficulty+dir,0,4);break;
        case TAG_OFF_PRESETS:sTagOfflinePresets=!sTagOfflinePresets;break;
        default:break;
        }
        Snd_PlaySe(1,0);
    }
    if(!(pad->gamePressed&(PADG_CROSS|PADG_START)))return;
    if(sTb->tagCur==TAG_OFF_RECOVERY&&(pad->gamePressed&PADG_CROSS)){
        sTagRecoveryRow=0;Tb_SetMode(TB_TAG_RECOVERY);Snd_PlaySe(1,1);return;
    }
    if (sTb->tagCur == TAG_OFF_HEALTH && (pad->gamePressed & PADG_CROSS)) {
        sTagHealthSlot = sTagHealthRow = 0;
        sTagHealthStep = 3;sTagFighterPage=0;
        Tb_SetMode(TB_TAG_HEALTH);
        Snd_PlaySe(1, 1);
        return;
    }
    if (sTb->tagCur == TAG_OFF_BATTLE_RULES && (pad->gamePressed & PADG_CROSS)) {
        sTagBattleRuleRow = 0;
        sTagBattleRuleReturn = TB_TAG;
        Tb_SetMode(TB_TAG_BATTLE_RULES);
        Snd_PlaySe(1, 1);
        return;
    }
    if(sTb->tagCur!=TAG_OFF_START&&!(pad->gamePressed&PADG_START)){
        ++sTb->tagCur;return;
    }
    if(!Tb_TagSpectating()&&(sTagOfflineMode==2||sTagOfflineMode==4)&&gPad[1].status==0xFF&&
       !(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_OFFLINE_TEST"))){
        Tb_Note("Connect a second controller.");return;
    }
    s32 offlineStarted=Port_TagStartOffline(Tb_TagSpectating()?3:sTagOfflineMode,sTb->tagLeft,sTb->tagRight,sTb->time,
                             sTb->tagDifficulty,sTagOfflinePresets,sTagOfflineBeans);
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_NATIVE_TAG_OFFLINE_TEST")){
        static s32 reported;if(!reported++){fprintf(stderr,"hp37 native START result=%d mode=%d left=%d right=%d time=%d cpu=%d custom=%d beans=%d\n",offlineStarted,sTagOfflineMode,sTb->tagLeft,sTb->tagRight,sTb->time,sTb->tagDifficulty,sTagOfflinePresets,sTagOfflineBeans);}
    }
    if(!offlineStarted){
        Tb_Note("Could not start Tag Team.");return;
    }
    Port_SettingSave("tag_off_left",sTb->tagLeft);
    Port_SettingSave("tag_off_right",sTb->tagRight);
    Port_SettingSave("tag_off_time",sTb->time);
    Port_SettingSave("tag_off_cpu",sTb->tagDifficulty);
    Port_SettingSave("tag_off_custom",sTagOfflinePresets);
    Port_SettingSave("tag_off_senzu",sTagOfflineBeans);
    TagBattle_SetLocalHealth(sTagHealth);
    Port_SettingsWrite();
    sTb->train=2;sTb->leaving=1;Snd_PlaySe(1,1);
    ColorFade_StartOut(0,0,0,20);
}

static void Tb_TagSettingsUpdate(s32 live){
    s32 dir,press;
    Ps_Prompt(3,"Change");Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");
    if(!live)return;
    if(sTagConfigRoom&&!Tb_TagSharedLive())return;
    if(Tb_TagCameraFromShared()&&(gPad[0].gamePressed&PADG_TRIANGLE)){Tb_SetMode(TB_TAG_SHARED);Snd_PlaySe(1,2);return;}
    Ps_Move(&sTagSettingsRow,Tb_TagCameraRows());
    dir=Ps_Side();press=(gPad[0].gamePressed&PADG_CROSS)!=0;
    if(!dir&&!press)return;
    switch(sTagSettingsRow){
    case TAG_OPT_CINEMA:Port_SpecialMoveCameras(!Port_SpecialMoveCameras(-1));break;
    case TAG_OPT_CAMERA:PortSpectator_SetMode(Ps_Wrap(PortSpectator_Mode()+(dir?dir:1),0,3));break;
    case TAG_OPT_TARGET:
        if(dir)PortSpectator_SetTarget(Ps_Wrap(PortSpectator_Target()+dir,0,9));
        break;
    case TAG_OPT_SPEED:
        if(dir)PortSpectator_SetSpeed(PortSpectator_Speed()+25*dir);
        break;
    case TAG_OPT_ZOOM:
        if(dir)PortSpectator_SetZoom(PortSpectator_Zoom()+10*dir);
        break;
    case TAG_OPT_RESET:
        if(press){PortSpectator_SetMode(0);PortSpectator_SetTarget(0);PortSpectator_SetSpeed(100);PortSpectator_ResetCamera();}
        break;
    case TAG_OPT_FUSION:sTagFusionRow=sTagFusionTimeEdit=0;sTagDetailReturn=TB_TAG_OPTIONS;Tb_SetMode(TB_TAG_FUSION);break;
    case TAG_OPT_JOINT:if(Tb_TagSharedEditable())Tb_TagOptionSave("tag_off_joint",!Tb_TagOptionValue("tag_off_joint",1));Port_SettingsWrite();break;
    }
    Snd_PlaySe(1,press?1:0);
}

void PortTbo_TagEntry(s32 entry){sTagHomeEntry=entry;}

static s32 Tb_TagShellUpdate(s32 live){
    Pad *pad=&gPad[0];
    if(sTagConfigRoom||(sTb->mode==TB_TAG_OPTIONS&&Tb_TagCameraFromShared()))return 0;
    if(sTb->mode!=TB_TAG&&sTb->mode!=TB_TAG_OPTIONS)return 0;
    Ps_Prompt(4,sTb->tagSection==TAG_LOCAL?"Online Battles":
        sTb->tagSection==TAG_ONLINE?"Camera mode":"Local Battle");
    if(!live)return 0;
    if(pad->gamePressed&PADG_TRIANGLE){
        sTb->leaving=1;
        ColorFade_StartOut(0,0,0,20);
        Snd_PlaySe(1,2);
        return 1;
    }
    s32 dir=(pad->gamePressed&(PADG_R1|PADG_CIRCLE))?1:(pad->gamePressed&PADG_L1)?-1:0;
    if(!dir)return 0;
    static const s32 sections[]={TAG_LOCAL,TAG_ONLINE,TAG_CAMERA};
    s32 index=sTb->tagSection==TAG_LOCAL?0:sTb->tagSection==TAG_ONLINE?1:2;
    Tb_TagSection(sections[Ps_Wrap(index+dir,0,2)]);
    Snd_PlaySe(1,0);
    return 1;
}

static void Tb_TagOnlineBack(s32 row){
    sTb->tagSetup=sTagHomeEntry!=0;
    sTb->tagCur=sTagHomeEntry?row:0;
    sTb->tagQuick=0;
    Tb_SetMode(TB_TAG);
}

static void Tb_TagNetworkMove(void){
    s32 order[TAG_NET_ROWS], count=0, cursor=0;
    if(sTagHomeEntry)order[count++]=TAG_NET_QUICK;
    for(s32 row=0;row<=TAG_NET_DIFFICULTY;++row){
        if(sTb->tagPreset<2&&(row==TAG_NET_LEFT||row==TAG_NET_RIGHT))continue;
        order[count++]=row;
    }
    order[count++]=TAG_NET_BATTLE_RULES;
    order[count++]=TAG_NET_CREATE;
    order[count++]=TAG_NET_JOIN;
    for(s32 i=0;i<count;++i)if(order[i]==sTb->tagCur)cursor=i;
    Ps_Move(&cursor,count);
    sTb->tagCur=order[cursor];
}

static char *sPracticeActions[] = {"1 vs 1", "2 vs 2", "Tag Team Tutorial"};
static char *sPracticeHelp[] = {"Open the native Training mode.", "Practice Tag Team with CPU fighters and no time limit.",
                                "Learn Tag Team mechanics, then try them in battle."};
static char *sTutorialActions[] = {"Camera and targets", "Reviving allies", "Joint attacks",
                                 "Cooperative fusion", "Practice 2 vs 2"};
static char *sTutorialHelp[] = {
    "Press L3 to cycle through enemies and allies. Use the right stick or D-pad to select a target if enabled.",
    "Get close to a downed ally. Hold the Ki Charge button when the rescue prompt appears.",
    "Follow a launch when prompted. Chain three follow-ups to set up a joint beam attack.",
    "Use compatible fighters. Follow the fusion prompts and press R3 to accept your ally's invitation.",
    "Pick four fighters and a stage to try these mechanics against the CPU."
};
#define PRACTICE_ROWS (sizeof(sPracticeActions) / sizeof(*sPracticeActions))
#define TUTORIAL_ROWS (sizeof(sTutorialActions) / sizeof(*sTutorialActions))

static void Tb_OpenTutorial(s32 back) {
    sTutorialBack=back;
    sTutorialRow=0;
    Tb_SetMode(TB_TUTORIAL);
    Snd_PlaySe(1,1);
}

static void Tb_PracticeUpdate(s32 live) {
    Pad *pad=&gPad[0];
    s32 tutorial=sTb->mode==TB_TUTORIAL;
    s32 *cursor=tutorial?&sTutorialRow:&sPracticeRow;
    Ps_Prompt(2,"Back");
    if(!tutorial || *cursor==TUTORIAL_ROWS-1)Ps_Prompt(0,"Confirm");
    if(!live)return;
    Ps_Move(cursor,tutorial?TUTORIAL_ROWS:PRACTICE_ROWS);
    if(pad->gamePressed&PADG_TRIANGLE){
        Tb_SetMode(tutorial?sTutorialBack:TB_HUB);
        Snd_PlaySe(1,2);
        return;
    }
    if(!(pad->gamePressed&PADG_CROSS))return;
    if(!tutorial && *cursor==2){
        Tb_OpenTutorial(TB_TRAINING);
        return;
    }
    if(tutorial && *cursor!=TUTORIAL_ROWS-1)return;
    if(!tutorial && *cursor==0){
        sTb->train=PORT_TBO_NATIVE_TRAINING;
    }else{
        static const TagHealthRule defaultHealth[2][5]={0};
        extern int Port_TagStartTraining(void);
        if(!(tutorial?Port_TagStartOffline(1,2,2,4,1,0,1):Port_TagStartTraining())){
            Tb_Note("Could not start Tag Team.");
            return;
        }
        TagBattle_SetLocalHealth(defaultHealth);
        sTb->train=2;
    }
    Snd_PlaySe(1,1);
    sTb->leaving=1;
    ColorFade_StartOut(0,0,0,20);
}

static void Tb_OpenPrivacy(s32 back,s32 tournament){
    sPrivacyBack=back;
    sPrivacyTournament=tournament;
    sPrivacyRow=0;
    Tb_SetMode(TB_ROOM_PRIVACY);
    Snd_PlaySe(1,1);
}
static void Tb_TagCreate(s32 listed){
    {unsigned long long content=0;s32 offline=getenv("BT4_RENDER_TEST")&&!getenv("BT4_TAG_ONLINE_TEST");
        if(!offline&&(!Tb_Vanilla(0)||Port_TagDataFingerprint(&content)!=1))return;
        Port_TagCPUOptions(sTb->tagCPU,sTb->tagDifficulty);
        if(!Port_TagConnect(offline?NULL:Port_TagEndpoint())){Tb_Note((char*)Port_TagError());return;}
        Port_TagModeOptions(sTb->tagFreeForAll,0);sTb->tagQuick=0;sTb->tagQuickStarted=0;sTb->tagJoin=0;
        if(!offline)Port_TagInitialTeams(sTb->tagLeft,sTb->tagRight);
        {
            extern void Port_TagOpenListedWithRules(int,int,int,const char *,unsigned long long,unsigned,int);
            Port_TagOpenListedWithRules(offline?2:5,sTb->time,offline?0:Tb_TagSetting("tag_net_min_delay",0,0,12),Port_NetNameGet(),content,Tb_TagNetworkRules(),listed);
        }
        if(offline){Port_TagTeams(sTb->tagLeft,sTb->tagRight);if(sTb->tagCPU){s32 i;for(i=1;i<Port_TagSlots();++i)Port_TagSlot(i,1,sTb->tagDifficulty);}}
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_TEST_EMPTY")){s32 i=atoi(getenv("BT4_TAG_TEST_EMPTY"));Port_TagSlot(i,0,sTb->tagDifficulty);}
    Port_SettingSave("tag_team_delay",0);Port_SettingSave("tag_team_left",sTb->tagLeft);Port_SettingSave("tag_team_right",sTb->tagRight);
    Port_SettingSave("tag_team_attacks",sTb->tagAttacks);Port_SettingSave("tag_team_cpu",sTb->tagCPU);
    Port_SettingSave("tag_team_difficulty",sTb->tagDifficulty);Port_SettingsWrite();sTb->tagRoomCur=0;
    Tb_SetMode(TB_TAG_ROOM);
}

static void Tb_PrivacyUpdate(s32 live){
    Pad *pad=&gPad[0];
    Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");
    if(!live)return;
    Ps_Move(&sPrivacyRow,2);
    if(pad->gamePressed&PADG_TRIANGLE){
        Tb_SetMode(sPrivacyBack);Snd_PlaySe(1,2);return;
    }
    if(!(pad->gamePressed&PADG_CROSS))return;
    if(sPrivacyBack==TB_TAG){
        Tb_TagCreate(sPrivacyRow==1);
    }else{
        sTb->lbTournamentRequest=sPrivacyTournament;
        Tb_LobbyCreate(1,sPrivacyRow==1);
    }
}
static void Tb_RoomMenuUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (!live) return;
    if (pad->gamePressed & PADG_TRIANGLE) {
        Tb_SetMode(TB_HUB);
        Snd_PlaySe(1, 2);
        return;
    }
    Ps_Move(&sRoomMenuRow, 2);
    if (!(pad->gamePressed & PADG_CROSS)) return;
    Snd_PlaySe(1, 1);
    if (sRoomMenuRow == 0) {
        memset(&sRooms, 0, sizeof(sRooms));
        sDirectoryRow = sDirectoryTop = 0;
        Tb_SetMode(TB_OPEN_ROOMS);
    } else {
        sTb->tagJoin = 0;
        sTb->code[0] = 0;
        sTb->codeLen = sTb->keyCol = sTb->keyRow = 0;
        Tb_SetMode(TB_JOIN);
    }
}

static void Tb_PublicRoomsUpdate(s32 live){
    Pad *pad=&gPad[0];
    char selected[7]="";
    s32 i, stillListed=0;
    Ps_Prompt(2,"Back");
    if(!live)return;
    if(pad->gamePressed&PADG_TRIANGLE){Tb_SetMode(TB_ROOM_MENU);Snd_PlaySe(1,2);return;}
    if(sDirectoryRow<sRooms.count)Ps_Copy(selected,sRooms.rooms[sDirectoryRow].code,7);
    Port_LobbyDirectory(&sRooms);
    if(!sRooms.count){sDirectoryRow=sDirectoryTop=0;return;}
    if(selected[0])for(i=0;i<sRooms.count;++i)if(!strcmp(selected,sRooms.rooms[i].code)){
        sDirectoryRow=i;stillListed=1;break;
    }
    if(sDirectoryRow>=sRooms.count)sDirectoryRow=sRooms.count-1;
    Ps_Move(&sDirectoryRow,sRooms.count);
    if(sDirectoryRow<sDirectoryTop)sDirectoryTop=sDirectoryRow;
    if(sDirectoryRow>=sDirectoryTop+DIRECTORY_ROWS)sDirectoryTop=sDirectoryRow-DIRECTORY_ROWS+1;
    Ps_Prompt(0,"Join Room");
    if(stillListed&&(pad->gamePressed&PADG_CROSS)){
        const Bt4PublicRoom *r=&sRooms.rooms[sDirectoryRow];
        sTb->tagJoin=r->kind==2;
        Ps_Copy(sTb->code,(char *)r->code,CODE_LEN+1);
        sTb->codeLen=CODE_LEN;sTb->keyCol=sTb->keyRow=0;
        Tb_JoinTry();
    }
}

static void Tb_TagUpdate(s32 live){
    Pad *pad=&gPad[0];s32 dir;
    Ps_Prompt(1,"Tag Team Tutorial");
    if(live&&(pad->gamePressed&PADG_SQUARE)){Tb_OpenTutorial(TB_TAG);return;}
    if(Tb_TagOffline()){Tb_TagOfflineUpdate(live);return;}
    if(!sTb->tagSetup){
        Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");if(!live)return;
        Ps_Move(&sTb->tagCur,3);
        if(pad->gamePressed&PADG_TRIANGLE){if(sTagHomeEntry){sTb->leaving=1;ColorFade_StartOut(0,0,0,20);}else Tb_SetMode(TB_HUB);return;}
        if(!(pad->gamePressed&PADG_CROSS))return;
        if(sTb->tagCur==0){sTb->quickFromTag=1;sTb->queue=2;Tb_QuickStart();return;}
        if(sTb->tagCur==1){sTb->tagSetup=1;sTb->tagCur=0;return;}
        sTb->tagJoin=1;sTb->code[0]=0;sTb->codeLen=sTb->keyCol=sTb->keyRow=0;Tb_SetMode(TB_JOIN);return;
    }
    Ps_Prompt(3,"Change");Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");if(!live)return;
    Tb_TagNetworkMove();dir=Ps_Side();
    if(sTb->tagPreset<2&&(sTb->tagCur==1||sTb->tagCur==2))sTb->tagCur=(pad->gameRepeat&(PADG_UP|PADG_UP2))?0:3;
    if(dir){
        if(sTb->tagCur==0){sTb->tagPreset=Ps_Wrap(sTb->tagPreset+dir,0,3);sTb->tagFreeForAll=sTb->tagPreset==2;if(sTb->tagPreset<3)sTb->tagLeft=sTb->tagRight=sTb->tagPreset==0?2:5;}
        if(sTb->tagCur==1&&sTb->tagPreset>=2)sTb->tagLeft=Ps_Wrap(sTb->tagLeft+dir,1,5);
        if(sTb->tagCur==2&&sTb->tagPreset>=2)sTb->tagRight=Ps_Wrap(sTb->tagRight+dir,1,5);
        if(sTb->tagCur==3){
            sTb->time=Ps_Wrap(sTb->time+dir,0,4);
            Port_SettingSave("tag_team_time",sTb->time);Port_SettingsWrite();
        }
        if(sTb->tagCur==4)sTb->tagCPU=!sTb->tagCPU;
        if(sTb->tagCur==5)sTb->tagDifficulty=Ps_Wrap(sTb->tagDifficulty+dir,0,4);
        Snd_PlaySe(1,0);
    }
    if(pad->gamePressed&PADG_TRIANGLE){sTb->tagSetup=0;sTb->tagCur=1;return;}
    if(!(pad->gamePressed&PADG_CROSS))return;
    if(sTb->tagCur==TAG_NET_BATTLE_RULES){
        sTagConfigRoom=0;sTagSharedCur=0;sTagDetailReturn=TB_TAG_SHARED;Tb_SetMode(TB_TAG_SHARED);return;
    }
    if(sTb->tagCur<6){sTb->tagCur=sTb->tagCur==TAG_NET_DIFFICULTY?TAG_NET_BATTLE_RULES:sTb->tagCur+1;if(sTb->tagPreset<2&&sTb->tagCur==1)sTb->tagCur=3;return;}
    if(sTagHomeEntry&&!Tb_NicknameCanPlay())return;
    if(sTb->tagCur==TAG_NET_QUICK){sTb->quickFromTag=1;sTb->queue=2;Tb_QuickStart();return;}
    if(sTb->tagCur==TAG_NET_JOIN){sTb->tagJoin=1;sTb->code[0]=0;sTb->codeLen=sTb->keyCol=sTb->keyRow=0;Tb_SetMode(TB_JOIN);return;}
    Tb_OpenPrivacy(TB_TAG,0);
}
static void Tb_TagRoomUpdate(s32 live){
    Pad *pad=&gPad[0];s32 dir,local=!strcmp(Port_TagCode(),"LOCAL0");
    Port_TagPoll();
    if(Port_TagError()[0]&&(Port_TagSeat()<0||Port_TagPhase()==6)){
        char why[128];Ps_Copy(why,(char*)Port_TagError(),128);Port_TagClose();
        if(sTb->tagJoin)Tb_SetMode(TB_JOIN);
        else Tb_TagOnlineBack(sTb->tagQuick?TAG_NET_QUICK:TAG_NET_CREATE);
        Tb_Note(why);return;
    }
    if(sTb->tagQuick&&Port_TagPhase()<1){
        Ps_Prompt(2,"Cancel");
        if(live&&(pad->gamePressed&PADG_TRIANGLE)){
            Port_TagClose();Tb_TagOnlineBack(TAG_NET_QUICK);
        }
        return;
    }
    if(sTb->tagQuick&&!sTb->tagQuickStarted&&Port_TagHost()&&Port_TagCanStart()&&Port_TagHumans()==sTb->tagQuick){
        Port_TagCommand(3,0,0);sTb->tagQuickStarted=1;
    }
    if(sTb->tagQuick&&Port_TagPhase()==1){
        /* Quick Match fixes the four human seats. Room editing is reserved
         * for Create Room and cannot replace an admitted entrant with a CPU. */
        Ps_Prompt(2,"Cancel");
        if(live&&(pad->gamePressed&PADG_TRIANGLE)){
            Port_TagClose();Tb_TagOnlineBack(TAG_NET_QUICK);
        }
        return;
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_COOP_TEST")&&Port_TagHost()&&Port_TagPhase()==1&&Port_TagHumans()==2){
        static s32 moved;if(!moved){Port_TagMovePlayer(1,2);moved=1;return;}if(Port_TagCPU(2))return;
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_ONLINE_MOVE_TEST")&&Port_TagHost()&&Port_TagPhase()==1&&Port_TagHumans()==2){
        static s32 moved;if(!moved){Port_TagMovePlayer(0,2);moved=1;return;}if(Port_TagSeat()!=2)return;
    }
    if(!sTb->tagQuick&&getenv("BT4_TAG_DRAFT_TEST")&&(!getenv("BT4_TAG_ONLINE_TEST")||Port_TagHumans()>=(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_TEST_MIN_HUMANS")?atoi(getenv("BT4_TAG_TEST_MIN_HUMANS")):2))&&!getenv("BT4_TAG_VIDEO_TEST")&&!getenv("BT4_TAG_LOBBY_PREVIEW")&&!getenv("BT4_TAG_LOBBY_TEST")&&(!getenv("BT4_TAG_NET_RULE_UI_TEST")||sTagNetworkRuleUiDone)&&!sTb->tagTestSent&&Port_TagHost()&&Port_TagCanStart()){
        Port_TagCommand(3,0,0);sTb->tagTestSent=1;}
    s32 cpuSelected=Port_TagHost()&&!sTb->tagRoomAction&&sTb->tagMoving<0&&Port_TagCPU(sTb->tagRoomCur);
    Ps_Prompt(0,Port_TagHost()?(sTb->tagMoving>=0?"Move Here":sTb->tagRoomAction?"Confirm":cpuSelected?"Remove CPU":Port_TagPlayerName(sTb->tagRoomCur)[0]?"Move player":"Add CPU"):"Copy code");
    if(cpuSelected)Ps_Prompt(4,"CPU Difficulty");
    else if(!local&&sTb->tagMoving<0)Ps_Prompt(4,"Chat");
    if(Port_TagHost())Ps_Prompt(2,sTb->tagMoving>=0?"Cancel":"Close room");
    if(Port_TagHost()&&Port_TagCanStart())Ps_Prompt(7,"Start");
    if(!sTb->tagQuick&&Port_TagPhase()==1)Ps_Prompt(1,"Tag Team Settings");
    if(!live)return;
    if(!sTagNetworkRuleUiDone&&Port_TagHumans()>=2&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_NET_RULE_UI_TEST")){
        static s32 tick;if(++tick==12)pad->gamePressed=PADG_SQUARE;
    }
    if(!sTb->tagQuick&&Port_TagPhase()==1&&(pad->gamePressed&PADG_SQUARE)){
        sTagConfigRoom=1;sTagSharedCur=0;sTagDetailReturn=TB_TAG_SHARED;
        sTb->tagLeft=Port_TagTeamSlots(0);sTb->tagRight=Port_TagTeamSlots(1);
        Tb_SetMode(getenv("BT4_TAG_NET_RULE_UI_TEST")?TB_TAG_BATTLE_RULES:TB_TAG_SHARED);sTagBattleRuleReturn=TB_TAG_ROOM;Snd_PlaySe(1,1);return;
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_LOBBY_TEST")&&Port_TagPhase()==1){
        static s32 tick;++tick;
        if(tick==20)pad->gameRepeat=PADG_DOWN;
        if(tick==40)pad->gamePressed=PADG_CROSS;
        if(tick==60)pad->gameRepeat=PADG_RIGHT;
        if(tick==80)pad->gamePressed=PADG_R1;
        if(tick==100){fprintf(stderr,"tag lobby fixture: count=%d slot2cpu=%d slot3difficulty=%d selected=%d\n",Port_TagCount(),Port_TagCPU(2),Port_TagDifficulty(3),sTb->tagRoomCur);pad->gamePressed=PADG_SQUARE;}
    }
    if(Port_TagPhase()==2&&Port_TagSeat()>=0&&!Port_TagDraftPending()){sTb->train=2;sTb->leaving=1;ColorFade_StartOut(0,0,0,0x14);return;}
    if(!local&&!cpuSelected&&sTb->tagMoving<0&&(pad->gamePressed&PADG_CIRCLE)&&!sTb->tagChatTyping){sTb->tagChatTyping=1;sTb->tagChatLen=0;sTb->tagChat[0]=0;Port_TextMode(1);return;}
    if(sTb->tagChatTyping){s32 c;Ps_PromptsClear();Ps_Prompt(2,"Close");while((c=Port_TextRead())!=0){
        if(c==13){Port_TagChatSend(sTb->tagChat);sTb->tagChatTyping=0;Port_TextMode(0);}
        else if(c==27){sTb->tagChatTyping=0;Port_TextMode(0);}
        else if(c==8){if(sTb->tagChatLen)sTb->tagChat[--sTb->tagChatLen]=0;}
        else if(c>=32&&c<127&&sTb->tagChatLen<150){sTb->tagChat[sTb->tagChatLen++]=c;sTb->tagChat[sTb->tagChatLen]=0;}}
        if(pad->gamePressed&PADG_TRIANGLE){sTb->tagChatTyping=0;Port_TextMode(0);}return;
    }
    if(Port_TagHost()){
        if(sTb->tagRoomAction){
            if(pad->gamePressed&PADG_CROSS){
                if(Port_TagCanStart())Port_TagCommand(3,0,0);else Tb_Note("EACH TEAM NEEDS AT LEAST ONE FIGHTER.");
                return;
            }
            if(pad->gameRepeat&(PADG_UP|PADG_DOWN)){sTb->tagRoomAction=0;Snd_PlaySe(1,0);return;}
        }else if(sTb->tagMoving<0&&(pad->gameRepeat&PADG_DOWN)&&Port_TagTeamIndex(sTb->tagRoomCur)==Port_TagTeamSlots(Port_TagTeam(sTb->tagRoomCur))-1){
            sTb->tagRoomAction=1;Snd_PlaySe(1,0);return;
        }
        s32 old=sTb->tagRoomCur,team=Port_TagTeam(old),row=Port_TagTeamIndex(old),i,next=old;
        if(pad->gameRepeat&(PADG_UP|PADG_DOWN)){
            s32 rows=Port_TagTeamSlots(team),wanted=Ps_Wrap(row+((pad->gameRepeat&PADG_UP)?-1:1),0,rows-1);
            for(i=0;i<Port_TagSlots();++i)if(Port_TagTeam(i)==team&&Port_TagTeamIndex(i)==wanted)next=i;
        }
        if(pad->gameRepeat&(PADG_LEFT|PADG_RIGHT)){
            s32 rows=Port_TagTeamSlots(1-team),wanted=row<rows?row:rows-1;
            for(i=0;i<Port_TagSlots();++i)if(Port_TagTeam(i)!=team&&Port_TagTeamIndex(i)==wanted)next=i;
        }
        sTb->tagRoomCur=next;if(next!=old)Snd_PlaySe(1,0);
        if(pad->gamePressed&PADG_CROSS){
            if(sTb->tagMoving>=0){if(Port_TagMovePlayer(sTb->tagMoving,next))Snd_PlaySe(1,1);sTb->tagMoving=-1;}
            else if(Port_TagPlayerName(next)[0]&&!Port_TagCPU(next)){sTb->tagMoving=next;}
            else if(Port_TagSlot(next,!Port_TagCPU(next),sTb->tagDifficulty))Snd_PlaySe(1,1);
        }
        dir=(pad->gamePressed&PADG_R1)||(cpuSelected&&next==old&&(pad->gamePressed&PADG_CIRCLE))?1:(pad->gamePressed&PADG_L1)?-1:0;
        if(dir&&Port_TagCPU(next)){Port_TagSlot(next,1,Ps_Wrap(Port_TagDifficulty(next)+dir,0,4));Snd_PlaySe(1,0);}
    }else if(pad->gamePressed&PADG_CROSS){if(Port_TagCopyCode())Tb_Note("ROOM CODE COPIED.");}
    if(!local&&(pad->gamePressed&PADG_SELECT)){if(Port_TagCopyCode())Tb_Note("ROOM CODE COPIED.");}
    if(Port_TagError()[0])Tb_Note((char*)Port_TagError());
    if((pad->gamePressed&((sTb->tagQuick?PADG_SQUARE:0)|PADG_START))&&Port_TagHost()){
        if(Port_TagCanStart())Port_TagCommand(3,0,0);else Tb_Note("EACH TEAM NEEDS AT LEAST ONE FIGHTER.");}
    if(pad->gamePressed&PADG_TRIANGLE){if(sTb->tagMoving>=0){sTb->tagMoving=-1;return;}if(Port_TagHost()){Port_TagClose();Tb_TagOnlineBack(sTb->tagJoin?TAG_NET_JOIN:TAG_NET_CREATE);}}
}
/* ---------------------------------------------------------------------------------------------- the hub */
static void Tb_OpenName(s32 required) {
    const char *current = Port_NetNameGet();
    Ps_Copy(sTb->typed, required ? "" : current, 20);
    sTb->typedLen = Ps_Len(sTb->typed);
    sTb->nicknameRequired = required;
    sTb->nicknameSaving = 0;
    sTb->keyRow = sTb->keyCol = 0;
    Tb_SetMode(TB_NAME);
}

static s32 sOnlineRule,sBanAction,sRankedPointsFilter,sRankedRegionFilter=1;
static s32 sRankedTopFighter=-1;
static s32 sRankedQueueFighter=-1;
static s32 sRankedRoster[250], sRankedRosterCount, sRankedPick, sRankedPreviewOpen;
static s32 sRankedScrollDirection, sRankedScrollFrames, sRankedPreviewAfter;
static char *sRankedRatings[]={"Similar points","Higher points","No limit"};
static const char *const sOnlineRules[][2]={
    {"No cheating.","Mods, trainers, hex editing, macros or modified saves in online play result in a permanent ban from online services."},
    {"No bug abuse.","Exploiting glitches for advantage is treated as cheating. Report bugs so they can be fixed."},
    {"No connection manipulation.","Lag switching is prohibited and intentional disconnects count as losses."},
    {"Fair play.","Win-trading, boosting and rank manipulation are prohibited."},
    {"Respect opponents.","Harassment through emotes, taunts or messages is handled under the same standards as the server."},
    {"Appropriate identity.","Player names must not contain offensive content or impersonate staff or other players."},
    {"One account per player.","Alternate accounts used for evasion or matchmaking abuse are prohibited."},
    {"Enforcement.","Violations can result in a warning, mute, kick, suspension or ban, depending on severity. Cheating always results in a permanent ban."},
};
#define ONLINE_RULE_COUNT ((s32)(sizeof(sOnlineRules) / sizeof(sOnlineRules[0])))
static char *sBanActions[]={"Go to Discord","Exit Online"};

static void Tb_OnlinePolicyUpdate(s32 live) {
    Ps_Prompt(2,"Back");
    if(!live)return;
    if(sTb->mode==TB_ONLINE_RULES){
        sOnlineRule = Ps_Wrap(sOnlineRule, 0, ONLINE_RULE_COUNT - 1);
        Ps_Move(&sOnlineRule, ONLINE_RULE_COUNT);
        if(Ps_Side())sOnlineRule=Ps_Wrap(sOnlineRule+Ps_Side(),0,ONLINE_RULE_COUNT - 1);
        if(gPad[0].gamePressed&(PADG_TRIANGLE|PADG_CIRCLE))Tb_SetMode(TB_HUB);
        return;
    }
    Ps_Prompt(0,"Enter");
    Ps_Move(&sBanAction,2);
    if((gPad[0].gamePressed&PADG_CROSS)&&sBanAction==0){PortTbo_OpenCommunity();return;}
    if((gPad[0].gamePressed&(PADG_TRIANGLE|PADG_CIRCLE))||
        ((gPad[0].gamePressed&PADG_CROSS)&&sBanAction==1)){
        sTb->train=0;
        sTb->leaving=1;
        ColorFade_StartOut(0,0,0,20);
    }
}

static s32 Tb_NicknameCanPlay(void) {
    if (getenv("BT4_RENDER_TEST") || sTb->nicknameState == BT4_NICKNAME_READY ||
        sTb->nicknameState == BT4_NICKNAME_DISABLED || sTb->nicknameState == BT4_NICKNAME_OPTIONAL) return 1;
    if(sTb->nicknameState==BT4_NICKNAME_BANNED){sBanAction=0;Tb_SetMode(TB_BANNED);return 0;}
    if (sTb->nicknameState == BT4_NICKNAME_UNAVAILABLE) {
        Port_OnlineNicknameBegin();
        Tb_Note("Could not verify your nickname. Try again.");
    } else {
        Tb_Note("Checking your online nickname...");
    }
    return 0;
}

static void Tb_OpenLogin(s32 returnMode) {
    const char *name = Port_NetNameGet();
    Bt4OnlineLogin_Cancel();
    sTb->loginReturn = returnMode;
    sTb->loginOpen = 1;
    sTb->loginRow = 0;
    if (strcmp(name, "Player")) Ps_Copy(sTb->loginName, name, sizeof(sTb->loginName));
    Tb_SetMode(TB_HUB);
    if (!getenv("BT4_RENDER_TEST")) Bt4OnlineLogin_Start(BT4_ACCOUNT_RESUME, "", "");
}

static void Tb_LoginErase(char *text, size_t size) {
    volatile char *buffer = text;
    while (size--) *buffer++ = 0;
}

static void Tb_LoginDone(void) {
    sTb->loginOpen = 0;
    sTb->loginField = 0;
    sTb->loginReady = 1;
    Tb_SetMode(sTb->loginReturn);
    Tb_LoginErase(sTb->loginPassword, sizeof(sTb->loginPassword));
    if (!getenv("BT4_RENDER_TEST")) Port_OnlineNicknameBegin();
}

static void Tb_LoginEdit(s32 field) {
    sTb->loginField = field;
    sTb->typedLen = Ps_Len(field == 1 ? sTb->loginName : sTb->loginPassword);
    memcpy(sTb->typed, field == 1 ? sTb->loginName : sTb->loginPassword, sTb->typedLen + 1);
    sTb->keyRow = sTb->keyCol = sTb->lower = 0;
    Tb_SetMode(TB_NAME);
}

static void Tb_LoginUpdate(s32 live) {
    extern void Port_MouseState(s32 *out);
    s32 mouse[5], clicked, x, y, activate;
    const s32 status = Bt4OnlineLogin_Status();
    const u32 pressed = gPad[0].gamePressed;
    if (!live) return;
    if (status == BT4_ONLINE_LOGIN_DONE) {
        Bt4OnlineLogin_Cancel();
        Tb_LoginDone();
        return;
    }
    if (pressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Bt4OnlineLogin_Cancel();
        Tb_LoginErase(sTb->loginPassword, sizeof(sTb->loginPassword));
        if (status != BT4_ONLINE_LOGIN_PENDING) {
            if (sTb->loginReturn == TB_TAG) {
                sTb->loginOpen = 0;
                Tb_TagSection(TAG_LOCAL);
            } else {
                sTb->leaving = 1;
                ColorFade_StartOut(0, 0, 0, 20);
            }
        }
        return;
    }
    if (status == BT4_ONLINE_LOGIN_PENDING || status == BT4_ONLINE_LOGIN_CHECKING) return;
    Ps_Move(&sTb->loginRow, 6);
    Port_MouseState(mouse);
    clicked = (mouse[2] & 1) && !sTb->loginMouse;
    sTb->loginMouse = mouse[2] & 1;
    x = mouse[0] * 512 / 10000;
    y = mouse[1] * 448 / 10000;
    activate = (pressed & PADG_CROSS) != 0;
    if (clicked && x >= 105 && x <= 407 && y >= 145 && y < 355 && (y - 145) % 35 < 30) {
        sTb->loginRow = (y - 145) / 35;
        activate = 1;
    }
    if (!activate) return;
    Snd_PlaySe(1, 1);
    if (sTb->loginRow < 2) {
        Tb_LoginEdit(sTb->loginRow + 1);
        return;
    }
    if (sTb->loginRow == 4) {
        Tb_LoginErase(sTb->loginPassword, sizeof(sTb->loginPassword));
        Bt4OnlineLogin_Start(BT4_ACCOUNT_GUEST, "", "");
        return;
    }
    if (sTb->loginRow == 5) {
        PortTbo_OpenCommunity();
        return;
    }
    if (!*sTb->loginName) { sTb->loginRow = 0; Tb_LoginEdit(1); return; }
    if (Ps_Len(sTb->loginPassword) < 8) { sTb->loginRow = 1; Tb_LoginEdit(2); return; }
    Bt4OnlineLogin_Start(sTb->loginRow == 2 ? BT4_ACCOUNT_SIGN_IN : BT4_ACCOUNT_REGISTER,
                         sTb->loginName, sTb->loginPassword);
    Tb_LoginErase(sTb->loginPassword, sizeof(sTb->loginPassword));
}

static void Tb_HubUpdate(s32 live) {
    Pad *pad = &gPad[0];
    int min = 0;
    int latest = 0;

    if (sTb->loginOpen) {
        Tb_LoginUpdate(live);
        return;
    }
    if (!sTb->oldTold && Port_LobbyRelease(&min, &latest) < min) { /* (the service's answer to hello: PortTbo_Run) */
        sTb->oldTold = 1;
        Tb_Say("Update available. Online servers are unreachable until you update.");
    }

    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    if (PortTbo_CommunityTake() || (pad->gamePressed & PADG_SELECT)) {
        if (getenv("BT4_RENDER_TEST") && getenv("BT4_TBO_COMMUNITY_INPUT_TEST"))
            fprintf(stderr, "bt4 community: select=%d\n", (pad->gamePressed & PADG_SELECT) != 0);
        Snd_PlaySe(1, 1);
        PortTbo_OpenCommunity();
        return;
    }
    Ps_Move(&sTb->hubCur, HUB_COUNT);
    if (pad->gamePressed & PADG_CROSS) {
        if(sTb->hubCur==HUB_ONLINE_RULES){
            sOnlineRule=0;Tb_SetMode(TB_ONLINE_RULES);Snd_PlaySe(1,1);return;
        }
        if (sTb->hubCur != HUB_RANKED && sTb->hubCur != HUB_PROFILE && sTb->hubCur != HUB_TRAINING && !Tb_NicknameCanPlay()) return;
        switch (sTb->hubCur) {
        case HUB_QUICK:
            Snd_PlaySe(1, 1);
            sTb->quickFromTag=0;sTb->queue=Port_Setting("tbo_queue",0)==1;
            sTb->qkCur = 2;
            sTb->asked = sTb->frames - 100000;
            Tb_SetMode(TB_QUICK);
            break;
        case HUB_CREATE:
            Snd_PlaySe(1, 1);
            sTb->crCur = CR_OPEN;
            Tb_SetMode(TB_CREATE);
            break;
        case HUB_RANKED:
            Snd_PlaySe(1, 1);
            sTb->rankedCur = 0;
            sTb->rankedPage = 0;
            if(!getenv("BT4_RENDER_TEST"))Port_RankedRefresh(1);
            Tb_SetMode(TB_RANKED);
            break;
        case HUB_ROOMS:
            sRoomMenuRow = 0;
            Tb_SetMode(TB_ROOM_MENU);
            Snd_PlaySe(1, 1);
            break;
        case HUB_TAG:
#ifdef BT4_TAG_TEAM_EXPANDED
            sTb->train=PORT_TBO_OPEN_TAG;
            sTb->leaving=1;
            ColorFade_StartOut(0,0,0,20);
            Snd_PlaySe(1,1);
#else
            sTb->tagCur = 0; sTb->tagJoin = 0;sTb->tagSetup=0;
            Snd_PlaySe(1, 1); Tb_SetMode(TB_TAG);
#endif
            break;
        case HUB_TOURNAMENT:
            Tb_OpenPrivacy(TB_HUB,1);break;
        case HUB_TRAINING:
            sPracticeRow=0;
            Tb_SetMode(TB_TRAINING);
            Snd_PlaySe(1,1);
            break;
        case HUB_PROFILE:
            Snd_PlaySe(1, 1);
            sTb->prCur = 0;
            Tb_SetMode(TB_PROFILE);
            break;
        case HUB_DIOS_TUBE:
            sDiosTubeRow=0;
            sDiosTubeFetching=0;
            Tb_SetMode(TB_DIOS_TUBE);
            if(!getenv("BT4_RENDER_TEST"))
                Port_DiosTubeCatalog(&sDiosTubeCatalog,1);
            Snd_PlaySe(1,1);
            break;
        default:
            Snd_PlaySe(1, 2);
            Tb_Note("THIS ONLINE OPTION IS UNAVAILABLE.");
            break;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        sTb->leaving = 1;
        ColorFade_StartOut(0, 0, 0, 0x14);
    }
}

/* Ranked uses one scored battle per individual match. */
static char *sTbRankedActions[4] = {"Find Ranked Match", "Global Top", "How Ranked Works", "Fighter Mastery"};
static s32 Tb_RankedFighterName(s32 id, char name[48]) {
    extern int Port_CachedFighterName(int id, char *out, int cap);
    if (id >= 161 && id <= 164) return 0;
    if (Port_CachedFighterName(id, name, 48) && name[0] && strcmp(name, "-")) return 1;
    if (id >= 0 && id < TB_FIGHTERS) { Ps_Copy(name, Tb_Fighter(id), 48); return 1; }
    return 0;
}
static s32 Tb_RankedCycleFighter(s32 id, s32 step) {
    if (!sRankedRosterCount) return -1;
    for (s32 i = 0; i < sRankedRosterCount; ++i) {
        if (sRankedRoster[i] == id)
            return sRankedRoster[Ps_Wrap(i + step, 0, sRankedRosterCount - 1)];
    }
    return sRankedRoster[0];
}

static void Tb_RankedLoadRoster(const void *raw) {
    const MChrCell *cells = raw ? (const MChrCell *)((const u8 *)raw + 16) : NULL;
    const s32 count = raw ? *(const s32 *)raw : 0;
    u8 used[250] = {0};
    sRankedRosterCount = 0;
    if (count < 1 || count > 250) return;
    for (s32 i = 0; i < count; ++i) {
        const MChrCell *cell = &cells[i];
        const s32 forms = cell->formCount;
        if (forms < 0 || forms > 7) continue;
        for (s32 form = 0; form < (forms ? forms : 1); ++form) {
            const s32 id = forms ? cell->form[form] : cell->id;
            char name[48];
            if (id >= 0 && id < 250 && !used[id] && Tb_RankedFighterName(id, name) &&
                strcmp(name, "Apioman") && strcmp(name, "Apio Man")) {
                used[id] = 1;
                sRankedRoster[sRankedRosterCount++] = id;
            }
        }
    }
}

static void Tb_RankedEnsureRoster(void) {
    if (sRankedRosterCount) return;
    for (s32 id = 0; id < TB_FIGHTERS; ++id) {
        char name[48];
        if (id == MCHR_RANDOM || id == MCHR_LOCKED || id == MCHR_CUSTOM || id == MCHR_EMPTY) continue;
        if (Tb_RankedFighterName(id, name) && name[0] && strcmp(name, "-") &&
            strcmp(name, "Apioman") && strcmp(name, "Apio Man"))
            sRankedRoster[sRankedRosterCount++] = id;
    }
}

static void Tb_RankedClosePreview(void) {
    if (!sRankedPreviewOpen) return;
    Mm_ViewClose();
    sRankedPreviewOpen = 0;
}
static void Tb_RankedStart(void){
    Bt4RankedView view={0};s32 state;
    Port_RankedView(&view);
    if(!Tb_NicknameCanPlay())return;
    if(!view.state){Tb_Say("Loading Ranked status...");return;}
    if(view.state!=1){Tb_Say("Ranked is temporarily unavailable. Please try again later.");return;}
    if(!Tb_Vanilla(1))return;
    Port_NetSpeedSet(Port_NetSpeedStandard());
    Port_NetRulesSet(0,0,3); // 240-second individual matches
    Port_NetAutomaticOptions();
    Port_RankedSearchFilter(sRankedPointsFilter,sRankedRegionFilter);
    Port_LobbyQuickArea("any");Port_RankedSetFighter(-1);Port_RankedSearch(1);
    state=Port_LobbyStartQuick(0);
    if(state<0){Port_RankedSearch(0);Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");return;}
    sTb->host=2;sTb->waitFrom=sTb->frames;sTb->found=0;sTb->waitBack=TB_RANKED;
    Tb_SetMode(TB_WAIT);
}
static void Tb_RankedUpdate(s32 live) {
    Pad *pad = &gPad[0];
    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (!live) return;
    if (pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Snd_PlaySe(1, 2);
        if (sTb->rankedPage) {
            Tb_RankedClosePreview();
            sTb->rankedPage = 0;
            sRankedTopFighter = -1;
            Port_RankedTopFighter(-1);
        }
        else Tb_SetMode(TB_HUB);
        return;
    }
    if (sTb->rankedPage) {
        if (sTb->rankedPage == 3) {
            if (!sRankedRosterCount) return;
            const u32 up = PADG_UP | PADG_UP2, down = PADG_DOWN | PADG_DOWN2;
            const s32 direction = (pad->gameHeld & down ? 1 : 0) - (pad->gameHeld & up ? 1 : 0);
            const s32 page = (pad->gamePressed & PADG_R1 ? 1 : 0) - (pad->gamePressed & PADG_L1 ? 1 : 0);
            if (!direction || direction != sRankedScrollDirection)
                sRankedScrollFrames = 0;
            else if (sRankedScrollFrames >= 15)
                sRankedScrollFrames = 12;
            else
                sRankedScrollFrames++;
            sRankedScrollDirection = direction;
            const s32 step = page ? page * 5 : direction && (sRankedScrollFrames == 0 || sRankedScrollFrames == 12) ? direction : 0;
            if (step) {
                sRankedPick = (sRankedPick + step % sRankedRosterCount + sRankedRosterCount) % sRankedRosterCount;
                sRankedPreviewAfter = sTb->frames + 6;
                Snd_PlaySe(1, 0);
            }
            sRankedQueueFighter = sRankedRoster[sRankedPick];
            return;
        }
        if(sTb->rankedPage==1){
            Ps_Prompt(3,"Change");
            if (Port_RankedMasteryAvailable()) {
                Ps_Prompt(1, sRankedTopFighter < 0 ? "Fighter rankings" : "Global Top");
                const s32 step = (pad->gamePressed & PADG_R1) ? 1 : (pad->gamePressed & PADG_L1) ? -1 : 0;
                if (pad->gamePressed & PADG_SQUARE)
                    sRankedTopFighter = sRankedTopFighter < 0 && sRankedRosterCount ? sRankedRoster[0] : -1;
                else if (step && sRankedTopFighter >= 0) sRankedTopFighter = Tb_RankedCycleFighter(sRankedTopFighter, step);
                Port_RankedTopFighter(sRankedTopFighter);
                Port_RankedRefresh(0);
            }
            if(Ps_Side()) {Port_RankedPage(Ps_Side());Snd_PlaySe(1,0);}
        }
        return;
    }
    Bt4RankedView filters={0};
    Port_RankedView(&filters);
    if(filters.rankedV2){
        Ps_Prompt(3,"Change");
        if((gPad[0].gamePressed&PADG_L1)||(gPad[0].gamePressed&PADG_R1))
            sRankedRegionFilter=!sRankedRegionFilter;
        if(Ps_Side())sRankedPointsFilter=Ps_Wrap(sRankedPointsFilter+Ps_Side(),0,2);
    }
    Ps_Move(&sTb->rankedCur, 4);
    if (pad->gamePressed & PADG_CROSS) {
        if (!sTb->rankedCur) {
            Snd_PlaySe(1, 1);
            Tb_RankedStart();
        } else if (sTb->rankedCur == 3) {
            Tb_RankedEnsureRoster();
            if (sRankedRosterCount) {
                Snd_PlaySe(1, 1);
                sRankedPick = Ps_Wrap(sRankedPick, 0, sRankedRosterCount - 1);
                sRankedQueueFighter = sRankedRoster[sRankedPick];
                sRankedScrollFrames = sRankedScrollDirection = 0;
                sRankedPreviewAfter = sTb->frames;
                sTb->rankedPage = 3;
            } else {
                Snd_PlaySe(1, 2);
            }
        } else {
            Snd_PlaySe(1, 1);
            sTb->rankedPage = sTb->rankedCur;
            if(sTb->rankedPage==1){
                Port_RankedPage(0);
                if(!getenv("BT4_RENDER_TEST"))Port_RankedRefresh(0);
            }
        }
    }
}

/* ---------------------------------------------------------------------------------------------- New Lobby */
/* Two ways to open a lobby: Open Lobby (a code from the matchmaking service, for the others' Join) and Host by
   Address (on this PC's port, for their Join by Address). Its rules are set on its page; it begins with the last
   ones its owner set there. */
static void Tb_CreateUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 side;

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->crCur == CR_OPEN ? "Create Room" : "Next");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    Ps_Move(&sTb->crCur, CR_COUNT);
    side = Ps_Side();
    if (sTb->crCur == CR_ADDR && (pad->gameRepeat & (PADG_R1 | PADG_L1))) { /* the port in hundreds */
        side = (pad->gameRepeat & PADG_R1) ? 100 : -100;
    }
    if (side != 0 && sTb->crCur == CR_ADDR) {
        sTb->port = Ps_Wrap(sTb->port + side, 1024, 65535);
        Snd_PlaySe(1, 0);
    } else if(side) {
        switch(sTb->crCur){
        case CR_METHOD:sTb->createAddress=!sTb->createAddress;break;
        case CR_BATTLE:sTb->battle=Ps_Wrap(sTb->battle+side,0,4);break;
        case CR_TIME:sTb->time=Ps_Wrap(sTb->time+side,0,4);break;
        case CR_SPEED:sTb->speed=Ps_Wrap(sTb->speed+side,100,150);break;
        case CR_ROLL:if(Port_RollCan()){sTb->roll=Ps_Wrap(sTb->roll+side*2,0,10);if(sTb->roll==10)sTb->delay=-1;}break;
        case CR_DELAY:sTb->delay=Ps_Wrap(sTb->delay+side,-1,6);break;
        }
        Snd_PlaySe(1,0);
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        if(sTb->crCur==CR_HP&&!(pad->gamePressed&PADG_START)){
            sHp35Editor=sTb->battle>1?2:sTb->battle;sTagConfigRoom=0;sTagFighterPage=0;
            sTb->tagLeft=sTb->tagRight=sTb->battle?5:1;sTagHealthSlot=sTagHealthRow=0;sTagHealthStep=3;
            sTagDetailReturn=TB_CREATE;Tb_TagHealthSettings(0);Tb_SetMode(TB_TAG_HEALTH);
        }else if(sTb->crCur==CR_OPEN || (pad->gamePressed&PADG_START)){
            sTb->lbTournamentRequest=0;
            if(sTb->createAddress)Tb_LobbyCreate(0,0);
            else Tb_OpenPrivacy(TB_CREATE,0);
        }
        else {sTb->crCur=(sTb->crCur+1)%CR_COUNT;Snd_PlaySe(1,0);}
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SaveChoices();
        Tb_SetMode(TB_HUB);
    }
}

/* ---------------------------------------------------------------------------------------------- the keypads */
/* A pad keypad: rows of nine keys and, under them, a row of wide buttons, each over a run of the columns. Up / down
   / left / right move, cross presses; circle switches the PC keyboard to typing and back. */
static const TbKeyBtn sTagJoinBtn[3]={{"DELETE",0,2,TB_KEY_DELETE},{"PASTE",3,5,TB_KEY_PASTE},{"JOIN",6,8,TB_KEY_OK}};
static const TbKeyBtn sTbJoinBtn[4] = {{"DELETE", 0, 2, TB_KEY_DELETE, 0}, {"PASTE", 3, 5, TB_KEY_PASTE, 0}, {"JOIN", 6, 8, TB_KEY_OK, 0}, {"BY ADDRESS", 0, 8, TB_KEY_ADDR, 1}};
static const TbKeyBtn sTbNameBtn[4] = {{"Aa", 0, 1, TB_KEY_CASE}, {"SPACE", 2, 4, TB_KEY_SPACE}, {"DELETE", 5, 6, TB_KEY_DELETE}, {"DONE", 7, 8, TB_KEY_OK}};
#define NAME_ROWS 5
static char sTbNameKeys[2][NAME_ROWS][KEY_COLS + 1] = {{"ABCDEFGHI", "JKLMNOPQR", "STUVWXYZ0", "123456789", "-_.!?#&*+"},
                                                     {"abcdefghi", "jklmnopqr", "stuvwxyz0", "123456789", "-_.!?#&*+"}};

/* A keypad can have more than one row of buttons. */
static s32 Tb_BtnRows(const TbKeyBtn *b, s32 nb) {
    s32 rows = 1, k;
    for (k = 0; k < nb; k++) if (b[k].row + 1 > rows) rows = b[k].row + 1;
    return rows;
}
static s32 Tb_BtnAt(const TbKeyBtn *b, s32 nb, s32 row, s32 col) {
    s32 first = -1, k;
    for (k = 0; k < nb; k++) {
        if (b[k].row != row) continue;
        if (first < 0) first = k;
        if (col >= b[k].c0 && col <= b[k].c1) return k;
    }
    return first < 0 ? 0 : first;
}
static s32 Tb_BtnStep(const TbKeyBtn *b, s32 nb, s32 k, s32 dir) {
    s32 j = k;
    do { j = (j + dir + nb) % nb; } while (b[j].row != b[k].row);
    return j;
}
/* Returns 0, a key's letter, or -(TB_KEY_) for a button. */
static s32 Tb_PadUpdate(s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb) {
    Pad *pad = &gPad[0];
    s32 all = rows + Tb_BtnRows(b, nb), dir = 0;
    if (sTb->keyRow >= rows) {
        s32 k = Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol);
        if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
            sTb->keyCol = b[Tb_BtnStep(b, nb, k, 1)].c0; Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
            sTb->keyCol = b[Tb_BtnStep(b, nb, k, -1)].c0; Snd_PlaySe(1, 0);
        }
    } else if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
        sTb->keyCol = (sTb->keyCol + 1) % KEY_COLS; dir = 1; Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
        sTb->keyCol = (sTb->keyCol + KEY_COLS - 1) % KEY_COLS; dir = -1; Snd_PlaySe(1, 0);
    }
    if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
        sTb->keyRow = (sTb->keyRow + 1) % all; Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
        sTb->keyRow = (sTb->keyRow + all - 1) % all; Snd_PlaySe(1, 0);
    }
    if (sTb->keyRow >= rows) sTb->keyCol = b[Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol)].c0;
    else {
        s32 n;
        for (n = 0; n < KEY_COLS && keys[sTb->keyRow][sTb->keyCol] == ' '; n++)
            sTb->keyCol = dir > 0 ? (sTb->keyCol + 1) % KEY_COLS : sTb->keyCol > 0 ? sTb->keyCol - 1 : KEY_COLS - 1;
    }
    if (pad->gamePressed & PADG_CROSS)
        return sTb->keyRow < rows ? (u8)keys[sTb->keyRow][sTb->keyCol] : -b[Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol)].act;
    return 0;
}

/* Draws a keypad at (x, y): its keys, the cursor and the buttons' row. */
static void Tb_Keypad(f32 x, f32 y, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb, f32 step) {
    char one[2] = {0, 0};
    s32 r;
    s32 c;
    s32 k;
    f32 by = y + step * (f32)rows + 4.0f;

    for (r = 0; r < rows; r++) {
        for (c = 0; c < KEY_COLS; c++) {
            f32 kx = x + 36.0f * (f32)c;
            f32 ky = y + step * (f32)r;
            s32 on = r == sTb->keyRow && c == sTb->keyCol;

            if (on) {
                Tb_TagButton(TBO_KIT_SEL, kx - 2.0f, ky - 2.0f, kx + 34.0f, ky + 30.0f, 0x80);
            } else {
                Tb_TagButton(TBO_KIT_BAR, kx, ky, kx + 32.0f, ky + 28.0f, 0x80);
            }
            one[0] = keys[r][c];
            Ps_Align(1);
            Ps_Text(kx + 16.0f, Ps_TextTop(ky + 14.0f, 0.72f), one, 0.72f, 0.0f, on ? 1 : 0);
            Ps_Align(0);
        }
    }
    for (k = 0; k < nb; k++) {
        f32 x0 = x + 36.0f * (f32)b[k].c0;
        f32 x1 = x + 36.0f * (f32)b[k].c1 + 32.0f;
        f32 y0 = by + step * (f32)b[k].row;
        s32 on = sTb->keyRow == rows + b[k].row && sTb->keyCol >= b[k].c0 && sTb->keyCol <= b[k].c1;

        /* (JOIN and DONE as the others: gold is the one the cursor is on) */
        Tb_TagButton(on ? TBO_KIT_SEL : TBO_KIT_BAR, x0, y0, x1, y0 + 28.0f, 0x80);
        Ps_Align(1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(y0 + 14.0f, 0.6f), b[k].label, 0.6f, x1 - x0 - 12.0f, on ? 1 : 0);
        Ps_Align(0);
    }
}

/* ---------------------------------------------------------------------------------------------- Join */
static void Tb_CodeAdd(s32 c) {
    if (c >= 'a' && c <= 'z') {
        c -= 'a' - 'A';
    }
    if (((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) && sTb->codeLen < CODE_LEN) {
        sTb->code[sTb->codeLen++] = (char)c;
        sTb->code[sTb->codeLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_CodeBack(void) {
    if (sTb->codeLen > 0) {
        sTb->code[--sTb->codeLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_JoinTry(void) {
    if (sTb->codeLen == CODE_LEN) {
        Snd_PlaySe(1, 1);
        if (sTb->tagJoin) {
            if (!Port_TagJoinCode(sTb->code)) { Tb_Note((char *)Port_TagError()); return; }
            sTb->tagRoomCur=0;sTb->tagMoving=-1;sTb->tagChatTyping=0;
            Tb_SetMode(TB_TAG_ROOM);
        } else Tb_BeginSearch();
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note(sTb->tagJoin?"ROOM CODES HAVE SIX CHARACTERS.":"A ROOM CODE HAS SIX LETTERS AND NUMBERS");
    }
}

static void Tb_AddrOpen(void) {
    Snd_PlaySe(1, 1);
    sTb->keyRow = 0;
    sTb->keyCol = 0;
    if (sTb->addrLen > 0) { /* (the address of last time is there: the cursor on JOIN) */
        sTb->keyRow = ADDR_ROWS;
        sTb->keyCol = sTbAddrBtn[ADDR_BTN_OK].c0;
    }
    Tb_SetMode(TB_ADDR);
}

static void Tb_JoinUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;

    Ps_Prompt(0, sTb->tagJoin?"Confirm":"Enter");
    Ps_Prompt(1, sTb->tagJoin?"Delete":"Delete");
    Ps_Prompt(2, sTb->tagJoin?"Back":"Back");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) { /* the PC keyboard: letters, backspace, enter, escape */
        if (c == 13) {
            Tb_JoinTry();
            return;
        } else if (c == 27) { /* Esc: back, as triangle */
            Snd_PlaySe(1, 2);
            if(sTb->tagJoin)Tb_TagOnlineBack(TAG_NET_JOIN);else Tb_SetMode(TB_ROOM_MENU);
            return;
        } else if (c == 8) {
            Tb_CodeBack();
        } else {
            Tb_CodeAdd(c);
            if (sTb->codeLen == CODE_LEN) { /* full (typed or pasted): the cursor goes to JOIN */
                sTb->keyRow = KEY_ROWS;
                sTb->keyCol = sTbJoinBtn[JOIN_BTN_OK].c0;
            }
        }
    }
    c = Tb_PadUpdate(KEY_ROWS,sTbKeys,sTb->tagJoin?sTagJoinBtn:sTbJoinBtn,sTb->tagJoin?3:4);
    if (c > 0) {
        Tb_CodeAdd(c);
        if (sTb->codeLen == CODE_LEN) { /* full: the cursor goes to JOIN */
            sTb->keyRow = KEY_ROWS;
            sTb->keyCol = sTbJoinBtn[JOIN_BTN_OK].c0;
        }
    } else if (c == -TB_KEY_PASTE) { /* the copied code in place of what is typed (it comes with the next frames) */
        sTb->codeLen = 0;
        sTb->code[0] = 0;
        Snd_PlaySe(1, 1);
        PortTbo_Paste();
    } else if (c == -TB_KEY_DELETE) {
        Tb_CodeBack();
    } else if (c == -TB_KEY_ADDR) {
        Tb_AddrOpen();
    } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
        Tb_JoinTry();
    } else if (pad->gamePressed & PADG_SQUARE) {
        Tb_CodeBack();
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        if(sTb->tagJoin)Tb_TagOnlineBack(TAG_NET_JOIN);else Tb_SetMode(TB_ROOM_MENU);
    }
}

/* ---------------------------------------------------------------------------------------------- Profile */
static void Tb_ProfileUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(0, "Type Name");
    Ps_Prompt(1, "Edit Card");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    Ps_Move(&sTb->prCur, PR_COUNT);
    if ((pad->gamePressed & PADG_CROSS) && sTb->prCur == PR_NAME) {
        Snd_PlaySe(1, 1);
        Tb_OpenName(0);
    } else if (pad->gamePressed & PADG_SQUARE) {
        extern void Port_UiOpenProfileCard(void);
        Port_UiOpenProfileCard();
        Snd_PlaySe(1, 1);
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SaveChoices();
        Tb_SetMode(TB_HUB);
    }
}

/* Whether a character is one of the name keypad's (or a space): what the keyboard types into a name too, so a name
   has only letters the game's font has, and the two ways of typing give the same names. */
static s32 Tb_NameKey(s32 c) {
    s32 r;
    s32 k;

    if (c == ' ') {
        return 1;
    }
    for (r = 0; r < NAME_ROWS; r++) {
        for (k = 0; k < KEY_COLS; k++) {
            if (sTbNameKeys[0][r][k] == c || sTbNameKeys[1][r][k] == c) {
                return 1;
            }
        }
    }
    return 0;
}

static void Tb_NameAdd(s32 c) {
    const s32 password = sTb->loginField == 2;
    if ((password ? c >= 32 && c < 127 : Tb_NameKey(c)) &&
        sTb->typedLen < (password ? 128 : 19)) {
        sTb->typed[sTb->typedLen++] = (char)c;
        sTb->typed[sTb->typedLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_NameBack(void) {
    if (sTb->typedLen > 0) {
        if (sTb->loginField) {
            while (sTb->typedLen > 1 && ((unsigned char)sTb->typed[sTb->typedLen - 1] & 0xc0) == 0x80)
                sTb->typed[--sTb->typedLen] = 0;
        }
        sTb->typed[--sTb->typedLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_NameUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;
    s32 done = 0;

    if(sTb->nicknameSaving)return;
    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(2, "Cancel");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) {
        if (c == 13) {
            done = 1;
        } else if (c == 27) { /* Esc: cancel, as triangle */
            done = -1;
            break;
        } else if (c == 8) {
            Tb_NameBack();
        } else {
            Tb_NameAdd(c);
        }
    }
    if (!done) {
        c = Tb_PadUpdate(NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        if (c > 0) {
            Tb_NameAdd(c);
        } else if (c == -TB_KEY_SPACE) {
            Tb_NameAdd(' ');
        } else if (c == -TB_KEY_CASE) {
            sTb->lower = !sTb->lower;
            Snd_PlaySe(1, 0);
        } else if (c == -TB_KEY_DELETE || (pad->gamePressed & PADG_SQUARE)) {
            Tb_NameBack();
        } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
            done = 1;
        } else if (pad->gamePressed & PADG_TRIANGLE) {
            done = -1;
        }
    }
    if (done && sTb->loginField) {
        if (done == 1 && sTb->loginField == 2 && sTb->typedLen && sTb->typedLen < 8) {
            Tb_Note("Use at least 8 characters.");
            return;
        }
        if (done == 1) {
            char *target = sTb->loginField == 1 ? sTb->loginName : sTb->loginPassword;
            memcpy(target, sTb->typed, sTb->typedLen + 1);
            sTb->loginRow = sTb->loginField;
        }
        Tb_LoginErase(sTb->typed, sizeof(sTb->typed));
        sTb->typedLen = 0;
        sTb->loginField = 0;
        Tb_SetMode(TB_HUB);
        return;
    }
    if (done == 1) {
        while (sTb->typedLen > 0 && sTb->typed[sTb->typedLen - 1] == ' ') {
            sTb->typed[--sTb->typedLen] = 0;
        }
        if (sTb->typedLen == 0) {
            Tb_Note("Choose a nickname before playing online.");
            return;
        }
        if (getenv("BT4_RENDER_TEST") || sTb->nicknameState == BT4_NICKNAME_DISABLED) {
            Port_NetNameSave(sTb->typed);
            Tb_Note("SAVED: YOUR RIVALS WILL SEE THIS NAME");
            Tb_SetMode(TB_PROFILE);
        } else if (sTb->nicknameState != BT4_NICKNAME_LOADING && Port_OnlineNicknameSubmit(sTb->typed)) {
            sTb->nicknameSaving = 1;
            Tb_Note("Reserving your nickname...");
        }
        Snd_PlaySe(1, 1);
    } else if (done == -1) {
        Snd_PlaySe(1, 2);
        if(sTb->nicknameRequired&&sTagHomeEntry){sTb->nicknameRequired=0;Tb_TagSection(TAG_LOCAL);}
        else if(sTb->nicknameRequired){sTb->leaving=1;ColorFade_StartOut(0,0,0,0x14);}
        else {Port_OnlineNicknameBegin();Tb_SetMode(TB_PROFILE);}
    }
}

static void Tb_NicknameUpdate(s32 live) {
    char name[20];
    s32 previous=sTb->nicknameState;
    sTb->nicknameState=Port_OnlineNicknameView(name);
    if(sTb->nicknameState==BT4_NICKNAME_BANNED){sBanAction=0;Tb_SetMode(TB_BANNED);return;}
    if(sTb->nicknameSaving&&sTb->nicknameState!=BT4_NICKNAME_SAVING&&sTb->nicknameState!=BT4_NICKNAME_LOADING){
        sTb->nicknameSaving=0;
        if(sTb->nicknameState==BT4_NICKNAME_READY){
            Port_NetNameSave(name);
            Tb_Note("SAVED: YOUR RIVALS WILL SEE THIS NAME");
            Tb_SetMode(sTb->nicknameRequired?(sTagHomeEntry?TB_TAG:TB_HUB):TB_PROFILE);
            sTb->nicknameRequired=0;
        }else{
            Tb_Note(sTb->nicknameState==BT4_NICKNAME_TAKEN?"That nickname is already taken.":
                    sTb->nicknameState==BT4_NICKNAME_INVALID?"Choose a valid nickname.":"Could not verify your nickname. Try again.");
        }
    }else if(sTb->nicknameState==BT4_NICKNAME_READY&&previous!=BT4_NICKNAME_READY){
        if (strcmp(Port_NetNameGet(), name)) Port_NetNameSave(name);
    }
    if(sTb->mode==TB_NAME&&sTb->nicknameRequired&&
       (sTb->nicknameState==BT4_NICKNAME_READY||sTb->nicknameState==BT4_NICKNAME_OPTIONAL||sTb->nicknameState==BT4_NICKNAME_DISABLED)){
        sTb->nicknameRequired=0;Tb_SetMode(sTagHomeEntry?TB_TAG:TB_HUB);
    }
    if(live&&sTb->nicknameState==BT4_NICKNAME_REQUIRED&&
       (sTb->mode==TB_HUB||sTb->mode==TB_RANKED||(sTagHomeEntry&&sTb->mode==TB_TAG))){
        Tb_OpenName(1);
        Tb_Note("Choose a nickname before playing online.");
    }
}

/* ---------------------------------------------------------------------------------------------- what is drawn */
/* ---------------------------------------------------------------------------------------------- the pictures */
/* (how a screen draws: menu/port_screen.c) */
#define TB_BAR_LEFT -30.0f /* the hub's bars start here (off the page: on a 4:3 screen, off its edge) */

/* Port-drawn Tag panels share the native selector's viewport. Expand their
 * bodies between the edges; do not scale glyphs, portraits or end caps. */
static f32 Tb_TagWideLeft(void){
    extern int Port_MenusWide(void);
    return Port_MenusWide()?Ps_Left():0.0f;
}
static f32 Tb_TagCardShift(void){
    return sTb->mode==TB_TAG||sTb->mode==TB_TAG_ROOM?-Tb_TagWideLeft():0.0f;
}


/* The left of the crest and the title: in line with the bars, but on the screen. */
static f32 Tb_TitleLeft(void) {
    f32 l = Ps_Left() + 6.0f;

    if(sTb->mode==TB_TAG||sTb->mode==TB_TAG_ROOM)return Tb_TagWideLeft()+6.0f;
    return l > TB_BAR_LEFT ? l : TB_BAR_LEFT;
}

/* The tournament grounds over the whole window: the middle of the 16:9 picture, as wide as the window is. */
static void Tb_Backdrop(void) {
    s32 image=sTagHomeEntry?TBO_TAG_ART:TBO_BG;
    f32 aspect = (f32)Port_PageAspectMilli() / 1000.0f;
    f32 pic = sTagHomeEntry?16.0f/9.0f:Ps_PicW(image) / Ps_PicH(image);
    f32 u = aspect < pic ? aspect / pic : 1.0f;
    f32 v = aspect < pic ? 1.0f : pic / aspect;
    Ps_SpriteScreen(sTagHomeEntry?TBO_TAG_MOVIE:image,0,0,512,448,.5f-u*.5f,.5f-v*.5f,.5f+u*.5f,.5f+v*.5f,PS_PLAIN,0x80);
}

/* The host in a pose (TBO_HOSTS_*), standing on `feet` around `cx`, `height` units tall; they breathe. The ones that
   stand on the message box's line are drawn half behind it (the box is drawn over them, and is see-through): their
   pictures run down to the foot of the screen. */
#define TB_HOSTS_BOX_TOP 326.0f /* the top edge of the message box (the game's, MsgWin) */
#define TB_HOSTS_SCALE 1.2f     /* those half behind the box, larger than the pages ask */
static void Tb_Hosts(s32 pose, f32 cx, f32 feet, f32 height) {
    if(sTagHomeEntry)return;
    if (feet >= 300.0f) { /* (on the box's line) half the picture behind the box: its middle on the box's top edge */
        height *= TB_HOSTS_SCALE;
        feet = TB_HOSTS_BOX_TOP + height * 0.5f;
    }
    Ps_Stand(pose, cx, feet + 2.0f * Tb_Beat(90) - 1.0f, height, 0x80);
}

/* The Dragon Radar of the search: an animated picture (tbo/ui/radar.png: 118 frames of 220 x 248, 11 a row, every second
   frame of the original at 25 a second, so 12.5 a second here), its glass centred on (cx, cy), r its radius. The glass
   is 466 pixels across in the 549 x 618 original, centred at (274, 345) (its knob above). */
#define TB_RADAR_FRAMES 118
#define TB_RADAR_COLS 11
static void Tb_Radar(f32 cx, f32 cy, f32 r) {
    s32 f = (sTb->frames * 5 / 24) % TB_RADAR_FRAMES; /* (60 menu frames a second, 12.5 radar frames) */
    f32 h = r * 2.0f * 618.0f / 466.0f;               /* the picture's height, the glass 2r across */
    f32 w = h * 549.0f / 618.0f * 0.857f;             /* (x units are narrower than y units: Tb_Radar's old rx) */
    f32 x0 = cx - w * 274.0f / 549.0f;
    f32 y0 = cy - h * 345.0f / 618.0f;
    f32 u = 1.0f / (f32)TB_RADAR_COLS;
    f32 v = 248.0f / 2728.0f;
    f32 cu = (f32)(f % TB_RADAR_COLS) * u;
    f32 cv = (f32)(f / TB_RADAR_COLS) * v;

    Ps_Sprite(TBO_RADAR, x0, y0, x0 + w, y0 + h, cu, cv, cu + u, cv + v, PS_PLAIN, 0x80);
}

static f32 Tb_HubRowY(s32 i) {
    return 57.0f + 24.5f * (f32)i; /* the last bar (under the cursor: to +27) ends above the box (y 326) */
}

static f32 Tb_HubRowEnd(s32 i) {
    return 270.0f - 6.5f * (f32)i; /* the bars cascade: each a little shorter than the one above */
}

static f32 Tb_HubBadgeWidth(void){
    f32 width=Ps_TextWidth("SOON",0.34f)+12.0f;
    return width<40?40:width>90?90:width;
}
#define TB_MOST_WANTED_WIDTH 154.0f
static f32 Tb_MostWantedLeft(void){
    return 512.0f-Ps_Left()-5.0f-TB_MOST_WANTED_WIDTH;
}

static void Tb_DrawHub(void) {
    s32 i;
    f32 slide = (1.0f - Tb_In(0)) * -160.0f;
    f32 target = Tb_HubRowY(sTb->hubCur);

    f32 panel=Tb_MostWantedLeft();
    f32 hostX=panel-36.0f;
    if(hostX>396.0f)hostX=396.0f;
    Tb_Hosts(TBO_HOSTS_MIC_WAVE, hostX - slide * 0.6f, 350.0f, panel<390.0f?196.0f:262.0f);
    Ps_Panel(TBO_KIT_WINDOW,panel,59.0f,panel+TB_MOST_WANTED_WIDTH,265.0f,0x80);
    Ps_Pill(TBO_KIT_SEL,panel+5.0f,64.0f,panel+149.0f,87.0f,0x80);
    for(i=0;i<10;++i){
        f32 y=108.0f+15.0f*i;
        Ps_Pill(i<3?TBO_KIT_BAR:TBO_KIT_STEEL,panel+6.0f,y,panel+148.0f,y+14.0f,i<3?0x75:0x60);
    }
    sTb->hubY += (target - sTb->hubY) * 0.35f;
    for (i = 0; i < HUB_COUNT; i++) {
        f32 y = Tb_HubRowY(i);
        f32 x1 = Tb_HubRowEnd(i) + slide;

        if (i != sTb->hubCur) {
            Ps_Pill(TBO_KIT_BAR, TB_BAR_LEFT + slide, y, x1, y + 24.0f, sTbHubReady[i] ? 0x80 : 0x60);
        }
    }
    Ps_Pill(TBO_KIT_SEL, TB_BAR_LEFT + slide, sTb->hubY - 3.0f, Tb_HubRowEnd(sTb->hubCur) + 22.0f + slide, sTb->hubY + 27.0f, 0x80);
    for (i = 0; i < HUB_COUNT; i++) {
        if (!sTbHubReady[i]) {
            Ps_Pill(TBO_KIT_STEEL, Tb_HubRowEnd(i) - 6.0f - Tb_HubBadgeWidth() + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Tb_HubRowY(i) + 5.0f,
                    Tb_HubRowEnd(i) - 6.0f + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Tb_HubRowY(i) + 19.0f, 0x80);
        }
    }
}

static void Tb_RankedUiView(Bt4RankedView *view){
    memset(view,0,sizeof(*view));
    if(!getenv("BT4_RENDER_TEST"))Port_RankedView(view);
    else if(sTb->mode==TB_PROFILE){
        view->state=1;
        view->wins=18;
        view->losses=7;
    }
    else if(getenv("BT4_RENDER_RANKED_WEEKLY")){
        view->state=view->streakScoring=view->monthlyReset=1;
        view->rating=143;view->streakWins=4;view->streakPoints=64;
        strcpy(view->season,"2026-11-16");
    }
}
static void Tb_DrawMostWanted(void){
    Bt4RankedEntry entries[10];
    f32 x=Tb_MostWantedLeft();
    s32 i,count=-2;
    if(!getenv("BT4_RENDER_TEST"))count=Port_RankedTopTen(entries);
    else if(getenv("BT4_RENDER_TBO")&&!strcmp(getenv("BT4_RENDER_TBO"),"most-wanted")){
        static const char *names[]={"Nova", "Blue Phoenix", "Kairo", "Stellar", "Ryuu", "Kaioken", "Mirai", "Arashi", "Mako", "Zenith"};
        count=10;
        for(i=0;i<count;++i){memset(&entries[i],0,sizeof(entries[i]));Ps_Copy(entries[i].name,names[i],sizeof(entries[i].name));entries[i].rating=1876-47*i;}
    }
    Ps_Align(1);
    Ps_TextEx(x+77.0f,Ps_TextTop(75.0f,.72f),"Most Dangerous Fighters",.72f,136.0f,
              Ps_Rgba(83,46,12,0x80),Ps_Rgba(49,26,9,0x80),Ps_Rgba(255,230,141,0x70));
    Ps_Text(x+77.0f,91.0f,"Global Top",.46f,132.0f,3);
    Ps_Align(0);
    for(i=0;i<count;++i){
        char value[12];
        f32 y=Ps_TextTop(115.0f+15.0f*i,.50f);
        sprintf(value,"%02d",i+1);
        Ps_TextRaw(x+12.0f,y,value,.48f,16.0f,i<3?1:3);
        Ps_TextRaw(x+31.0f,y,entries[i].name,.50f,77.0f,0);
        sprintf(value,"%d",entries[i].rating);
        Ps_Align(2);Ps_TextRaw(x+141.0f,y,value,.50f,32.0f,i<3?1:3);Ps_Align(0);
    }
    if(count<=0){
        Ps_Align(1);
        Ps_Text(x+77.0f,171.0f,count==-2?"Loading Global Top...":count<0?"Global Top unavailable":"No ranking published yet.",.52f,136.0f,0);
        Ps_Align(0);
    }
}

static void Tb_DrawLogin(void) {
    static char *const labels[] = {"Name", "Password", "Sign in", "Create or protect account", "Play as guest", "Forgot your account?"};
    const s32 status = Bt4OnlineLogin_Status();
    const char *feedback = status == BT4_ONLINE_LOGIN_PENDING ? "Contacting the Online server..."
        : status == BT4_ONLINE_LOGIN_CHECKING ? "Checking your saved account..."
        : status == BT4_ONLINE_LOGIN_NAME_TAKEN ? "This name is already registered."
        : status == BT4_ONLINE_LOGIN_NAME_MISMATCH ? "Use the name already registered to this account."
        : status == BT4_ONLINE_LOGIN_REGISTERED ? "This account already has a password."
        : status == BT4_ONLINE_LOGIN_UNAVAILABLE ? "Account sign-in is unavailable."
        : status == BT4_ONLINE_LOGIN_FAILED ? "Check the name and password and try again."
        : "";
    const u32 dark = Ps_Rgba(8, 15, 24, 0x64);
    Ps_SetShift(0.0f);
    Ps_Align(1);
    Ps_Rect(0, 0, 512.0f, 448.0f, dark, dark);
    Ps_Panel(TBO_KIT_WINDOW, 82, 89, 430, 393, 0x80);
    Ps_Text(256, 108, "BT4 Online account", 0.94f, 312, 0);
    for (s32 i = 0; i < 6; ++i) {
        const f32 y = 145.0f + 35.0f * i;
        const s32 selected = sTb->loginRow == i;
        Ps_Pill(selected ? TBO_KIT_SEL : TBO_KIT_BAR, 105, y, 407, y + 30, 0x80);
        if (i < 2) {
            Ps_Text(160, y + 6, labels[i], 0.66f, 92, selected);
            if (i == 0) Ps_TextRaw(300, y + 6, sTb->loginName, 0.66f, 190, selected);
            else if (*sTb->loginPassword) Ps_TextRaw(300, y + 6, "********", 0.66f, 190, selected);
        } else {
            Ps_Text(256, y + 6, labels[i], 0.72f, 270, selected);
        }
    }
    if (*feedback) Ps_Text(256, 368, (char *)feedback, 0.55f, 305, 0);
    Ps_Align(0);
}

static void Tb_DrawHubText(void) {
    s32 i;
    s32 online=getenv("BT4_RENDER_TEST")||sTb->loginOpen?-1:Port_OnlinePresence(1);
    char presence[80];
    f32 slide = (1.0f - Tb_In(0)) * -160.0f;

    Tb_DrawMostWanted();

    Ps_Copy(presence,(char*)PortOnline_Text("Fighters online: "),sizeof(presence));
    if(online<0)Ps_Cat(presence,"...",sizeof(presence));
    else {char value[16];sprintf(value,"%d",online);Ps_Cat(presence,value,sizeof(presence));}
    Ps_Text(22,Tb_HubRowY(HUB_COUNT-1)+27.0f,presence,.68f,270,2);

    for (i = 0; i < HUB_COUNT; i++) {
        f32 y = Tb_HubRowY(i);

        /* each label's capitals in the middle of its bar (the bar under the cursor: hubY - 3 to hubY + 27) */
        if (i == sTb->hubCur) {
            Ps_Text(36.0f + slide, Ps_TextTop(sTb->hubY + 12.0f, 1.02f), sTbHubName[i], 1.02f, Tb_HubRowEnd(i)-42.0f-(sTbHubReady[i]?0:Tb_HubBadgeWidth()+8), 1);
        } else {
            Ps_Text(36.0f + slide, Ps_TextTop(y + 12.0f, 0.94f), sTbHubName[i], 0.94f, Tb_HubRowEnd(i)-42.0f-(sTbHubReady[i]?0:Tb_HubBadgeWidth()+8), sTbHubReady[i] ? 0 : 4);
        }
        if (!sTbHubReady[i]) {
            Ps_Align(1);
            Ps_Text(Tb_HubRowEnd(i) - 6.0f - Tb_HubBadgeWidth()*0.5f + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Ps_TextTop(Tb_HubRowY(i) + 12.0f, 0.34f), "SOON", 0.34f,
                    Tb_HubBadgeWidth()-10.0f, 4);
            Ps_Align(0);
        }
    }
}

/* rows of label / value, as New Lobby and Profile have them, `step` apart */
static void Tb_DrawRowsAt(s32 count, s32 cur, f32 y0, f32 step) {
    s32 i;

    Ps_Panel(TBO_KIT_WINDOW, 14.0f, y0 - 14.0f, 300.0f, y0 + step * (f32)count + 6.0f, 0x80);
    for (i = 0; i < count; i++) {
        f32 y = y0 + step * (f32)i;

        if (i == cur) {
            Ps_Pill(TBO_KIT_SEL, 20.0f, y - 2.0f, 294.0f, y + 28.0f, 0x80);
            Ps_Button(3, 278.0f, y + 13.0f, 20.0f);
        } else {
            Ps_Pill(TBO_KIT_BAR, 24.0f, y, 290.0f, y + 26.0f, 0x80);
        }
    }
}

static void Tb_DrawRows(s32 count, s32 cur, f32 y0) {
    Tb_DrawRowsAt(count, cur, y0, 34.0f);
}

static void Tb_DrawRanked(void) {
    if (sTb->rankedPage != 2 && sTb->rankedPage != 3)
        Tb_Hosts(TBO_HOSTS_ARMS_CROSSED, 408.0f, 350.0f, 250.0f);
    if (!sTb->rankedPage) {
        s32 i;
        Ps_Panel(TBO_KIT_WINDOW, 14, 62, 300, 174, 0x80);
        Ps_Panel(TBO_KIT_WINDOW, 14, 182, 300, 320, 0x80);
        for(i=0;i<4;++i){
            f32 y=190.0f+31.0f*i;
            Ps_Pill(i==sTb->rankedCur?TBO_KIT_SEL:TBO_KIT_BAR,24,y,290,y+26.0f,0x80);
        }
    } else if (sTb->rankedPage == 3) {
        Ps_Panel(TBO_KIT_WINDOW, 14, 62, 279, 318, 0x80);
        Ps_Panel(TBO_KIT_WINDOW, 287, 62, 498, 318, 0x80);
        Mx_Begin();
        for (s32 row = 0; row < 5 && row < sRankedRosterCount; ++row) {
            const s32 top = (sRankedPick / 5) * 5;
            const s32 at = top + row;
            if (at >= sRankedRosterCount) break;
            const f32 y = 109.0f + 34.0f * row;
            const s32 id = sRankedRoster[at];
            const f32 u = (f32)(id % 8) / 8.0f;
            const f32 v = (f32)((id / 8) % 8) / 8.0f;
            Ps_Pill(at == sRankedPick ? TBO_KIT_SEL : TBO_KIT_BAR, 22, y, 270, y + 30, 0x80);
            Ps_Sprite(ZW_PORTRAITS_0 + id / 64, 30, y + 2, 54, y + 28,
                      u, v, u + 0.125f, v + 0.125f, PS_PLAIN, 0x80);
        }
        if (!sRankedPreviewOpen) {
            Mm_ViewOpen();
            sRankedPreviewOpen = 1;
        }
        Mm_ViewWant(0x61000 + sRankedQueueFighter, sRankedQueueFighter, 0, -1, sTb->frames >= sRankedPreviewAfter);
        Mm_ViewCamera(2.90f, 0.0f, 0);
        if (Mm_ViewKey() == 0x61000 + sRankedQueueFighter)
            Mm_ViewDrawClipped(Ps_X(394) * MX_W / 512, Ps_Y(271) * MX_H / 448, 270,
                           Ps_X(297) * MX_W / 512, Ps_Y(83) * MX_H / 448,
                           Ps_X(488) * MX_W / 512, Ps_Y(279) * MX_H / 448);
    } else if (sTb->rankedPage == 2) {
        Ps_Panel(TBO_KIT_WINDOW, 14, 62, 498, 338, 0x80);
    } else {
        Ps_Panel(TBO_KIT_WINDOW, 14, 62, 300, 318, 0x80);
    }
}

/* Cache each short rule block independently. No per-frame word measurements. */
static f32 Tb_RuleBlock(s32 slot,f32 x,f32 y,f32 width,const char *heading,const char *original){
    extern int Port_TrLine(const char *,char *,int);
    static char previous[7][1024],lines[7][7][160];
    static s32 count[7],aspect[7];
    char localized[1024];const char *text=PortOnline_Text(original);
    s32 i,pageAspect=Port_PageAspectMilli();
    if(Port_TrLine(text,localized,sizeof(localized)))text=localized;
    if(strcmp(previous[slot],text)||aspect[slot]!=pageAspect){
        const char *cursor=text;
        Ps_Copy(previous[slot],text,sizeof(previous[slot]));aspect[slot]=pageAspect;count[slot]=0;
        PortOnline_Raw(1);
        while(*cursor&&count[slot]<7){
            s32 n=0,lastSpace=-1;char *part=lines[slot][count[slot]];
            while(n<158&&cursor[n]){
                part[n]=cursor[n];part[n+1]=0;
                if(lastSpace>0&&(n>=75||((cursor[n]==' '||!cursor[n+1])&&Ps_TextWidth(part,.54f)>width))){n=lastSpace;break;}
                if(cursor[n]==' ')lastSpace=n;
                n++;
            }
            /* Do not hand the font decoder a split UTF-8 sequence. */
            if (n == 158) {
                while (n > 0 && ((unsigned char)cursor[n] & 0xc0) == 0x80) --n;
            }
            part[n]=0;cursor+=n;while(*cursor==' ')cursor++;count[slot]++;
        }
        PortOnline_Raw(0);
    }
    Ps_Text(x,y,(char*)heading,.62f,width,1);
    for(i=0;i<count[slot];i++)Ps_TextRaw(x,y+19+13*i,lines[slot][i],.54f,width,0);
    return y+19+13*count[slot]+10;
}
static f32 Tb_RankedRuleBlock(s32 slot,const char *heading,const char *original,f32 y){
    return Tb_RuleBlock(slot,28,y,244,heading,original);
}
static void Tb_DrawOnlinePolicyText(void){
    char label[72];
    if(sTb->mode==TB_ONLINE_RULES){
        Ps_Text(28,77,"ONLINE GAME RULES",.76f,420,2);
        sOnlineRule = Ps_Wrap(sOnlineRule, 0, ONLINE_RULE_COUNT - 1);
        snprintf(label,sizeof(label),"%d / %d",sOnlineRule+1,ONLINE_RULE_COUNT);
        Ps_TextRaw(29,108,label,.6f,420,3);
        Tb_RankedRuleBlock(0,sOnlineRules[sOnlineRule][0],sOnlineRules[sOnlineRule][1],133);
        Tb_RankedRuleBlock(1,"Enforcement.","Reports and questions: open a ticket or contact a staff member.",245);
    }else{
        char reason[768];
        Port_OnlineBanReason(reason,sizeof(reason));
        Ps_Text(28,78,reason[0]?"You have been banned for:":"You have been banned from the server.",.76f,420,2);
        if(reason[0])Tb_RankedRuleBlock(0,"",reason,95);
        Tb_RankedRuleBlock(1,"","If you believe this was unfair, please contact the official DBZ BT4 Decomp Discord.",217);
        for(s32 i=0;i<2;i++)Ps_Text(36,260+27*i,sBanActions[i],.67f,420,i==sBanAction?1:0);
    }
}

static void Tb_DrawRankTier(const Bt4RankedView *ranked) {
    static const char *tiers[] = {"Bronze", "Silver", "Gold", "Diamond", "Kacchin Steel"};
    const s32 tier = Bt4RankArt_Tier(ranked->rating, ranked->streakScoring);
    const f32 u = (f32)Bt4RankArt_Frame(tier, sTb->frames * 1000u / 60u) / BT4_RANK_ART_COLUMNS;
    const f32 v = (f32)tier / BT4_RANK_ART_ROWS;
    char result[72];
    Ps_Sprite(TBO_RANK_CARDS, 344, 88, 456, 162, u, v,
              u + 1.0f / BT4_RANK_ART_COLUMNS, v + 1.0f / BT4_RANK_ART_ROWS, PS_PLAIN, 0x80);
    Ps_Align(1);
    Ps_Text(400, 163, (char *)tiers[tier], .69f, 164, 2);
    snprintf(result, sizeof(result), Tb_Fmt("Rating: %d"), ranked->rating);
    Ps_TextRaw(400, 184, result, .55f, 164, 0);
    snprintf(result, sizeof(result), Tb_Fmt("%d wins / %d losses"), ranked->wins, ranked->losses);
    Ps_TextRaw(400, 200, result, .49f, 164, 0);
    Ps_Align(0);
}

static void Tb_DrawRankedText(void) {
    s32 i;
    Bt4RankedView ranked={0};char line[96];
    Tb_RankedUiView(&ranked);
    if (!sTb->rankedPage) {
        Ps_Text(28, 76, "COMPETITIVE SEASON", .72f, 258, 2);
        if(ranked.rankedV2){
            Ps_Text(28,126,"Rating filter",.50f,128,0);
            Ps_Text(158,126,sRankedRatings[sRankedPointsFilter],.50f,126,3);
            Ps_Text(28,139,"Connection filter",.50f,128,0);
            Ps_Text(158,139,sRankedRegionFilter?"My region":"All regions",.50f,126,3);
            Ps_Text(28,163,"Search filters expand after 90 seconds.",.43f,254,3);
        }else{
            Ps_Text(28, Ps_TextTop(132.0f, .62f), "Battle", .62f, 90, 0);
            Ps_Align(2);Ps_Text(282,Ps_TextTop(132.0f, .62f),"One on One",.62f,160,3);Ps_Align(0);
        }
        if(ranked.state==1){
            Tb_DrawRankTier(&ranked);
            if(ranked.streakScoring){
                sprintf(line,Tb_Fmt("Streak: %d wins (+%d pts)"),ranked.streakWins,ranked.streakPoints);
                Ps_Text(28,Ps_TextTop(153.0f, .56f),line,.56f,258,3);
            }
        }else Ps_Text(28,105,ranked.state<0?"Ranked service unavailable":"Loading Ranked status...",.62f,258,3);
        for (i=0; i<4; ++i) {
            Ps_Text(36, Ps_TextTop(203.0f+31.0f*i, .72f),
                    sTbRankedActions[i], .72f, 228, i==sTb->rankedCur?1:0);
        }
    } else if (sTb->rankedPage==3) {
        char name[48] = "";
        Tb_RankedFighterName(sRankedQueueFighter, name);
        Ps_Text(28, 77, "Fighter Mastery", .69f, 233, 2);
        for (s32 row = 0; row < 5; ++row) {
            const s32 at = (sRankedPick / 5) * 5 + row;
            char label[48];
            char mastery[24];
            if (at >= sRankedRosterCount) break;
            if (Tb_RankedFighterName(sRankedRoster[at], label)) {
                if (at == sRankedPick) {
                    const u32 ink = Ps_Rgba(51, 30, 10, 0x80), edge = Ps_Rgba(255, 229, 143, 0x80);
                    Ps_TextEx(63, 118 + row * 34, label, .60f, 143, ink, ink, edge);
                } else {
                    Ps_TextRaw(63, 118 + row * 34, label, .60f, 143, 0);
                }
            }
            const s32 rating = Port_RankedMasteryRating(sRankedRoster[at]);
            if (rating >= 0) {
                snprintf(mastery, sizeof(mastery), "%d", rating);
                Ps_Align(2);
                Ps_TextRaw(260, 118 + row * 34, mastery, .46f, 41, at == sRankedPick ? 1 : 3);
                Ps_Align(0);
            }
        }
        Ps_Align(1);
        Ps_TextRaw(394, 292, name, .71f, 187, 2);
        Ps_Align(0);
        Ps_Align(2);
        Ps_Text(260, 95, "Mastery", .45f, 90, 3);
        Ps_Align(0);
        Ps_Text(28, 294, "Forms share mastery with their base fighter.", .51f, 231, 3);
    } else if (sTb->rankedPage==1) {
        Ps_Text(28, 78, sRankedTopFighter < 0 ? "Global Top" : "Fighter rankings", .92f, 258, 2);
        if (sRankedTopFighter >= 0) {
            char name[48] = "";
            Tb_RankedFighterName(sRankedTopFighter, name);
            Ps_TextRaw(28, 98, name, .49f, 258, 3);
        }
        if(ranked.count){
            for(i=0;i<ranked.count;++i){
                sprintf(line,"%d. %s",ranked.page*5+i+1,ranked.top[i].name);
                Ps_TextRaw(28,112+30*i,line,.62f,190,0);
                sprintf(line,"%d",ranked.top[i].rating);
                Ps_Align(2);Ps_TextRaw(282,112+30*i,line,.62f,58,1);Ps_Align(0);
            }
            sprintf(line,Tb_Fmt("Page %d/%d"),ranked.page+1,ranked.pages);
            Ps_Text(28,274,line,.60f,258,0);
            Ps_Text(28,296,"Updates every 10 minutes.",.56f,258,3);
            return;
        }
        Ps_Text(28,124,ranked.topState==0?"Loading Global Top...":ranked.topState<0?"Global Top unavailable":"No ranking published yet.",.64f,258,0);
        Ps_Text(28, 164, "Updates every 10 minutes.", .64f, 258, 3);
        Ps_Text(28, 202, ranked.monthlyReset?"Monthly reset: 1st at 00:00":"Weekly reset: Sunday 23:59", .60f, 258, 0);
        Ps_Text(28, 228, "Argentina time (UTC-3)", .60f, 258, 3);
    } else {
        Ps_Text(28, 78, "How Ranked Works", .76f, 450, 2);
        const f32 left=Tb_RuleBlock(3,28,111,215,"Elo rating",
            "When both players pick a fighter before searching, the match uses Elo. Beating a higher-rated rival earns more points. At equal ratings, a win is normally worth 16.");
        const f32 right=Tb_RuleBlock(4,271,111,205,"Matchmaking",ranked.rankedV2 ?
            "The queue looks for an opponent close to your rating. You can change the rating and region filters. Your search expands after 90 seconds." :
            "Choose a fighter and search for an opponent. After you are matched, choose the arena and music.");
        const f32 next=left>right?left:right;
        const f32 mastery=Tb_RuleBlock(5,28,next,215,"Fighter mastery",
            "Every fighter has a mastery rating. Wins raise it and losses lower it. All forms share the base fighter's mastery.");
        const f32 fair=Tb_RuleBlock(6,271,next,205,"Fair play",ranked.forfeitPenalty==100 ?
            "A confirmed quit costs up to 100 points and awards the win to your rival. An unclear disconnect carries no quit penalty." :
            "Leaving a match can award the win to your rival. An unclear disconnect carries no quit penalty.");
        const f32 footer=mastery>fair?mastery:fair;
        if (ranked.monthlyReset)
            Ps_Text(28,footer,"The season resets on the 1st at 00:00 Argentina time (UTC-3).",.49f,450,3);
    }
}

static void Tb_DrawCreate(void) {
    Tb_Hosts(TBO_HOSTS_ARMS_CROSSED, 408.0f, 350.0f, 250.0f);
    Tb_DrawRowsAt(CR_COUNT, sTb->crCur, CR_Y, CR_STEP);
}

static char *sTbCreateLabel[CR_COUNT]={"Connection","Battle","Time Limit","Game Speed","Rollback","Input Delay","Port","HP Editing","Create Room"};
static void Tb_CreateValue(char *out, s32 i) {
    out[0] = 0;
    switch(i){
    case CR_METHOD:Ps_Copy(out,sTb->createAddress?"By Address":"Room Code",32);break;
    case CR_BATTLE:{static char *names[5]={"One on One","Teams","10 DP","15 DP","20 DP"};Ps_Copy(out,names[sTb->battle],32);break;}
    case CR_TIME:Ps_Copy(out,sTbTime[sTb->time],32);break;
    case CR_SPEED:sprintf(out,"%d%%",sTb->speed);break;
    case CR_ROLL:Tb_RollText(out,sTb->roll);break;
    case CR_DELAY:Tb_DelayText(out,sTb->delay);break;
    case CR_ADDR:if(sTb->createAddress)sprintf(out,"%d",sTb->port);else Ps_Copy(out,"Automatic",32);break;
    }
}

static void Tb_DrawCreateText(void) {
    static char value[CR_COUNT][32];
    char **label = sTbCreateLabel;
    s32 i;

    for (i = 0; i < CR_COUNT; i++) {
        Tb_CreateValue(value[i], i);
    }
    Ps_Align(1);
    Ps_Text(157.0f, Ps_TextTop(CR_Y - 20.0f, 0.56f), "CREATE MATCH", 0.56f, 0.0f, 2);
    Ps_Align(0);
    for (i = 0; i < CR_COUNT; i++) {
        f32 y = CR_Y + CR_STEP * (f32)i;

        Ps_Text(36.0f, Ps_TextTop(y + 13.0f, 0.66f), label[i], 0.66f, 130.0f, i == sTb->crCur ? 1 : 0);
        Ps_Align(2);
        Ps_Text(266.0f, Ps_TextTop(y + 13.0f, 0.54f), value[i], 0.54f, 110.0f, 3);
        Ps_Align(0);
    }
}

static s32 Tb_TagSetupRow(s32 i){
    if(sTagHomeEntry&&i==TAG_NET_QUICK)return 0;
    if(i==TAG_NET_BATTLE_RULES)return (sTb->tagPreset>=2?6:4)+(sTagHomeEntry!=0);
    return i-((sTb->tagPreset<2&&i>=3)?2:0)+(i>=TAG_NET_CREATE)+(sTagHomeEntry!=0);
}
static s32 Tb_TagCompactLocal(void) {
    return sTb->mode == TB_TAG && (Tb_TagOffline() || (sTagHomeEntry&&sTb->tagPreset>=2));
}

static f32 Tb_TagOptionsY(s32 i){return 78+(Tb_TagCompactLocal()?24.0f:26.5f)*i;}

static f32 Tb_TagDetailLeft(void){
    f32 left=Ps_Left()+18.0f;
    if(sTagHomeEntry)return left;
    return left>-54.0f?left:-54.0f;
}
static f32 Tb_TagDetailRight(void){
    if(sTagHomeEntry){
        f32 width=(512.0f-Ps_Left()*2.0f)*.49f;
        if(width<260.0f)width=260.0f;
        if(width>340.0f)width=340.0f;
        return Tb_TagDetailLeft()+width;
    }
    return 512.0f-Tb_TagDetailLeft();
}

static void Tb_TagOptionsPlate(s32 cursor,s32 rows){
    s32 i;
    f32 left=Tb_TagDetailLeft(),right=Tb_TagDetailRight();
    f32 height = Tb_TagCompactLocal() ? 23.0f : 25.0f;
    Ps_Panel(TBO_KIT_WINDOW,left,74,right,Tb_TagOptionsY(rows-1)+height+2,0x80);
    for(i=0;i<rows;++i){
        f32 y=Tb_TagOptionsY(i);
        Ps_Pill(i==cursor?TBO_KIT_SEL:TBO_KIT_BAR,left+10,y,right-10,y+height,0x80);
    }
}

static void Tb_TagOptionText(s32 row,s32 selected,char *label,char *value){
    f32 left=Tb_TagDetailLeft(),right=Tb_TagDetailRight(),y=Tb_TagOptionsY(row)+(Tb_TagCompactLocal()?12.0f:13.0f);
    f32 width=right-left-59.0f;
    f32 labelWidth=value[0]?width*.57f:width,valueWidth=width-labelWidth;
    u32 dark=Ps_Rgba(43,24,7,0x80),rim=Ps_Rgba(255,235,162,0x80);
    if(selected)Ps_TextEx(left+26,Ps_TextTop(y,.70f),label,.70f,labelWidth,dark,dark,rim);
    else Ps_Text(left+26,Ps_TextTop(y,.70f),label,.70f,labelWidth,0);
    if(!value[0])return;
    Ps_Align(2);
    if(selected)Ps_TextEx(right-26,Ps_TextTop(y,.68f),value,.68f,valueWidth,dark,dark,rim);
    else Ps_Text(right-26,Ps_TextTop(y,.68f),value,.68f,valueWidth,3);
    Ps_Align(0);
}

static void Tb_DrawTagBattleRulesText(void) {
    for (s32 row = 0; row < Tb_TagBattleRuleCount(); ++row) {
        char value[48];
        const s32 option = Tb_TagBattleRuleValue(row);
        if((row==TAG_RULE_DELAY||row==TAG_RULE_ROLLBACK)&&option)snprintf(value,sizeof(value),Tb_Fmt("%d frames"),option);
        else if(row==TAG_RULE_DELAY)Ps_Copy(value,"Automatic",sizeof(value));
        else Ps_Copy(value, row == TAG_RULE_REFEREE ? sTagReferees[option] : option ? "Enabled" : "Disabled",
                sizeof(value));
        Tb_TagOptionText(row, row == sTagBattleRuleRow, sTagBattleRuleLabels[row], value);
    }
}

static void Tb_DrawTagHealthText(void) {
    const s32 team = sTagHealthSlot >= sTb->tagLeft;
    const s32 slot = sTagHealthSlot - (team ? sTb->tagLeft : 0);
    const TagHealthRule *rule = &sTagHealth[team][slot];
    char value[48];
    if(sTagFighterPage){
        const unsigned combat=Tb_TagFighterCombat(team,slot,0,0);
        for(s32 row=0;row<TAG_COMBAT_ROWS;++row){
            value[0]=0;
            if(!row)snprintf(value,sizeof(value),Tb_Fmt("Team %d  |  %d of %d"),team+1,slot+1,
                team?sTb->tagRight:sTb->tagLeft);
            else if(row==TAG_COMBAT_PRESET){
                static const char *const presets[]={"Standard","Boss","Custom"};
                Ps_Copy(value,presets[Tb_TagCombatPreset(combat)],sizeof(value));
            }else if(row==TAG_COMBAT_BOSS)Ps_Copy(value,combat&(1u<<18)?"Enabled":"Disabled",sizeof(value));
            else if(row==TAG_COMBAT_DAMAGE||row==TAG_COMBAT_RESISTANCE)
                snprintf(value,sizeof(value),"%u%%",(combat>>(row==TAG_COMBAT_DAMAGE?0:9))&511);
            Tb_TagOptionText(row,row==sTagHealthRow,(char *)sTagFighterCombatLabels[row],value);
        }
        return;
    }
    for (s32 row = 0; row < TAG_HP_ROWS; ++row) {
        value[0] = 0;
        switch (row) {
        case TAG_HP_SLOT:
            snprintf(value, sizeof(value), Tb_Fmt("Team %d  |  %d of %d"), team + 1, slot + 1,
                     team ? sTb->tagRight : sTb->tagLeft);
            break;
        case TAG_HP_SCALE: snprintf(value, sizeof(value), "x%d", rule->multiplier); break;
        case TAG_HP_MAX:
        case TAG_HP_START: {
            const s32 hp = row == TAG_HP_MAX ? rule->maximum : rule->starting;
            if (hp) snprintf(value, sizeof(value), "%d HP", hp);
            else Ps_Copy(value, "Automatic", sizeof(value));
            if (row == sTagHealthRow) {
                char step[24];
                snprintf(step, sizeof(step), "  [%d]", sTagHealthSteps[sTagHealthStep]);
                Ps_Cat(value, step, sizeof(value));
            }
            break;
        }
        case TAG_HP_PERCENT:
            snprintf(value, sizeof(value), "%d%%", rule->percent);
            break;
        case TAG_HP_FREEZE:
            Ps_Copy(value, rule->frozen ? "Enabled" : "Disabled", sizeof(value));
            break;
        }
        Tb_TagOptionText(row, row == sTagHealthRow, sTagHealthLabels[row], value);
    }
}
enum { TAG_REC_VISIBLE = 9 };
static s32 Tb_TagRecoveryFirst(void){
    return sTagRecoveryRow >= TAG_REC_VISIBLE ? sTagRecoveryRow-TAG_REC_VISIBLE+1 : 0;
}
static void Tb_DrawTagRecoveryText(void){
    s32 row;char value[48];
    s32 first=Tb_TagRecoveryFirst();
    for(row=first;row<first+TAG_REC_VISIBLE&&row<TAG_REC_ROWS;++row){
        s32 v=Tb_TagOptionValue(sTagRecoveryKeys[row],sTagRecoveryDefault[row]);
        switch(row){
        case TAG_REC_TEAM1:case TAG_REC_TEAM2:Ps_Copy(value,v?"Enabled":"Disabled",sizeof(value));break;
        case TAG_REC_CPU:Ps_Copy(value,(v&1)?"Enabled":"Disabled",sizeof(value));break;
        case TAG_REC_FUSED_CPU:Ps_Copy(value,(v&2)?"Enabled":"Disabled",sizeof(value));break;
        case TAG_REC_METHOD:Ps_Copy(value,v?"Charge ki":"Stand still",sizeof(value));break;
        case TAG_REC_TIME:snprintf(value,sizeof(value),"%d s",v);break;
        case TAG_REC_HP:case TAG_REC_OPACITY:snprintf(value,sizeof(value),"%d%%",v);break;
        default:snprintf(value,sizeof(value),"%d",v);break;
        }
        Tb_TagOptionText(row-first,row==sTagRecoveryRow,sTagRecoveryLabels[row],value);
    }
}

static void Tb_DrawTagFusionText(void){
    char value[48];s32 row,time,first=Tb_TagFusionFirst();
    for(row=first;row<first+F35_VISIBLE;++row){
        switch(row){
        case F35_ENABLE:Ps_Copy(value,Tb_TagOptionValue("tag_off_fusion",1)?"Enabled":"Disabled",sizeof(value));break;
        case F35_DANCE_ETERNAL:case F35_POT_ETERNAL:Ps_Copy(value,(Tb_TagEternalFlags()&(row==F35_DANCE_ETERNAL?1:2))?"On":"Off",sizeof(value));break;
        case F35_CONTROL:Ps_Copy(value,Tb_TagOptionValue("tag_fusion_control",0)?"Alternate control":"Requester + hold R3 to ask",sizeof(value));break;
        case F35_POTARA_SOURCE:{
            static char *values[]={"Requester","Fusion Custom 1","Fusion Custom 2","Fusion Custom 3"};
            Ps_Copy(value,values[Tb_TagFusionPotaraSource()],sizeof(value));break;
        }
        case F35_HANDOFF_COOLDOWN:{
            static const char *values[]={"1/8","1/4","1/3","1/2","3/4","1 (full duration)"};
            Ps_Copy(value,(char*)values[TtHandoff_Index(Tb_TagFusionRule(),Port_TagNetwork()!=0)],sizeof(value));
            break;
        }
        case F35_PREP_ON:Ps_Copy(value,Tb_TagOptionValue("tag_fusion_prep_enabled",0)?"Enabled":"Disabled",sizeof(value));break;
        case F35_RADIUS:snprintf(value,sizeof(value),"%d",Tb_TagOptionValue("tag_fusion_radius",40));break;
        case F35_POTARA_PREP:
            time=Tb_TagOptionValue("tag_potara_prep",0);
            snprintf(value,sizeof(value),"%d s",time>=1?time:Tb_TagOptionValue("tag_fusion_prep",4));break;
        case F35_PREP:snprintf(value,sizeof(value),"%d s",Tb_TagOptionValue("tag_fusion_prep",4));break;
        default:
            time=Tb_TagFusionTime(row);
            if((row==F35_DANCE_TIME&&(Tb_TagEternalFlags()&1))||(row==F35_POT_TIME&&(Tb_TagEternalFlags()&2))){
                Ps_Copy(value,"--",sizeof(value));break;
            }
            if(sTagFusionTimeEdit&&row==sTagFusionRow)
                snprintf(value,sizeof(value),sTagFusionTimeField?"%02d:[%02d]":"[%02d]:%02d",time/60,time%60);
            else snprintf(value,sizeof(value),"%02d:%02d",time/60,time%60);
            break;
        }
        Tb_TagOptionText(row-first,row==sTagFusionRow,sTagFusionLabels[row],value);
    }
    {
        f32 x=Tb_TagDetailRight()-6,y=Tb_TagOptionsY(0),end=Tb_TagOptionsY(F35_VISIBLE-1)+22;
        s32 rows=Tb_TagFusionRows();
        f32 top=y+(end-y)*first/rows,bottom=y+(end-y)*(first+F35_VISIBLE)/rows;
        u32 track=Ps_Rgba(11,32,46,0x68),thumb=Ps_Rgba(254,207,86,0x80);
        Ps_Rect(x,y,x+3,end,track,track);Ps_Rect(x,top,x+3,bottom,thumb,thumb);
    }
}
static void Tb_DrawTagSettingsText(void){
    s32 i;
    char value[48];
    for(i=0;i<Tb_TagCameraRows();++i){
        value[0]=0;
        switch(i){
        case TAG_OPT_CINEMA:Ps_Copy(value,Port_SpecialMoveCameras(-1)?"Enabled":"Disabled",48);break;
        case TAG_OPT_CAMERA:Ps_Copy(value,sTagCameras[PortSpectator_Mode()],48);break;
        case TAG_OPT_TARGET:sprintf(value,"%d",PortSpectator_Target()+1);break;
        case TAG_OPT_SPEED:sprintf(value,"%d%%",PortSpectator_Speed());break;
        case TAG_OPT_ZOOM:sprintf(value,"%d%%",PortSpectator_Zoom());break;
        case TAG_OPT_JOINT:Ps_Copy(value,Tb_TagOptionValue("tag_off_joint",1)?"Enabled":"Disabled",48);break;
        default:break;
        }
        Tb_TagOptionText(i,i==sTagSettingsRow,sTagOptions[i],value);
    }
}


static void Tb_TagSharedUpdate(s32 live){
    Ps_Prompt(0,"Confirm");Ps_Prompt(2,"Back");
    if(!Tb_TagSharedLive()||!live)return;
    if(gPad[0].gamePressed&PADG_TRIANGLE){Tb_SetMode(sTagConfigRoom?TB_TAG_ROOM:TB_TAG);sTagConfigRoom=0;sTagDetailReturn=TB_TAG;return;}
    Ps_Move(&sTagSharedCur,7);s32 dir=Ps_Side(),press=(gPad[0].gamePressed&PADG_CROSS)!=0;
    if(!dir&&!press)return;
    if(sTagSharedCur==1||sTagSharedCur==4){
        if(!Tb_TagSharedEditable())return;
        const char *key=sTagSharedCur==1?"tag_off_custom":"tag_off_joint";
        Tb_TagOptionSave(key,!Tb_TagOptionValue(key,1));Snd_PlaySe(1,0);return;
    }
    if(!press)return;sTagDetailReturn=TB_TAG_SHARED;
    switch(sTagSharedCur){
    case 0:sTagBattleRuleRow=0;sTagBattleRuleReturn=sTagConfigRoom?TB_TAG_ROOM:TB_TAG;Tb_SetMode(TB_TAG_BATTLE_RULES);break;
    case 2:sTagHealthRow=sTagHealthSlot=sTagFighterPage=0;Tb_TagHealthSettings(0);Tb_SetMode(TB_TAG_HEALTH);break;
    case 3:sTagRecoveryRow=0;Tb_SetMode(TB_TAG_RECOVERY);break;
    case 5:sTagFusionRow=sTagFusionTimeEdit=0;Tb_SetMode(TB_TAG_FUSION);break;
    case 6:sTagSettingsRow=0;Tb_SetMode(TB_TAG_OPTIONS);break;
    }
    Snd_PlaySe(1,1);
}
static void Tb_DrawTagSharedText(void){
    for(s32 i=0;i<7;++i){char value[48]={0};
        if(i==1||i==4)Ps_Copy(value,Tb_TagOptionValue(i==1?"tag_off_custom":"tag_off_joint",1)?"Enabled":"Disabled",48);
        Tb_TagOptionText(i,i==sTagSharedCur,sTagSharedLabels[i],value);
    }
}

static void Tb_DrawTag(void){
    s32 i;f32 left=Tb_TagWideLeft();
    if(!sTagHomeEntry)Tb_Hosts(TBO_HOSTS_ARMS_CROSSED,408-left,350,250);
    if(Tb_TagOffline()){
        Tb_TagOptionsPlate(sTb->tagCur,TAG_OFF_ROWS);
        return;
    }
    if(sTagHomeEntry){
        Tb_TagOptionsPlate(Tb_TagSetupRow(sTb->tagCur),sTb->tagPreset>=2?10:8);
        return;
    }
    if(!sTb->tagSetup){
        Ps_Panel(TBO_KIT_WINDOW,14+left,96,300,222,0x80);
        for(i=0;i<3;++i){f32 y=110+34.0f*i;Ps_Pill(i==sTb->tagCur?TBO_KIT_SEL:TBO_KIT_BAR,22+left,y,292,y+26,0x80);}
        return;
    }
    Ps_Panel(TBO_KIT_WINDOW,14+left,78,300,sTb->tagPreset>=2?347:321,0x80);
    for(i=0;i<8;++i){f32 y=82+29.0f*Tb_TagSetupRow(i);if(sTb->tagPreset<2&&(i==1||i==2))continue;
        Ps_Pill(i==sTb->tagCur?TBO_KIT_SEL:TBO_KIT_BAR,22+left,y,292,y+23,0x80);}
    {f32 y=82+29.0f*Tb_TagSetupRow(TAG_NET_BATTLE_RULES);
        Ps_Pill(sTb->tagCur==TAG_NET_BATTLE_RULES?TBO_KIT_SEL:TBO_KIT_BAR,22+left,y,292,y+23,0x80);}
}
static void Tb_DrawTagText(void){
    char value[48];s32 i;f32 left=Tb_TagWideLeft();
    static char *labels[8]={"Mode","Team 1","Team 2","Time Limit","Empty Slots","CPU Difficulty","Create Room","Join Room"};
    if(Tb_TagOffline()){
        static char *offlineLabels[TAG_OFF_ROWS]={"Mode","Team 1","Team 2","Time Limit","CPU Difficulty",
            "Custom Presets","Recovery settings","Fighter settings","Battle rules","Select Fighters"};
        for(i=0;i<TAG_OFF_ROWS;++i){
            value[0]=0;
            switch(i){
            case TAG_OFF_MODE:Ps_Copy(value,sTagLocalModes[sTagOfflineMode-1],48);break;
            case TAG_OFF_LEFT:sprintf(value,"%d",sTb->tagLeft);break;
            case TAG_OFF_RIGHT:sprintf(value,"%d",sTb->tagRight);break;
            case TAG_OFF_TIME:
                if(sTb->time==4)Ps_Copy(value,"No limit",48);
                else sprintf(value,"%d s",gBattleTimeLimitTbl[sTb->time+1]);
                break;
            case TAG_OFF_CPU:Ps_Copy(value,sTagDifficulty[sTb->tagDifficulty],48);break;
            case TAG_OFF_PRESETS:Ps_Copy(value,sTagOfflinePresets?"Enabled":"Disabled",48);break;
            default:break;
            }
            Tb_TagOptionText(i,i==sTb->tagCur,offlineLabels[i],value);
        }
        return;
    }
    if(sTagHomeEntry)Tb_TagOptionText(0,sTb->tagCur==TAG_NET_QUICK,"Quick Match","2 vs 2");
    if(!sTb->tagSetup){
        static char *entry[3]={"Quick Match","Create Room","Join Room"};
        for(i=0;i<3;++i){
            if(sTagHomeEntry)Tb_TagOptionText(i,i==sTb->tagCur,entry[i],"");
            else Ps_Text(36+left,Ps_TextTop(123+34.0f*i,.66f),entry[i],.66f,240-left,i==sTb->tagCur?1:0);
        }
        return;
    }
    if(sTagHomeEntry)Tb_TagOptionText(Tb_TagSetupRow(TAG_NET_BATTLE_RULES),sTb->tagCur==TAG_NET_BATTLE_RULES,"Tag Team Settings","");
    else Ps_Text(36+left,Ps_TextTop(93+29.0f*Tb_TagSetupRow(TAG_NET_BATTLE_RULES),.56f),"Battle rules",.56f,240-left,sTb->tagCur==TAG_NET_BATTLE_RULES?1:0);
    if(!sTagHomeEntry)Ps_Text(26+left,65,"CREATE MATCH",.47f,274-left,2);
    for(i=0;i<8;++i){f32 y=82+29.0f*Tb_TagSetupRow(i);if(sTb->tagPreset<2&&(i==1||i==2))continue;
        value[0]=0;
        if(i==0){static char *modes[4]={"2 vs 2","5 vs 5","Free for All","Custom Teams"};Ps_Copy(value,modes[sTb->tagPreset],48);}
        if(i==1||i==2)sprintf(value,(char*)PortOnline_Text("%d slots"),i==1?sTb->tagLeft:sTb->tagRight);
        if(i==3)Ps_Copy(value,sTagTime[sTb->time],48);
        if(i==4)Ps_Copy(value,sTb->tagCPU?"CPU":"Open",48);if(i==5)Ps_Copy(value,sTagDifficulty[sTb->tagDifficulty],48);
        if(sTagHomeEntry)Tb_TagOptionText(Tb_TagSetupRow(i),i==sTb->tagCur,labels[i],value);
        else{
            Ps_Text(36+left,Ps_TextTop(y+11,.56f),labels[i],.56f,126-left,i==sTb->tagCur?1:0);
            Ps_Align(2);Ps_Text(278,Ps_TextTop(y+11,.51f),value,.51f,104,3);Ps_Align(0);
        }
    }
}
static f32 Tb_TagRowStep(void){
    s32 a=Port_TagTeamSlots(0),b=Port_TagTeamSlots(1),rows=a>b?a:b;
    return rows<=3?34.0f:30.0f;
}
static f32 Tb_TagBottom(void){
    s32 a=Port_TagTeamSlots(0),b=Port_TagTeamSlots(1);
    return 116.0f+Tb_TagRowStep()*(f32)(a>b?a:b);
}
static void Tb_DrawTagRoom(void){
    s32 i,team,local=!strcmp(Port_TagCode(),"LOCAL0");f32 bottom=Tb_TagBottom(),step=Tb_TagRowStep();
    f32 left=Tb_TagWideLeft(),right=512-left;
    if(sTb->tagQuick&&Port_TagPhase()<2){Tb_TagPanel(left+14,108,right-14,246);return;}
    if(sTb->tagChatTyping){Tb_TagPanel(28,94,484,322);Tb_TagButton(TBO_KIT_BAR,40,276,472,305,0x80);return;}
    for(team=0;team<2;++team){
        f32 x=team?262.0f:14.0f+left;
        Tb_TagPanel(x,78.0f,team?right-14.0f:250.0f,bottom+1.0f);
    }
    for(i=0;i<Port_TagSlots();++i){
        f32 x=Port_TagTeam(i)?269.0f:21.0f+left,y=116.0f+step*(f32)Port_TagTeamIndex(i);
        s32 occupied=Port_TagPlayerName(i)[0]!=0;
        Tb_TagButton(!sTb->tagRoomAction&&i==sTb->tagRoomCur?TBO_KIT_SEL:i==sTb->tagMoving?TBO_KIT_GOLD:TBO_KIT_BAR,
                x,y,Port_TagTeam(i)?right-21.0f:243.0f,y+step-8.0f,occupied?0x80:0x58);
    }
    if(bottom+48.0f<=320.0f){
        if(strcmp(Port_TagCode(),"LOCAL0"))Tb_TagPanel(14+left,bottom+9,282,bottom+47);
        Tb_TagButton(sTb->tagRoomAction?TBO_KIT_SEL:TBO_KIT_BAR,local?152+left:292,bottom+14,local?360-left:498-left,bottom+43,Port_TagCanStart()?0x80:0x58);
    }
}
static void Tb_DrawTagRoomText(void){
    char line[128];s32 i,team,local=!strcmp(Port_TagCode(),"LOCAL0");
    f32 step=Tb_TagRowStep(),bottom=Tb_TagBottom();
    f32 left=Tb_TagWideLeft(),right=512-left;
    if(sTb->tagQuick&&Port_TagPhase()<2){
        s32 seconds=sTb->modeT/60;
        Ps_Align(1);Ps_Text(256,145,Port_TagPhase()?"Connecting players...":"Searching for players...",.90f,430-2*left,1);
        sprintf(line,"%d:%02d",seconds/60,seconds%60);Ps_TextRaw(256,194,line,.74f,120,0);Ps_Align(0);
        return;
    }
    if(sTb->tagChatTyping){
        Ps_Text(44,107,"ROOM CHAT",.65f,410,3);
        for(i=0;i<Port_TagChatCount();++i)Ps_TextRaw(44,141+i*20,(char*)Port_TagChatLine(i),.43f,420,0);
        if(sTb->tagChatLen)Ps_TextRaw(48,284,sTb->tagChat,.46f,410,0);else Ps_Text(48,284,"Type a message...",.46f,410,4);
        Ps_Text(44,309,"Enter to send. Esc to close.",.35f,410,3);return;
    }
    for(team=0;team<2;++team){
        f32 x=team?279.0f:31.0f+left;
        Ps_Text(x,94,Port_TagFreeForAll()?"FIGHTERS":team?"TEAM 2":"TEAM 1",.66f,130,team?1:3);
        sprintf(line,Tb_Fmt(Port_TagTeamCount(team)==1?"%d fighter":"%d fighters"),Port_TagTeamCount(team));
        Ps_Align(2);Ps_TextRaw(team?right-31:233,97,line,.40f,76,0);Ps_Align(0);
    }
    for(i=0;i<Port_TagSlots();++i){
        const char *name=Port_TagPlayerName(i);f32 x=Port_TagTeam(i)?281.0f:33.0f+left,y=116.0f+step*(f32)Port_TagTeamIndex(i);
        f32 centre=y+(step-8.0f)*.5f;
        if(Port_TagCPU(i))sprintf(line,"CPU %02d",Port_TagTeamIndex(i)+1);
        else Ps_Copy(line,name[0]?name:(char*)PortOnline_Text("Empty"),sizeof(line));
        Ps_TextRaw(x,Ps_TextTop(centre,.60f),line,.60f,142-left,!sTb->tagRoomAction&&i==sTb->tagRoomCur?1:name[0]?0:4);
        if(Port_TagCPU(i)){Ps_Align(2);Ps_Text(Port_TagTeam(i)?right-33:231,Ps_TextTop(centre,.40f),sTagDifficulty[Port_TagDifficulty(i)],.40f,76,3);Ps_Align(0);}
    }
    if(!local){
        if(bottom+48.0f<=320.0f){Ps_Text(28+left,bottom+18,"ROOM CODE",.38f,120,3);Ps_TextRaw(28+left,bottom+32,(char*)Port_TagCode(),.64f,240,1);}
        else {Ps_Align(1);Ps_TextRaw(256,66,(char*)Port_TagCode(),.58f,180,1);Ps_Align(0);}
    }
    if(bottom+48.0f<=320.0f){Ps_Align(1);Ps_Text(local?256:395-left*.5f,Ps_TextTop(bottom+28.0f,.62f),Port_TagHost()?"Choose Fighters":"Waiting for host",.62f,188-left,sTb->tagRoomAction?1:0);Ps_Align(0);}
}
static void Tb_DrawJoin(void) {
    s32 c;
    f32 shift=sTagHomeEntry?73.0f:0.0f;

    Tb_Hosts(TBO_HOSTS_PUZZLED, 432.0f, 350.0f, 200.0f);
    for (c = 0; c < CODE_LEN; c++) { /* the code's six boxes */
        f32 x = shift+34.0f+50.0f*(f32)c;

        Tb_TagButton(c == sTb->codeLen ? TBO_KIT_SEL : TBO_KIT_BAR, x, 68.0f, x + 44.0f, 104.0f, 0x80);
    }
    Tb_TagPanel(14.0f+shift,112.0f,352.0f+shift,sTb->tagJoin?324.0f:348.0f);
}

static void Tb_DrawJoinText(void) {
    char one[2] = {0, 0};
    s32 c;
    f32 shift=sTagHomeEntry?73.0f:0.0f;

    Ps_Align(1);
    for (c = 0; c < CODE_LEN; c++) {
        f32 x = shift+56.0f+50.0f*(f32)c;

        one[0] = c < sTb->codeLen ? sTb->code[c] : (c == sTb->codeLen && (sTb->frames / 16) & 1 ? '_' : ' ');
        Ps_TextRaw(x, Ps_TextTop(86.0f, 1.0f), one, 1.0f, 36.0f, c < sTb->codeLen ? 3 : 0); /* (what is typed: a value) */
    }
    Ps_Align(0);
    Tb_Keypad(24.0f+shift, 138.0f, KEY_ROWS, sTbKeys, sTb->tagJoin?sTagJoinBtn:sTbJoinBtn, sTb->tagJoin ? 3 : 4, 34.0f);
}

static void Tb_DrawAddr(void) {
    Tb_Hosts(TBO_HOSTS_PUZZLED, 432.0f, 350.0f, 200.0f);
    Ps_Pill(TBO_KIT_BAR, 24.0f, 66.0f, 342.0f, 98.0f, 0x80);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 110.0f, 352.0f, 324.0f, 0x80);
}

static void Tb_DrawAddrText(void) {
    static char line[ADDR_LEN + 2];

    Ps_Copy(line, sTb->addr, ADDR_LEN + 2);
    Ps_Cat(line, (sTb->frames / 16) & 1 ? "_" : " ", ADDR_LEN + 2);
    if (sTb->addrLen == 0 && (sTb->frames / 16) & 1) {
        Ps_Text(38.0f, Ps_TextTop(82.0f, 0.5f), "THE OWNER'S ADDRESS:PORT", 0.5f, 290.0f, 4);
    } else {
        Ps_Text(38.0f, Ps_TextTop(82.0f, 0.78f), line, 0.78f, 290.0f, 3);
    }
    Ps_Text(26.0f, Ps_TextTop(104.0f, 0.4f), "NO :PORT TYPED: PORT 7000", 0.4f, 300.0f, 0);
    Tb_Keypad(24.0f, 122.0f, ADDR_ROWS, sTbAddrKeys, sTbAddrBtn, 3, 31.0f);
}

static void Tb_DrawWait(void) {
    if (sTb->found) {
        Tb_Hosts(TBO_HOSTS_CHEER, 426.0f, 350.0f, 180.0f);
    } else {
        Tb_Hosts(TBO_HOSTS_BINOCULARS, 434.0f, 350.0f, 210.0f);
    }
    Tb_Radar(264.0f, 188.0f, 80.0f);
    Ps_Panel(TBO_KIT_WINDOW, 10.0f, 84.0f, 180.0f, 246.0f, 0x80);
    Ps_Panel(TBO_KIT_WINDOW, 176.0f, 292.0f, 348.0f, 328.0f, 0x80); /* the search's clock (a window, not a bar to choose) */
}

/* A name in capitals, as these pages write theirs (the letters A to Z only: a translation's others stay). */
static void Tb_Upper(char *out, const char *text, s32 size) {
    s32 i;

    for (i = 0; text[i] != 0 && i < size - 1; i++) {
        out[i] = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 'a' + 'A') : text[i];
    }
    out[i] = 0;
}

static void Tb_DrawWaitText(void) {
    static char line[96], region[64];
    s32 secs = (sTb->frames - sTb->waitFrom) / 60;
    const char *code = getenv("BT4_RENDER_TBO") != NULL ? "YUH9JP" : Port_LobbyCode();

    if (sTb->host == 2) {
        s32 n = sTb->waitBack==TB_RANKED?0:Port_LobbyQueueWaiting(sTb->queue);

        Ps_Text(22.0f, 94.0f, sTb->waitBack==TB_RANKED?"Ranked":"QUICK MATCH", 0.56f, 0.0f, 0);
        Ps_Align(1);
        Ps_Text(95.0f, 124.0f, sTb->waitBack!=TB_RANKED&&sTb->queue ? "TEAMS" : "ONE ON ONE", 0.86f, 156.0f, 1);
        Ps_Align(0);
        s32 widen = Port_LobbyWiden(), y = 214;
        const char *from = Port_LobbyRivalRegion();

        if (sTb->found && from[0] != 0) { /* where the matchmaking service placed the rival */
            Tb_Upper(region, from, sizeof(region));
            Ps_Text(22.0f, 172.0f, "YOUR RIVAL IS FROM", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, region, 0.46f, 150.0f, 5);
        } else if (sTb->region > 0 && sTb->region < QK_REGIONS - 1 && widen > 0 && secs >= widen) {
            Ps_Text(22.0f, 172.0f, "NO ONE THERE:", 0.46f, 150.0f, 0); /* (a region's search takes everyone now) */
            Ps_Text(22.0f, 190.0f, "SEARCHING EVERYWHERE", 0.46f, 150.0f, 0);
        } else if (sTb->region > 0 && sTb->region < QK_REGIONS - 1) {
            Ps_Text(22.0f, 172.0f, "PLAYERS IN", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, sTbRegionName[sTb->region], 0.46f, 150.0f, 5);
            sprintf(line, Tb_Fmt("FIRST, EVERYONE AFTER %d S"), (int)(widen > 0 ? widen : QK_REGION_WIDEN));
            Ps_Text(22.0f, 210.0f, line, 0.4f, 150.0f, 3);
            y = 230;
        } else if (sTb->region == 0 && widen > 0 && secs >= widen) {
            Ps_Text(22.0f, 172.0f, "NO ONE NEARBY:", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "SEARCHING EVERYWHERE", 0.46f, 150.0f, 0);
        } else if (sTb->region == 0 && widen > 0) {
            Ps_Text(22.0f, 172.0f, "LOOKING FOR A RIVAL", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "NEAR YOU FIRST", 0.46f, 150.0f, 0);
        } else {
            Ps_Text(22.0f, 172.0f, "THE SERVICE PAIRS YOU", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "WITH THE NEXT RIVAL", 0.46f, 150.0f, 0);
        }
        if (n > 0) {
            sprintf(line, Tb_Fmt("%d IN THIS QUEUE"), (int)n);
            Ps_Text(22.0f, (f32)y, line, 0.42f, 150.0f, 5);
        }
    } else if (sTb->host) {
        Ps_Text(22.0f, 94.0f, "ROOM CODE", 0.56f, 0.0f, 0);
        Ps_Align(1);
        if (code[0] != 0) {
            Ps_TextRaw(95.0f, 120.0f, (char *)code, 1.2f, 156.0f, 0);
        } else {
            Ps_Text(95.0f, 130.0f, "GETTING A CODE...", 0.5f, 156.0f, 0);
        }
        Ps_Align(0);
        Ps_Text(22.0f, 172.0f, code[0] != 0 ? "GIVE THIS CODE TO" : "ASKING THE", 0.46f, 150.0f, 0);
        Ps_Text(22.0f, 190.0f, code[0] != 0 ? "YOUR RIVAL" : "MATCHMAKING SERVICE", 0.46f, 150.0f, 0);
        if (Port_LobbyOther()) {
            Ps_Text(22.0f, 214.0f, "ANOTHER VERSION TRIED", 0.42f, 150.0f, 3);
        }
    } else {
        Ps_Text(22.0f, 94.0f, "JOINING ROOM", 0.56f, 0.0f, 0);
        Ps_Align(1);
        Ps_TextRaw(95.0f, 120.0f, sTb->code, 1.2f, 156.0f, 0);
        Ps_Align(0);
        Ps_Text(22.0f, 172.0f, "LOOKING FOR", 0.46f, 150.0f, 0);
        Ps_Text(22.0f, 190.0f, "THE HOST...", 0.46f, 150.0f, 0);
    }
    Ps_Align(1);
    if (sTb->found) {
        Ps_Text(262.0f, 302.0f, "YOUR RIVAL IS HERE!", 0.56f, 164.0f, 5);
    } else {
        sprintf(line, Tb_Fmt(sTb->host==2?"SEARCHING...  %d:%02d":"WAITING...  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
        Ps_Text(262.0f, 302.0f, line, 0.52f, 164.0f, 0);
    }
    Ps_Align(0);
}

static void Tb_DrawBlock(void) {
    Ps_Panel(TBO_KIT_WINDOW, 60.0f, 96.0f, 452.0f, 316.0f, 0x80);
    Tb_Hosts(TBO_HOSTS_PUZZLED, 404.0f, 120.0f, 92.0f);
    Ps_Pill(TBO_KIT_GOLD, 206.0f, 282.0f, 306.0f, 306.0f, 0x80);
}

static void Tb_DrawBlockText(void) {
    static char parts[96];
    const char *t = Port_DataFingerprintText();
    const char *m = t;
    s32 n;

    if(sTb->blockBack==TB_TAG||(sTb->blockBack==TB_JOIN&&sTb->tagJoin)){
        Ps_Heading(80,108,"Unable to Connect",.9f,250,0x80);
        Ps_Text(80,150,"Tag Team requires matching BT4 builds",.52f,275,0);
        Ps_Text(80,172,"and the same B14 Rev2 data on every computer.",.52f,275,0);
        Ps_Text(80,207,"Game data verification has not passed.",.48f,275,3);
        Ps_Text(80,232,"Check your game files, then try again.",.48f,275,0);
        Ps_Align(1);Ps_Text(256,285,"BACK",.56f,90,1);Ps_Align(0);return;
    }

    Ps_Heading(80.0f, 108.0f, "Cannot Go Online", 0.9f, 250.0f, 0x80);
    Ps_Msg(80.0f, 146.0f, "Online matches are only between", 1.0f, 0x80);
    Ps_Msg(80.0f, 166.0f, "two matching BT4 B14 Rev2 builds.", 1.0f, 0x80);
    while (*m != 0 && strncmp(m, "modified:", 9) != 0) {
        m++;
    }
    if (*m != 0) { /* which parts differ, as the data check says it */
        Ps_Copy(parts, "Changed: ", 96);
        Ps_Cat(parts, m + 10, 9 + 81);
    } else if (Port_DataFingerprint(NULL) == 1) {
        sprintf(parts, "Your data differs from BT4 B14 Rev2.");
    } else {
        sprintf(parts, "BT4 data verification has not passed.");
    }
    for (n = 0; parts[n] != 0; n++) {
        if (parts[n] == ',') {
            parts[n] = ' ';
        }
    }
    Ps_Msg(80.0f, 196.0f, parts, 1.0f, 0x80);
    Ps_Msg(80.0f, 226.0f, "Use this BT4 build on both computers.", 1.0f, 0x80);
    Ps_Msg(80.0f, 246.0f, "(Original BT3 and other mods use different data.)", 1.0f, 0x70);
    Ps_Align(1);
    Ps_Text(256.0f, 285.0f, "BACK", 0.56f, 0.0f, 1);
    Ps_Align(0);
}

/* The name's window: over everything else on the screen (drawn last). */
static void Tb_DrawName(void) {
    static char line[40];

    Ps_Panel(TBO_KIT_WINDOW, 64.0f, 62.0f, 448.0f, 340.0f, 0x80);
    Ps_Text(84.0f, 70.0f, sTb->loginField == 2 ? "Type your password" : "TYPE YOUR NAME", 0.6f, 0.0f, 2);
    Ps_Pill(TBO_KIT_BAR, 84.0f, 94.0f, 428.0f, 124.0f, 0x80);
    if (sTb->loginField == 2) {
        const s32 count = sTb->typedLen > 32 ? 32 : sTb->typedLen;
        memset(line, '*', count);
        line[count] = 0;
    } else Ps_Copy(line, sTb->typed, 40);
    Ps_Cat(line, (sTb->frames / 16) & 1 ? "_" : " ", 40);
    Ps_TextRaw(100.0f, 97.0f, line, 0.86f, 310.0f, 1);
    Tb_Keypad(94.0f, 134.0f, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4, 34.0f);
}

static void Tb_DrawSpar(void) {
    Tb_Hosts(TBO_HOSTS_CHEER, 406.0f, 350.0f, 200.0f);
    Tb_DrawRows(3, sTb->spCur, 110.0f);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 230.0f, 300.0f, 326.0f, 0x80);
}

static void Tb_DrawSparText(void) {
    static char line[64];
    s32 secs = (sTb->frames - sTb->waitFrom) / 60;

    Ps_Text(26.0f, 76.0f, "SPARRING AT THE TOURNAMENT", 0.6f, 270.0f, 2);
    Ps_Text(36.0f, 115.0f, "You", 0.66f, 70.0f, sTb->spCur == 0 ? 1 : 0);
    Ps_Text(36.0f, 149.0f, "Partner", 0.66f, 80.0f, sTb->spCur == 1 ? 1 : 0);
    Ps_Text(36.0f, 183.0f, "Start Training", 0.66f, 200.0f, sTb->spCur == 2 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 117.0f, Tb_Fighter(sTb->spMe), 0.54f, 170.0f, 3);
    Ps_Text(266.0f, 151.0f, Tb_Fighter(sTb->spFoe), 0.54f, 170.0f, 3);
    Ps_Align(0);
    Ps_Text(28.0f, 240.0f, sTb->host == 2 ? "QUICK MATCH SEARCH" : "JOINING A LOBBY", 0.5f, 260.0f, 2);
    sprintf(line, Tb_Fmt("SEARCHING  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
    Ps_Text(28.0f, 264.0f, line, 0.52f, 260.0f, 5);
    Ps_Text(28.0f, 292.0f, "THE MATCH STARTS THE MOMENT", 0.42f, 260.0f, 0);
    Ps_Text(28.0f, 308.0f, "YOUR RIVAL ARRIVES", 0.42f, 260.0f, 0);
}

static void Tb_DrawQuick(void) {
    Tb_Hosts(TBO_HOSTS_MIC_WAVE, 404.0f, 350.0f, 240.0f);
    Tb_DrawRows(3, sTb->qkCur, 110.0f);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 230.0f, 300.0f, 330.0f, 0x80);
}

static void Tb_DrawQuickText(void) {
    static char line[128];
    static char *tagModes[] = {"One on One","Free for All","2 vs 2","5 vs 5"};
    s32 q;

    Ps_Text(26.0f, 76.0f, "PICK YOUR BATTLE", 0.62f, 0.0f, 2);
    Ps_Text(36.0f, 115.0f, "Battle", 0.66f, 110.0f, sTb->qkCur == 0 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 117.0f, sTb->quickFromTag ? (char*[]){"ONE ON ONE","FREE FOR ALL (6)","2 VS 2","5 VS 5"}[sTb->queue] : (sTb->queue ? "TEAMS (UP TO 5)" : "ONE ON ONE"), 0.54f, 140.0f, 3);
    Ps_Align(0);
    Ps_Text(36.0f, 149.0f, "Region", 0.66f, 110.0f, sTb->qkCur == 1 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 151.0f, sTbRegionName[sTb->region], 0.54f, 150.0f, 3);
    Ps_Align(0);
    Ps_Text(36.0f, 183.0f, "Search", 0.66f, 110.0f, sTb->qkCur == 2 ? 1 : 0);
    Ps_Text(28.0f, 238.0f, "WAITING RIGHT NOW", 0.52f, 0.0f, 2);
    for (q = sTb->quickFromTag?1:0; q < (sTb->quickFromTag?4:2); q++) {
        s32 row=q-(sTb->quickFromTag?1:0);
        s32 n = getenv("BT4_RENDER_TEST")?-1:sTb->quickFromTag?Port_TagQueueWaiting(q-1):Port_LobbyQueueWaiting(q);
        f32 y=sTb->quickFromTag?255.0f+17.0f*(f32)row:262.0f+22.0f*(f32)row;
        char *label=sTb->quickFromTag?tagModes[q]:(q?"Teams":"One on One");

        Ps_Text(36.0f, y, label, 0.56f, 120.0f, q == sTb->queue ? 1 : 0);
        if (n < 0) {
            sprintf(line, "...");
        } else {
            sprintf(line, Tb_Fmt("%d WAITING"), (int)n);
        }
        Ps_Align(2);
        Ps_Text(286.0f, y, line, 0.5f, 120.0f, n > 0 ? 5 : 3);
        Ps_Align(0);
    }
    /* (the queues count everyone; what the region choice means instead of the rules, which the hosts' line says) */
    sprintf(line, Tb_Fmt("PLAYERS THERE FIRST, EVERYONE AFTER %d S"), (int)QK_REGION_WIDEN);
    Ps_Text(28.0f, 317.0f, sTb->queue?"NO TIME LIMIT - 114% SPEED":sTb->region == 0 ? "RIVALS NEAR YOU FIRST, THEN ANYWHERE" : sTb->region == QK_REGIONS - 1 ? "THE NEXT RIVAL, WHEREVER: THE FASTEST" : line,
            0.42f, 264.0f, 3);
}

static void Tb_DrawProfile(void) {
    Tb_Hosts(TBO_HOSTS_THUMBS_UP, 408.0f, 350.0f, 250.0f);
    Tb_DrawRows(PR_COUNT, sTb->prCur, 110.0f);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 148.0f, 300.0f, 249.0f, 0x80);
}

static void Tb_DrawProfileText(void) {
    static char value[PR_COUNT][32];
    static char *label[PR_COUNT] = {"Name"};
    s32 i;
    Bt4RankedView ranked;

    Ps_Copy(value[PR_NAME], Port_NetNameGet(), 32);
    Ps_Text(26.0f, 76.0f, "PLAYER CARD", 0.62f, 0.0f, 2);
    for (i = 0; i < PR_COUNT; i++) {
        f32 y = 110.0f + 34.0f * (f32)i;

        Ps_Text(36.0f, Ps_TextTop(y + 13.0f, 0.66f), label[i], 0.66f, 110.0f, i == sTb->prCur ? 1 : 0);
        Ps_Align(2);
        Ps_TextRaw(252.0f, Ps_TextTop(y + 13.0f, 0.54f), value[i], 0.54f, 126.0f, 3);
        Ps_Align(0);
    }

    Ps_Text(26.0f, 162.0f, "Ranked record", 0.62f, 260.0f, 2);
    Tb_RankedUiView(&ranked);
    if (ranked.state == 1) {
        char wins[16], losses[16];
        snprintf(wins, sizeof(wins), "%d", ranked.wins);
        snprintf(losses, sizeof(losses), "%d", ranked.losses);
        Ps_Text(36.0f, 191.0f, "Ranked wins", 0.60f, 170.0f, 0);
        Ps_Text(36.0f, 220.0f, "Ranked losses", 0.60f, 170.0f, 0);
        Ps_Align(2);
        Ps_TextRaw(274.0f, 191.0f, wins, 0.60f, 56.0f, 3);
        Ps_TextRaw(274.0f, 220.0f, losses, 0.60f, 56.0f, 3);
        Ps_Align(0);
    } else {
        Ps_Text(36.0f, 193.0f, ranked.state < 0 ? "Ranked service unavailable" : "Loading Ranked status...", 0.58f, 230.0f, 3);
    }
}

/* ---------------------------------------------------------------------------------------------- the lobby */
#define TB_BOX_LINE 224 /* (a line of the box, in the game's 16-bit letters) */
/* A lobby of up to eight (port/src/gs/net_lobby.c; docs/port/README.md, "Lobbies"): the owner's game keeps it, this
   page shows the copy every member has (Port_LobbyView) and leaves its wishes with Port_LobbyDo. On the left the
   eight places (1P and 2P play, the six others watch), on the right the code, the rules and the buttons; the box at
   the foot of the screen has what happened last (who came and went, the matches, the chat). The owner moves people
   (a name, Move, then the place: the two swap), removes them, and changes the rules with left / right. When the
   owner starts a match every copy goes into it from here, and comes back here when it ends (the game is put back to
   this moment: gs/state.c). */
#define LB_ROWS LOBBY_CLASSIC_SLOTS
#define LB_RULES 8
#define LB_BTN LB_RULES /* The rule rows followed by two rows of buttons. */
#define LB_POP_MEMBER 1
#define LB_POP_LEAVE 2
#define LB_POP_CALLOFF 3 /* the owner switches a lobby with a tournament on back to Versus: called off first */
#define LB_ACT_START 1
#define LB_ACT_READY 2
#define LB_ACT_CHAT 3
#define LB_ACT_LEAVE 4
#define LB_ACT_BRACKET 5


static char *sTbBattleName[5] = {"SINGLE BATTLE", "TEAM BATTLE", "DP BATTLE: 10 DP", "DP BATTLE: 15 DP", "DP BATTLE: 20 DP"};
static char *sTbRuleName[LB_RULES] = {"Mode", "Battle", "Time Limit", "Game Speed", "Rollback", "Input Delay", "Beam Clash", "Balance Z Warriors"};
/* The rule of the page's row i (the mode first, then the lobby's own in their order: LOBBY_RULE_). In Tournament
   the battle's row is the Entrants rule (a tournament's matches are single battles). */
static s32 Tb_LbRule(s32 i) {
    return i == 0 ? LOBBY_RULE_MODE : i == 1 && sTbLv.mode ? LOBBY_RULE_ENTRANTS :
        i == 7 ? LOBBY_RULE_ZW_BALANCE : i == 6 ? LOBBY_RULE_BEAM_CLASH : i - 1;
}

static char *Tb_RuleName(s32 i) {
    return Tb_LbRule(i) == LOBBY_RULE_ENTRANTS ? "Entrants" : sTbRuleName[i];
}

/* A rule row that cannot change now (the owner's): the entrants while a tournament is on. */
static s32 Tb_RuleFixed(s32 i) {
    return (Tb_LbRule(i) == LOBBY_RULE_ENTRANTS && sTbLv.tour == 1) ||
           ((Tb_LbRule(i) == LOBBY_RULE_BEAM_CLASH || Tb_LbRule(i) == LOBBY_RULE_ZW_BALANCE) && sTbLv.mode);
}
/* What the lobby says, written by port/src/gs/net_lobby.c in English: here so that the translation file has them
   (a whole line is looked up where it is drawn; a line with a name in it is matched by its end, Tb_LobbyLine). */
static char *sTbLobbyLines[] = {
    "The owner went back to the lobby.",
    "The two players could not connect to each other.",
    "The lobby was closed by its owner.",
    "The lobby's owner removed you from the lobby.",
    "The connection to the lobby's owner was lost: the lobby is closed.",
    "This lobby is full (8 places).",
    "The lobby owner's game is a different version: joining needs the same release.",
    "The game at that address is a different version: joining needs the same release.",
    "Someone with another version of the game tried to join.",
    "The lobby owner's game data are not the same as yours (a modified disc image or mods on one side): you cannot join.",
    "That address is not known.",
    "No socket could be opened.",
    "Lobbies need the game's state list (the .mem file beside the program): copy all the files of the release.",
    "The tournament was called off.",
    "The match will be played again.",
    "No winner: the match will be played again.",
    "The players' results differ: the match will be played again.",
    "Only one player's result came: the match will be played again.",
    "The two games disagree on this match: the owner chooses the winner.",
};
/* What the network says when a join or a Watch fails (port/src/gs/net.c, net_match.c, in English: here so that the
   translation file has them; the hosts say them in their box, Tb_Say, which looks the whole line up). */
static char *sTbNetLines[] = {
    "The host's game data are not the same as yours (a modified disc image or mods on one side): you cannot watch this match.",
    "This match already has as many spectators as it can take (6).",
    "The host does not let anyone watch its matches.",
    "This match cannot be watched (it was not started from the online menus).",
    "That is the address of the player who joined, not of the host: spectators connect to the host.",
    "This match is a lobby's: join the lobby (its code, or its owner's address) to watch it.",
    "The host's game is a different version: watching needs the same release as the host's.",
    "No answer from the host. Check the address and port. Watching a match needs a release newer than 0.1.38.7 on the host as well (an older host does not answer spectators).",
    "Your game data and the other player's are not the same (a modified disc image or mods on one side): an online match needs the same on both.",
    "Too many have asked to watch that room in the last two minutes; try again soon.",
    "No room with that code, or the matchmaking service does not take spectators yet. (Codes last ten minutes; a host on 0.1.38.7 or older gives its room up when the match begins.)",
    "The matchmaking service could not be reached (is the network up?).",
    "Too many wrong codes from this address; try again in an hour.",
};
#define TB_LOBBY_NAMED 11
static char *sTbLobbyNamed[TB_LOBBY_NAMED] = {"%s joined the lobby", "%s left the lobby", "%s was removed from the lobby", "%s lost the connection to the lobby",
                                              "%s won the match", "%s won by walkover", "%s is the champion!",
                                              "%s lost the connection: the place is held for 90 s", "%s is back in the tournament",
                                              "%s did not come back in time", "%s won the match (the owner's choice)"};

/* `fmt` (in the chosen language: Tb_Fmt) with its %s parts the names a, b and its %d the number. */
static void Tb_Subst(char *out, s32 size, char *fmt, const char *a, const char *b, s32 num) {
    char *f = Tb_Fmt(fmt);
    s32 n = 0;
    s32 names = 0;

    while (*f != 0 && n < size - 1) {
        if (f[0] == '%' && f[1] == 's') {
            const char *v = names++ == 0 ? a : b;

            while (v != NULL && *v != 0 && n < size - 1) {
                out[n++] = *v++;
            }
            f += 2;
        } else if (f[0] == '%' && f[1] == 'd') {
            char digits[16];
            s32 k = 0;

            sprintf(digits, "%d", (int)num);
            while (digits[k] != 0 && n < size - 1) {
                out[n++] = digits[k++];
            }
            f += 2;
        } else if (f[0] == '%' && f[1] == '%') {
            out[n++] = '%';
            f += 2;
        } else {
            out[n++] = *f++;
        }
    }
    out[n] = 0;
}

/* A line of the lobby's (a note or an error) in the chosen language: a whole line by the translation file, a line
   with a name in it by its end, "Match N: A vs B" by its parts; anything else as it is. */
static void Tb_LobbyLine(char *out, s32 size, const char *in) {
    s32 len = Ps_Len(in);
    s32 k;

    for (k = 0; k < TB_LOBBY_NAMED; k++) {
        char *end = sTbLobbyNamed[k] + 2; /* (what follows the name) */
        s32 e = Ps_Len(end);

        if (len > e && strcmp(in + len - e, end) == 0) {
            char name[24];
            s32 i;

            for (i = 0; i < len - e && i < 23; i++) {
                name[i] = in[i];
            }
            name[i] = 0;
            Tb_Subst(out, size, sTbLobbyNamed[k], name, NULL, 0);
            return;
        }
    }
    if (strncmp(in, "Tournament: ", 12) == 0) { /* "Tournament: N entrants" */
        const char *p = in + 12;
        s32 num = 0;

        while (*p >= '0' && *p <= '9') {
            num = num * 10 + (*p++ - '0');
        }
        if (strcmp(p, " entrants") == 0) {
            Tb_Subst(out, size, "Tournament: %d entrants", NULL, NULL, num);
            return;
        }
    }
    if (strncmp(in, "Match ", 6) == 0) {
        const char *p = in + 6;
        s32 num = 0;

        while (*p >= '0' && *p <= '9') {
            num = num * 10 + (*p++ - '0');
        }
        if (p[0] == ':' && p[1] == ' ') {
            char a[24];
            char b[24];
            s32 i = 0;

            p += 2;
            while (*p != 0 && strncmp(p, " vs ", 4) != 0 && i < 23) {
                a[i++] = *p++;
            }
            a[i] = 0;
            if (strncmp(p, " vs ", 4) == 0) {
                Ps_Copy(b, p + 4, 24);
                Tb_Subst(out, size, "Match %d: %s vs %s", a, b, num);
                return;
            }
        }
    }
    (void)sTbLobbyLines; /* (they are translated as whole lines, by Ps_Copy) */
    (void)sTbNetLines;
    Ps_Copy(out, in, size); /* (a whole line of the file in its language, as it is otherwise) */
}

/* The value of the page's rule row i. */
static void Tb_RuleValue(char *out, s32 i) {
    PortLobbyView *v = &sTbLv;

    switch (Tb_LbRule(i)) {
    case LOBBY_RULE_MODE:
        Ps_Copy(out, v->mode ? "TOURNAMENT" : "VERSUS", 32);
        break;
    case LOBBY_RULE_ENTRANTS:
        sprintf(out, Tb_Fmt("%d PLAYERS"), (int)v->entrants);
        break;
    case LOBBY_RULE_BATTLE:
        Ps_Copy(out, sTbBattleName[v->battle % 5], 32);
        break;
    case LOBBY_RULE_TIME:
        Ps_Copy(out, sTbTime[v->time % 5], 32);
        break;
    case LOBBY_RULE_SPEED:
        sprintf(out, v->speed == Port_NetSpeedStandard() ? Tb_Fmt("%d%% (STANDARD)") : Tb_Fmt("%d%%"), (int)v->speed);
        break;
    case LOBBY_RULE_ROLLBACK:
        if (v->rollback == 10) {
            Ps_Copy(out, "Automatic", 32);
        } else if (v->rollback <= 0) {
            Ps_Copy(out, "OFF", 32);
        } else {
            sprintf(out, Tb_Fmt("UP TO %d FRAMES"), (int)v->rollback);
        }
        break;
    case LOBBY_RULE_BEAM_CLASH:
        Ps_Copy(out, !v->mode && v->longBeamClash ? "Extended" : "Standard", 32);
        break;
    case LOBBY_RULE_ZW_BALANCE:
        Ps_Copy(out, v->mode ? "Unavailable" : v->zwBalanceOff ? "Disabled" : "Enabled", 32);
        break;
    default:
        Tb_DelayText(out, v->delay - 1); /* (the lobby's 0 is automatic, else the frames + 1) */
        break;
    }
}

/* The page opens (from New Lobby, Join with a lobby's code, Join by Address, or the screens opened with a lobby on). */
static void Tb_LobbyOpen(void) {
    /* the hosts of the page it comes from go off to the right while the lobby's windows come in from the left (the
       lobby's page has no room for them) */
    s32 join = sTb->mode == TB_JOIN || sTb->mode == TB_ADDR;

    sTb->lbHostPose = sTb->mode == TB_HUB ? TBO_HOSTS_MIC_WAVE : sTb->mode == TB_CREATE ? TBO_HOSTS_ARMS_CROSSED : join ? TBO_HOSTS_PUZZLED
                    : sTb->mode == TB_WAIT ? (sTb->found ? TBO_HOSTS_CHEER : TBO_HOSTS_BINOCULARS) : -1;
    sTb->lbHostX = sTb->mode == TB_HUB ? 396.0f : sTb->mode == TB_CREATE ? 408.0f : join ? 432.0f : sTb->found ? 426.0f : 434.0f;
    sTb->lbHostH = sTb->mode == TB_HUB ? 262.0f : sTb->mode == TB_CREATE ? 250.0f : join ? 200.0f : sTb->found ? 180.0f : 210.0f;
    sTb->lbPopClose = 0;
    sTb->lbHostT = 0;
    sTb->lbSeenState = sTbLv.state;
    sTb->lbTourSeen = sTbLv.tourGen;
    sTb->lbCol = 1;
    sTb->lbPlace = 0;
    sTb->lbRight = LB_BTN;
    sTb->lbPicked = -1;
    sTb->lbPop = 0;
    sTb->lbChat = 0;
    sTb->ended = Port_NetSessionsEnded();
    Port_LobbyCancel(); /* (the search that found it: the lobby has its socket now) */
    Tb_SetMode(TB_LOBBY);
}

/* New Lobby: a lobby owned by this game, with a code (byCode) or on this PC's port (Host by Address); the rules to
   begin with are the last ones set on a lobby's page (Tb_LobbyKeepRules). */
static void Tb_LobbyCreate(s32 byCode,s32 listed) {
    if (!Tb_Vanilla(0)) {
        return;
    }
    Snd_PlaySe(1, 1);
    Tb_SaveChoices(); /* (the port) */
    Port_LobbyCancel();
    Port_NetNameSet(Port_NetNameGet());
    {
        extern int Port_LobbyCreateAccess(int,int,int,int,int,int,int,int,int);
        Port_LobbyCreateAccess(byCode,byCode?0:sTb->port,sTb->battle,sTb->time,sTb->speed,
                               sTb->roll,sTb->delay+1,listed,sTb->lbTournamentRequest);
    }
    Port_LobbyView(&sTbLv);
    Tb_LobbyOpen();
}

/* The owner's rules, kept for the next lobby when they change (they were Create Room's choices before 0.1.39). */
static void Tb_LobbyKeepRules(void) {
    PortLobbyView *v = &sTbLv;

    if (!v->owner || v->state != 2) {
        return;
    }
    if (v->battle != sTb->battle || v->time != sTb->time || v->speed != sTb->speed || v->rollback != sTb->roll || v->delay - 1 != sTb->delay) {
        sTb->battle = v->battle;
        sTb->time = v->time;
        sTb->speed = v->speed;
        sTb->roll = v->rollback;
        sTb->delay = v->delay - 1;
        Tb_SaveChoices();
    }
}

/* The buttons on the right, by place (0 top left, 1 top right, 2 bottom left, 3 bottom right): LB_ACT_, 0 none. The
   owner has Start, Ready and Chat, and Bracket beside Chat while a tournament has one; a member Ready and Chat, and
   Bracket across the bottom row. */
static s32 Tb_BrReadyBit(void);
static s32 Tb_LobbyAct(s32 k) {
    static const s32 own[4] = {LB_ACT_START, LB_ACT_READY, LB_ACT_CHAT, LB_ACT_BRACKET};
    static const s32 member[4] = {LB_ACT_READY, LB_ACT_CHAT, LB_ACT_BRACKET, 0}; /* (leaving: triangle, with its yes / no) */
    static const s32 ownTour[4] = {LB_ACT_START, LB_ACT_CHAT, LB_ACT_BRACKET, 0};
    static const s32 memberTour[4] = {LB_ACT_CHAT, LB_ACT_BRACKET, 0, 0};
    s32 act = sTbLv.mode ? (sTbLv.owner ? ownTour[k & 3] : memberTour[k & 3]) : sTbLv.owner ? own[k & 3] : member[k & 3];
    if(sTbLv.mode&&k==(sTbLv.owner?3:2)&&Tb_BrReadyBit())return LB_ACT_READY;

    return act == LB_ACT_BRACKET && sTbLv.tour == 0 ? 0 : act;
}

static char *Tb_LobbyActName(s32 act) {
    PortLobbyView *v = &sTbLv;

    switch (act) {
    case LB_ACT_START:
        if (v->phase) {
            return "Match On";
        }
        if (v->mode) {
            return v->tour == 1 ? "Start Next Match" : v->tour == 2 ? "New Tournament" : "Start Tournament";
        }
        return "Start Match";
    case LB_ACT_BRACKET:
        return "Bracket";
    case LB_ACT_READY:
        if(v->mode)return v->tourReadySides&Tb_BrReadyBit()?"Ready Confirmed":"Ready";
        return v->me >= 0 && v->ready[v->me] ? "Not Ready" : "Ready";
    case LB_ACT_CHAT:
        return "Chat";
    case LB_ACT_LEAVE:
        return v->owner ? "Close Lobby" : "Leave Lobby";
    }
    return "";
}

/* A tournament's next match can begin: there is one, and neither of its two is away (a held place). */
static s32 Tb_TourNextReady(void) {
    PortLobbyView *v = &sTbLv;
    s32 m = v->tourCur;

    return m >= 0 && v->tourChoose < 0 && v->tourA[m] >= 0 && v->tourB[m] >= 0 && v->tourDrop[v->tourA[m]] == 0 && v->tourDrop[v->tourB[m]] == 0 && v->tourReadySides == 3;
}

static s32 Tb_LobbyCanStart(void) {
    PortLobbyView *v = &sTbLv;

    if (!v->owner || v->phase) {
        return 0;
    }
    if (v->mode) { /* a tournament: its next match; or a new one, of those in the player places */
        return v->tour == 1 ? Tb_TourNextReady() : v->entrantCount >= 2;
    }
    return v->taken[0] && v->taken[1];
}

static void Tb_BracketOpen(void);
static void Tb_LobbyStart(void) {
    PortLobbyView *v = &sTbLv;

    if (Tb_LobbyCanStart()) {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(v->mode && v->tour != 1 ? LOBBY_TOUR_NEW : LOBBY_START, 0, 0);
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note(v->phase ? "A MATCH IS ON ALREADY"
                : !v->mode ? "TWO PLAYERS ARE NEEDED: ONE IN 1P, ONE IN 2P"
                : v->tour == 1 ? (v->tourChoose >= 0 ? "CHOOSE THE WINNER OF THE DISPUTED MATCH ON THE BRACKET" : v->tourCur >= 0 ? "WAITING FOR A PLAYER WHO LOST THE CONNECTION" : "NO MATCH LEFT TO PLAY")
                               : "PUT AT LEAST TWO PLAYERS IN THE PLAYER PLACES");
    }
}

static void Tb_LobbyAction(s32 act) {
    PortLobbyView *v = &sTbLv;

    switch (act) {
    case LB_ACT_START:
        Tb_LobbyStart();
        break;
    case LB_ACT_READY:
        if (v->mode ? Tb_BrReadyBit()!=0 : v->me >= 0) {
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_READY, v->mode||!v->ready[v->me], 0);
        }
        break;
    case LB_ACT_CHAT:
        Snd_PlaySe(1, 1);
        sTb->lbChat = 1;
        sTb->chatLen = 0;
        sTb->chat[0] = 0;
        sTb->keyRow = 0;
        sTb->keyCol = 0;
        sTb->typing = 1;
        Port_TextMode(1);
        break;
    case LB_ACT_BRACKET:
        Snd_PlaySe(1, 1);
        Tb_BracketOpen();
        break;
    case LB_ACT_LEAVE:
        Snd_PlaySe(1, 0);
        sTb->lbPop = LB_POP_LEAVE;
        sTb->lbPopT = 0;
        sTb->lbPopClose = 0;
        sTb->lbPopCur = 1; /* (on No) */
        break;
    }
}

/* What the chat's keypad types: the name keypad's letters, and from the PC keyboard any plain character but the
   one that starts a tag of the game's text box. */
static void Tb_ChatAdd(s32 c, s32 any) {
    if (sTb->chatLen < TB_CHAT_MAX && (any ? c >= 32 && c < 127 && c != '<' && c != '>' : Tb_NameKey(c))) {
        sTb->chat[sTb->chatLen++] = (char)c;
        sTb->chat[sTb->chatLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_ChatClose(void) {
    sTb->lbChat = 0;
    sTb->typing = 0;
    Port_TextMode(0);
}

static void Tb_ChatUpdate(void) {
    Pad *pad = &gPad[0];
    s32 c;
    s32 done = 0;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(7, "Send");
    Ps_Prompt(2, "Cancel");
    while ((c = Port_TextRead()) != 0) {
        if (c == 13) {
            done = 1;
        } else if (c == 27) {
            done = -1;
            break;
        } else if (c == 8) {
            if (sTb->chatLen > 0) {
                sTb->chat[--sTb->chatLen] = 0;
                Snd_PlaySe(1, 2);
            }
        } else {
            Tb_ChatAdd(c, 1);
        }
    }
    if (!done) {
        c = Tb_PadUpdate(NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        if (c > 0) {
            Tb_ChatAdd(c, 0);
        } else if (c == -TB_KEY_SPACE) {
            Tb_ChatAdd(' ', 0);
        } else if (c == -TB_KEY_CASE) {
            sTb->lower = !sTb->lower;
            Snd_PlaySe(1, 0);
        } else if (c == -TB_KEY_DELETE || (pad->gamePressed & PADG_SQUARE)) {
            if (sTb->chatLen > 0) {
                sTb->chat[--sTb->chatLen] = 0;
                Snd_PlaySe(1, 2);
            }
        } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
            done = 1;
        } else if (pad->gamePressed & PADG_TRIANGLE) {
            done = -1;
        }
    }
    if (done == 1) {
        while (sTb->chatLen > 0 && sTb->chat[sTb->chatLen - 1] == ' ') {
            sTb->chat[--sTb->chatLen] = 0;
        }
        if (sTb->chatLen > 0) {
            Port_LobbySay(sTb->chat);
        }
        Snd_PlaySe(1, 1);
        Tb_ChatClose();
    } else if (done == -1) {
        Snd_PlaySe(1, 2);
        Tb_ChatClose();
    }
}

/* The owner's window over a place: Move, Remove from the Lobby (not for the owner's own place), Back. */
static s32 Tb_LobbyPopCount(void) {
    return sTb->lbPop == LB_POP_MEMBER ? (sTbLv.isOwner[sTb->lbPopPlace] ? 2 : 3) : 2;
}

static char *Tb_LobbyPopItem(s32 i) {
    if (sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        return i == 0 ? "Yes" : "No";
    }
    if (i == 0) {
        return "Move";
    }
    return i == 1 && !sTbLv.isOwner[sTb->lbPopPlace] ? "Remove from the Lobby" : "Back";
}

#define TB_POP_IN 10  /* frames a window over the lobby's page takes to come in */
#define TB_POP_OUT 8  /* ... and to go */

/* How far in a window over the page is, 0..1 (eased as the pages' slide, Tb_In). */
static f32 Tb_LobbyPopIn(void) {
    f32 t = sTb->lbPopClose > 0 ? (f32)sTb->lbPopClose / (f32)TB_POP_OUT : (f32)sTb->lbPopT / (f32)TB_POP_IN;

    if (t > 1.0f) {
        t = 1.0f;
    }
    t = 1.0f - t;
    return 1.0f - t * t * t;
}

static void Tb_LobbyPopUpdate(void) {
    Pad *pad = &gPad[0];
    s32 count = Tb_LobbyPopCount();
    char *item;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    Ps_Move(&sTb->lbPopCur, count);
    if (pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Snd_PlaySe(1, 2);
        sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
        return;
    }
    if (!(pad->gamePressed & PADG_CROSS)) {
        return;
    }
    item = Tb_LobbyPopItem(sTb->lbPopCur);
    if (sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        if (sTb->lbPopCur == 0) {
            Snd_PlaySe(1, 1);
            if (sTb->lbPop == LB_POP_CALLOFF) { /* (called off, then the lobby back to Versus) */
                Port_LobbyDo(LOBBY_TOUR_CALLOFF, 0, 0);
                Port_LobbyDo(LOBBY_RULE, LOBBY_RULE_MODE, 1);
            } else {
                Port_LobbyDo(LOBBY_LEAVE, 0, 0);
            }
        } else {
            Snd_PlaySe(1, 2);
        }
        sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
        return;
    }
    if (strcmp(item, "Move") == 0) {
        Snd_PlaySe(1, 1);
        sTb->lbPicked = sTb->lbPopPlace;
        sTb->lbCol = 0;
    } else if (strcmp(item, "Back") == 0) {
        Snd_PlaySe(1, 2);
    } else {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(LOBBY_KICK, sTb->lbPopPlace, 0);
    }
    sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
}

/* Up (-1) and down (1) on the right side: the rules (the owner's), then the two rows of buttons, and round. */
static s32 Tb_LobbyNext(s32 r, s32 dir) {
    s32 owner = sTbLv.owner;
    s32 row1 = Tb_LobbyAct(2) != 0; /* (a second row of buttons) */

    if (dir > 0) {
        if (r < LB_BTN) {
            return r + 1; /* (the last rule: to the first button) */
        }
        if (r < LB_BTN + 2) {
            return row1 ? (Tb_LobbyAct(r - LB_BTN + 2) != 0 ? r + 2 : LB_BTN + 2) : owner ? 0 : r;
        }
        return owner ? 0 : r - 2;
    }
    if (r == 0) {
        return row1 ? LB_BTN + 2 : LB_BTN;
    }
    if (r < LB_BTN) {
        return r - 1;
    }
    if (r < LB_BTN + 2) {
        return owner ? LB_BTN - 1 : row1 ? LB_BTN + 2 : r;
    }
    return LB_BTN;
}

/* Back from a match (the game was put back to the moment it was asked for): the page as it was, a tournament's
   bracket shown; and a tournament just drawn shows its bracket. 1: the bracket was opened. */
static s32 Tb_LobbyNews(void) {
    PortLobbyView *v = &sTbLv;
    s32 back = sTb->ended != Port_NetSessionsEnded();

    if (back) {
        extern int Port_NetTakeTournamentExit(void);
        sTb->ended = Port_NetSessionsEnded();
        sTb->lbPop = 0;
        sTb->lbPicked = -1;
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
        if (Port_NetTakeTournamentExit()) {
            Port_LobbyDo(LOBBY_LEAVE, 0, 0);
            Tb_SetMode(TB_HUB);
            return 1;
        }
    }
    if (v->state == 2 && v->tour != 0 && (back || (v->tourGen != sTb->lbTourSeen && v->tour == 1))) {
        sTb->lbTourSeen = v->tourGen;
        if (sTb->mode != TB_BRACKET) {
            Tb_BracketOpen();
        }
        return 1;
    }
    sTb->lbTourSeen = v->tourGen;
    return 0;
}

static void Tb_LobbyUpdate(s32 live) {
    Pad *pad = &gPad[0];
    PortLobbyView *v = &sTbLv;
    s32 own;

    if(sTb->lbTournamentRequest&&v->state==2&&v->owner){
        if(!v->mode)Port_LobbyDo(LOBBY_RULE,LOBBY_RULE_MODE,1);
        sTb->lbTournamentRequest=0;
    }
    if (Tb_LobbyNews()) {
        return;
    }
    sTb->lbHostT++;
    if (v->state == 2 && sTb->lbSeenState == 1) {
        sTb->modeT = 0; /* reached (joined, or the code came): the page's windows come in now, as a page's do */
    }
    sTb->lbSeenState = v->state;
    if (v->state == 0) { /* left, or closed and read */
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
        Tb_SetMode(TB_HUB);
        return;
    }
    own = v->owner && v->phase == 0;
    Tb_LobbyKeepRules();
    if (v->state != 2) { /* under way, or closed: the window says it (Tb_DrawLobbyWin) */
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
        sTb->lbPop = 0;
        Ps_Prompt(v->state == 3 ? 0 : 2, v->state == 3 ? "OK" : "Cancel");
        if (!live) {
            return;
        }
        if (v->state == 3 && (pad->gamePressed & (PADG_CROSS | PADG_CIRCLE | PADG_TRIANGLE))) {
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_OK, 0, 0);
        } else if (v->state == 1 && (pad->gamePressed & (PADG_CIRCLE | PADG_TRIANGLE))) {
            Snd_PlaySe(1, 2);
            Port_LobbyDo(LOBBY_LEAVE, 0, 0);
        }
        return;
    }
    if (!own) {
        sTb->lbPicked = -1;
        if (sTb->lbPop == LB_POP_MEMBER) {
            sTb->lbPop = 0;
        }
    }
    if (sTb->lbChat) {
        if (live) {
            Tb_ChatUpdate();
        }
        return;
    }
    if (sTb->lbPop != 0) {
        sTb->lbPopT++;
        if (sTb->lbPopClose > 0) { /* going: no input meanwhile */
            if (--sTb->lbPopClose == 0) {
                sTb->lbPop = 0;
            }
        } else if (live) {
            Tb_LobbyPopUpdate();
        }
        return;
    }
    if(Tb_BrReadyBit()&&!(v->tourReadySides&Tb_BrReadyBit())&&
       (sTb->lbReadyGen!=v->tourGen||sTb->lbReadyRound!=v->tourCur)){
        sTb->lbReadyGen=v->tourGen;sTb->lbReadyRound=v->tourCur;
        sTb->lbCol=1;sTb->lbRight=LB_BTN+(v->owner?3:2);
    }
    if (sTb->lbPicked >= 0) {
        Ps_Prompt(0, "Move Here");
        Ps_Prompt(2, "Cancel");
    } else {
        if (sTb->lbCol == 1 && sTb->lbRight < LB_BTN && own) {
            Ps_Prompt(3, "Change");
        }
        Ps_Prompt(0, "Enter");
        if (v->code[0] != 0) {
            Ps_Prompt(1, "Copy Code");
        } else if (v->owner && v->port > 0 && Tb_HostAddr(v->port)[0] != 0) {
            Ps_Prompt(1, "Copy Address");
        }
        if (Tb_LobbyCanStart() && !(sTb->lbCol == 1 && sTb->lbRight < LB_BTN)) {
            Ps_Prompt(7, Tb_LobbyActName(LB_ACT_START));
        }
        Ps_Prompt(2, v->owner ? "Close Lobby" : "Leave Lobby");
    }
    if (!live) {
        return;
    }
    if(sTb->lbCol==0&&sTb->lbPlace>=0&&sTb->lbPlace<v->slots&&sTb->lbPlace!=v->me&&v->taken[sTb->lbPlace]){
        const char *name=v->name[sTb->lbPlace];
        const s32 muted=PortChat_PlayerMuted(name);
        Ps_Prompt(6,muted?"Unmute player":"Mute player");
        if(pad->gamePressed&PADG_L3){
            if(PortChat_PlayerMute(name,!muted))Tb_Note(muted?"Player unmuted.":"Player muted.");
            return;
        }
    }
    if (!v->owner && sTb->lbRight < LB_BTN) {
        sTb->lbRight = LB_BTN;
    }
    if (pad->gamePressed & (PADG_L1 | PADG_R1)) { /* the shoulder buttons: the other side of the page */
        sTb->lbCol = !sTb->lbCol;
        Snd_PlaySe(1, 0);
    } else if (sTb->lbCol == 0) {
        s32 side = Ps_Side();

        if (sTb->lbPlace >= v->slots) sTb->lbPlace = 0;
        Ps_Move(&sTb->lbPlace, v->slots);
        if (side != 0 && sTb->lbPicked < 0) {
            sTb->lbCol = 1;
            Snd_PlaySe(1, 0);
        }
    } else {
        s32 r = sTb->lbRight;
        s32 side = Ps_Side();

        if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
            r = Tb_LobbyNext(r, 1);
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
            r = Tb_LobbyNext(r, -1);
            Snd_PlaySe(1, 0);
        }
        sTb->lbRight = r;
        if (side != 0 && r < LB_BTN) {
            if (own && Tb_LbRule(r) == LOBBY_RULE_MODE && v->tour == 1) { /* (a tournament on: called off first, if so) */
                Snd_PlaySe(1, 0);
                sTb->lbPop = LB_POP_CALLOFF;
                sTb->lbPopT = 0;
                sTb->lbPopClose = 0;
                sTb->lbPopCur = 1; /* (on No) */
            } else if (own && Tb_RuleFixed(r)) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE ENTRANTS CANNOT CHANGE DURING A TOURNAMENT");
            } else if (own) {
                Port_LobbyDo(LOBBY_RULE, Tb_LbRule(r), side);
                Snd_PlaySe(1, 0);
            } else if (v->owner) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE RULES CANNOT CHANGE DURING A MATCH");
            }
        } else if (side != 0) {
            s32 k = r - LB_BTN;

            if (side < 0 && (k & 1) == 0) {
                sTb->lbCol = 0;
            } else if (side > 0 && (k & 1) == 0 && Tb_LobbyAct(k + 1) != 0) {
                sTb->lbRight = r + 1;
            } else if (side < 0) {
                sTb->lbRight = r - 1;
            }
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & PADG_CROSS) {
        if (sTb->lbCol == 0) {
            s32 i = sTb->lbPlace;

            if (sTb->lbPicked >= 0) {
                if (i != sTb->lbPicked && own) {
                    Snd_PlaySe(1, 1);
                    Port_LobbyDo(LOBBY_MOVE, sTb->lbPicked, i);
                } else {
                    Snd_PlaySe(1, 2);
                }
                sTb->lbPicked = -1;
            } else if (own && v->taken[i]) {
                Snd_PlaySe(1, 1);
                sTb->lbPop = LB_POP_MEMBER;
                sTb->lbPopT = 0;
                sTb->lbPopClose = 0;
                sTb->lbPopPlace = i;
                sTb->lbPopCur = 0;
            } else if (v->owner && v->phase) {
                Snd_PlaySe(1, 2);
                Tb_Note("NOT DURING A MATCH: THE PLACES CHANGE BETWEEN MATCHES");
            } else if (!v->owner) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE LOBBY'S OWNER CHOOSES WHO PLAYS");
            }
        } else if (sTb->lbRight < LB_BTN) {
            Snd_PlaySe(1, 0);
            sTb->lbRight++;
        } else {
            Tb_LobbyAction(Tb_LobbyAct(sTb->lbRight - LB_BTN));
        }
    } else if ((pad->gamePressed & PADG_SQUARE) && v->code[0] != 0 && sTb->lbPicked < 0) {
        PortTbo_Copy(v->code);
        Snd_PlaySe(1, 1);
        Tb_Note("COPIED: PASTE THE CODE TO THE OTHERS");
    } else if ((pad->gamePressed & PADG_SQUARE) && v->owner && v->port > 0 && Tb_HostAddr(v->port)[0] != 0 && sTb->lbPicked < 0) {
        PortTbo_Copy(Tb_HostAddr(v->port)); /* (this PC's address on its network and the port: over the internet the
                                                public address, which this game does not know) */
        Snd_PlaySe(1, 1);
        Tb_Note("COPIED: PASTE THE ADDRESS TO THE OTHERS");
    } else if ((pad->gamePressed & PADG_START) && sTb->lbPicked < 0) {
        if (v->owner) Tb_LobbyStart();
        else if (!v->mode && v->me >= 0 && v->me < 2 && !v->phase) Tb_LobbyAction(LB_ACT_READY);
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        if (sTb->lbPicked >= 0) {
            Snd_PlaySe(1, 2);
            sTb->lbPicked = -1;
        } else {
            Tb_LobbyAction(LB_ACT_LEAVE);
        }
    }
}

/* ---- the lobby's drawing ---- */
#define LB_L0 12.0f   /* the places' window */
#define LB_L1 250.0f
#define LB_R0 258.0f  /* the code, the rules, the buttons */
#define LB_R1 502.0f

/* The places: the players first, then the
   spectators' under their heading. */
static s32 Tb_LobbyFirstRow(void) {
    return sTb->lbPlace < sTbLv.slots ? sTb->lbPlace / LB_ROWS * LB_ROWS : 0;
}

static f32 Tb_LobbyRowY(s32 i) {
    return 76.0f + 25.0f * (f32)(i - Tb_LobbyFirstRow()) +
        (i >= sTbLv.entrants && sTbLv.slots <= LB_ROWS ? 24.0f : 0.0f);
}

static f32 Tb_LobbyRuleY(s32 i) {
    return 121.0f + 16.0f * (f32)i;
}

static void Tb_LobbyBtnBox(s32 k, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    s32 wide = (k & 1) == 0 && Tb_LobbyAct(k + 1) == 0; /* (a button alone in its row: across it) */

    *x0 = (k & 1) ? (LB_R0 + LB_R1) * 0.5f + 3.0f : LB_R0;
    *x1 = (k & 1) || wide ? LB_R1 : (LB_R0 + LB_R1) * 0.5f - 3.0f;
    *y0 = Tb_LobbyAct(2) == 0 ? 274.0f : k < 2 ? 260.0f : 290.0f; /* (one row: in the middle of the place for two) */
    *y1 = *y0 + 24.0f;
}

static void Tb_PageIn(s32 on);
/* The last page's hosts, going off to the right in front of the page's windows and behind the box (16 frames, as a
   page comes in). */
static void Tb_LobbyHostsOut(void) {
    if (sTb->lbHostPose >= 0 && sTb->lbHostT < 16) {
        f32 t = (f32)sTb->lbHostT / 16.0f;

        Ps_SetShift(0.0f);
        Tb_Hosts(sTb->lbHostPose, sTb->lbHostX + t * t * 320.0f, 350.0f, sTb->lbHostH);
        Tb_PageIn(1);
    }
}

static void Tb_DrawLobby(void) {
    PortLobbyView *v = &sTbLv;
    s32 i;
    s32 k;

    if (v->state != 2) {
        if (v->state == 3) { /* (closed: the window says why, the hosts are puzzled) */
            Tb_Hosts(TBO_HOSTS_PUZZLED, 400.0f, 350.0f, 230.0f);
        }
        Tb_LobbyHostsOut();
        return;
    }
    Ps_Panel(TBO_KIT_WINDOW, LB_L0, 52.0f, LB_L1, 316.0f, 0x80);
    for (i = Tb_LobbyFirstRow(); i < v->slots && i < Tb_LobbyFirstRow() + LB_ROWS; i++) {
        f32 y = Tb_LobbyRowY(i);
        s32 on = sTb->lbCol == 0 && i == sTb->lbPlace && !sTb->lbChat;

        if (on) {
            Ps_Pill(TBO_KIT_SEL, LB_L0 + 6.0f, y - 2.0f, LB_L1 - 6.0f, y + 24.0f, 0x80);
        } else if (i == sTb->lbPicked) {
            Ps_Pill(TBO_KIT_GOLD, LB_L0 + 8.0f, y, LB_L1 - 8.0f, y + 22.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, LB_L0 + 8.0f, y, LB_L1 - 8.0f, y + 22.0f, v->taken[i] ? 0x80 : 0x58);
        }
        if (v->taken[i] && (v->isOwner[i] || i == v->me)) { /* the owner's mark, and this game's own place */
            Ps_Pill(TBO_KIT_STEEL, 160.0f, y + 5.0f, 200.0f, y + 17.0f, 0x80);
        }
    }
    Ps_Panel(TBO_KIT_WINDOW, LB_R0, 52.0f, LB_R1, 98.0f, 0x80);
    Ps_Panel(TBO_KIT_WINDOW, LB_R0, 101.0f, LB_R1, 255.0f, 0x80);
    for (i = 0; i < LB_RULES; i++) {
        f32 y = Tb_LobbyRuleY(i);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == i && !sTb->lbChat;

        if (on) {
            Ps_Pill(TBO_KIT_SEL, LB_R0 + 6.0f, y - 1.0f, LB_R1 - 6.0f, y + 17.0f, 0x80);
            if (v->owner && v->phase == 0 && !Tb_RuleFixed(i)) {
                Ps_Button(3, LB_R1 - 20.0f, y + 10.0f, 18.0f);
            }
        } else {
            Ps_Pill(TBO_KIT_BAR, LB_R0 + 8.0f, y, LB_R1 - 8.0f, y + 16.0f, 0x80);
        }
    }
    for (k = 0; k < 4; k++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 act = Tb_LobbyAct(k);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == LB_BTN + k && !sTb->lbChat;

        if (act == 0) {
            continue;
        }
        Tb_LobbyBtnBox(k, &x0, &y0, &x1, &y1);
        if (on) {
            Ps_Pill(TBO_KIT_SEL, x0 - 2.0f, y0 - 2.0f, x1 + 2.0f, y1 + 2.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0, y0, x1, y1, act == LB_ACT_START && !Tb_LobbyCanStart() ? 0x58 : 0x80);
        }
    }
    Tb_LobbyHostsOut();
}

static void Tb_DrawLobbyText(void) {
    static char line[96];
    PortLobbyView *v = &sTbLv;
    s32 i;
    s32 k;
    s32 watch = 0;

    if (v->state != 2) {
        return; /* (Tb_DrawLobbyWin) */
    }
    for (i = v->entrants; i < v->slots; i++) {
        watch += v->taken[i];
    }
    if (v->mode) {
        sprintf(line, Tb_Fmt("PLAYERS  %d / %d"), (int)v->entrantCount, (int)v->entrants);
        Ps_Text(26.0f, Ps_TextTop(64.0f, 0.5f), line, 0.5f, 210.0f, 2);
    } else {
        Ps_Text(26.0f, Ps_TextTop(64.0f, 0.5f), "PLAYERS", 0.5f, 0.0f, 2);
    }
    if (v->entrants < v->slots && v->slots <= LB_ROWS) {
        sprintf(line, Tb_Fmt("SPECTATORS  %d / %d"), (int)watch, (int)(v->slots - v->entrants));
        Ps_Text(26.0f, Ps_TextTop(Tb_LobbyRowY(v->entrants) - 12.0f, 0.5f), line, 0.5f, 210.0f, 2);
    }
    if (v->slots > LB_ROWS) {
        const s32 first = Tb_LobbyFirstRow();
        sprintf(line, "%d-%d / %d", (int)first + 1, (int)(first + LB_ROWS < v->slots ? first + LB_ROWS : v->slots), (int)v->slots);
        Ps_Align(2);
        Ps_Text(226.0f, Ps_TextTop(65.0f, .44f), line, .44f, 70.0f, 2);
        Ps_Align(0);
        if (v->mode && v->entrants < v->slots) {
            sprintf(line, Tb_Fmt("SPECTATORS  %d / %d"), (int)watch, (int)(v->slots - v->entrants));
            Ps_Text(26.0f, Ps_TextTop(296.0f, .46f), line, .46f, 200.0f, 2);
        }
    }
    for (i = Tb_LobbyFirstRow(); i < v->slots && i < Tb_LobbyFirstRow() + LB_ROWS; i++) {
        f32 y = Tb_LobbyRowY(i);
        f32 mid = y + 11.0f;
        s32 on = sTb->lbCol == 0 && i == sTb->lbPlace && !sTb->lbChat;
        char tag[4];

        if (i < v->entrants) {
            sprintf(tag, v->mode ? "%d" : "%dP", (int)(i + 1)); /* (a tournament's places: 1..N) */
        } else if (v->slots > LB_ROWS) {
            sprintf(tag, "S%d", (int)(i - v->entrants + 1));
        } else {
            sprintf(tag, "%d", (int)(i - v->entrants + 1));
        }
        Ps_Align(1);
        Ps_Text(37.0f, Ps_TextTop(mid, 0.5f), tag, 0.5f, 0.0f, on ? 1 : 4);
        Ps_Align(0);
        if (v->taken[i]) {
            Ps_TextRaw(54.0f, Ps_TextTop(mid, 0.6f), v->name[i], 0.6f, v->isOwner[i] || i == v->me ? 102.0f : 140.0f, on ? 1 : i == v->me ? 3 : 0);
            if (v->isOwner[i] || i == v->me) {
                Ps_Align(1);
                Ps_Text(180.0f, Ps_TextTop(mid, 0.34f), v->isOwner[i] ? "OWNER" : "YOU", 0.34f, 36.0f, 0);
                Ps_Align(0);
            }
            if (v->ready[i] && !v->mode) { /* (Tournament: the places say who plays) */
                Ps_Align(2);
                Ps_Text(228.0f, Ps_TextTop(mid, 0.42f), "READY", 0.42f, 36.0f, 5); /* (inside the bar's round end) */
                Ps_Align(0);
            }
        } else {
            Ps_Text(54.0f, Ps_TextTop(mid, 0.5f), i == sTb->lbPicked ? "" : "EMPTY", 0.5f, 0.0f, 4);
        }
    }
    /* the code */
    if (v->code[0] != 0) {
        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "LOBBY CODE", 0.46f, 0.0f, 2);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.95f), v->code, 0.95f, 120.0f, 0);
        Ps_Align(2);
        Ps_Text(490.0f, Ps_TextTop(65.0f, 0.4f), v->owner ? "GIVE IT TO THE OTHERS" : "THE OTHERS JOIN WITH IT", 0.4f, 120.0f, 4);
        Ps_Align(0);
    } else if (v->owner && v->port > 0) { /* Host by Address: the port, and this PC's address on its network */
        const char *lan = Port_NetLanAddress();

        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "PORT", 0.46f, 0.0f, 2);
        sprintf(line, "%d", (int)v->port);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.8f), line, 0.8f, 80.0f, 0);
        Ps_Align(2);
        Ps_Text(490.0f, Ps_TextTop(65.0f, 0.4f), "ON YOUR NETWORK", 0.4f, 130.0f, 4);
        if (lan[0] != 0) { /* (not `?:` between the network's text and a literal: the 32-bit pointers) */
            Ps_Text(490.0f, Ps_TextTop(83.0f, 0.5f), (char *)lan, 0.5f, 136.0f, 5);
        } else {
            Ps_Text(490.0f, Ps_TextTop(83.0f, 0.5f), "-", 0.5f, 136.0f, 5);
        }
        Ps_Align(0);
    } else {
        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "LOBBY", 0.46f, 0.0f, 2);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.6f), "JOINED BY ADDRESS", 0.6f, 220.0f, 0);
    }
    if (v->phase || v->tour != 0) {
        Ps_Align(2);
        Ps_Text(490.0f, Ps_TextTop(84.0f, 0.46f), v->phase ? "A MATCH IS ON" : v->tour == 1 ? "TOURNAMENT ON" : "TOURNAMENT OVER", 0.46f, 110.0f, v->tour == 2 && !v->phase ? 4 : 5);
        Ps_Align(0);
    }
    /* the rules */
    Ps_Text(270.0f, Ps_TextTop(112.5f, 0.46f), v->owner ? "RULES" : "RULES (THE OWNER'S)", 0.46f, 220.0f, 2);
    for (i = 0; i < LB_RULES; i++) {
        f32 mid = Tb_LobbyRuleY(i) + 8.0f;
        s32 on = sTb->lbCol == 1 && sTb->lbRight == i && !sTb->lbChat;

        Ps_Text(282.0f, Ps_TextTop(mid, 0.54f), Tb_RuleName(i), 0.54f, 92.0f, on ? 1 : 0); /* (inside its bar as the places' names are) */
        Tb_RuleValue(line, i);
        Ps_Align(2);
        Ps_Text(on && v->owner && v->phase == 0 && !Tb_RuleFixed(i) ? 456.0f : 482.0f, Ps_TextTop(mid, 0.46f), line, 0.46f, 124.0f, i == 0 && v->mode ? 1 : 3);
        Ps_Align(0);
    }
    /* the buttons */
    for (k = 0; k < 4; k++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 act = Tb_LobbyAct(k);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == LB_BTN + k && !sTb->lbChat;

        if (act == 0) {
            continue;
        }
        Tb_LobbyBtnBox(k, &x0, &y0, &x1, &y1);
        Ps_Align(1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop((y0 + y1) * 0.5f, 0.56f), Tb_LobbyActName(act), 0.56f, x1 - x0 - 14.0f,
                on ? 1 : act == LB_ACT_START && !Tb_LobbyCanStart() ? 4 : 0);
        Ps_Align(0);
    }
}

/* The windows over the page (drawn last): the lobby under way or closed, the owner's choices over a place, leaving,
   and the chat's keypad. */
#define TB_MSG_NOTE 0.88f /* a window's explanation, smaller than its heading (Ps_Heading 0.9) */
static void Tb_MsgLines(f32 x, f32 y, f32 width, const char *text, s32 maxLines) {
    static char part[160];
    s32 at = 0;
    s32 lines = 0;

    while (text[at] != 0 && lines < maxLines) {
        s32 n = 0;
        s32 lastSpace = -1;

        while (text[at + n] != 0 && n < 158) {
            part[n] = text[at + n];
            part[n + 1] = 0;
            if (text[at + n] == ' ') {
                lastSpace = n;
            }
            if (Ps_MsgWidth(part, TB_MSG_NOTE) > width && lastSpace > 0) {
                n = lastSpace;
                break;
            }
            n++;
        }
        part[n] = 0;
        Ps_Msg(x, y + 18.0f * (f32)lines, part, TB_MSG_NOTE, 0x80);
        at += n;
        while (text[at] == ' ') {
            at++;
        }
        lines++;
    }
}

static void Tb_DrawLobbyWin(void) {
    PortLobbyView *v = &sTbLv;
    static char line[256];
    s32 i;


    if (v->state == 1 || v->state == 3) {
        Ps_Panel(TBO_KIT_WINDOW, 40.0f, 110.0f, 330.0f, 250.0f, 0x80);
        if (v->state == 1) {
            Ps_Heading(60.0f, 118.0f, v->owner ? "Opening the Lobby" : "Joining the Lobby", 0.9f, 250.0f, 0x80);
            Ps_Msg(60.0f, 160.0f, !v->owner ? "Looking for the lobby's owner..." : v->port > 0 ? "Opening the port..." : "Asking the matchmaking service for a code...", 0.88f, 0x80);
        } else {
            Ps_Heading(60.0f, 118.0f, "No Longer in the Lobby", 0.9f, 250.0f, 0x80);
            if (v->error[0] != 0) { /* (not `?:` between the view's line and a literal: the 32-bit pointers) */
                Tb_LobbyLine(line, 256, v->error);
            } else {
                Tb_LobbyLine(line, 256, "The lobby is closed.");
            }
            Tb_MsgLines(60.0f, 158.0f, 254.0f, line, 4);
        }
        return;
    }
    if (sTb->lbPop == LB_POP_MEMBER || sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        s32 count = Tb_LobbyPopCount();
        s32 ask = sTb->lbPop != LB_POP_MEMBER; /* (a yes / no window in the middle) */

        Ps_SetShift((1.0f - Tb_LobbyPopIn()) * -200.0f); /* (it slides in from the left, and out the same way) */
        f32 y0 = ask ? 120.0f : Tb_LobbyRowY(sTb->lbPopPlace) - 8.0f;
        f32 x0 = ask ? 126.0f : 150.0f;
        f32 x1 = ask ? 386.0f : 350.0f;
        f32 top = ask ? 60.0f : 34.0f;

        if (y0 + top + 28.0f * (f32)count + 10.0f > 318.0f) {
            y0 = 318.0f - top - 28.0f * (f32)count - 10.0f;
        }
        Ps_Panel(TBO_KIT_WINDOW, x0, y0, x1, y0 + top + 28.0f * (f32)count + 10.0f, 0x80);
        if (sTb->lbPop == LB_POP_CALLOFF) {
            Ps_Heading(x0 + 16.0f, y0 + 6.0f, "Call Off the Tournament?", 0.9f, x1 - x0 - 32.0f, 0x80);
            Ps_Msg(x0 + 16.0f, y0 + 36.0f, "Its bracket is lost; the lobby is Versus again.", TB_MSG_NOTE, 0x80);
        } else if (sTb->lbPop == LB_POP_LEAVE) {
            Ps_Heading(x0 + 16.0f, y0 + 6.0f, v->owner ? "Close the Lobby?" : "Leave the Lobby?", 0.9f, x1 - x0 - 32.0f, 0x80);
            Ps_Msg(x0 + 16.0f, y0 + 36.0f, v->owner ? "Everyone in it goes back to the menus." : "You go back to the online menu.", TB_MSG_NOTE, 0x80);
        } else {
            Ps_TextRaw(x0 + 16.0f, y0 + 8.0f, v->name[sTb->lbPopPlace], 0.6f, x1 - x0 - 32.0f, 3);
        }
        for (i = 0; i < count; i++) {
            f32 y = y0 + top + 28.0f * (f32)i;
            s32 on = i == sTb->lbPopCur;

            if (on) {
                Ps_Pill(TBO_KIT_SEL, x0 + 10.0f, y - 2.0f, x1 - 10.0f, y + 24.0f, 0x80);
            } else {
                Ps_Pill(TBO_KIT_BAR, x0 + 12.0f, y, x1 - 12.0f, y + 22.0f, 0x80);
            }
            Ps_Text(x0 + 28.0f, Ps_TextTop(y + 11.0f, 0.6f), Tb_LobbyPopItem(i), 0.6f, x1 - x0 - 56.0f, on ? 1 : 0);
        }
        Ps_SetShift(0.0f);
    }
    if (sTb->lbChat) { /* the name's keypad, for a line to everyone */
        static char typed[TB_CHAT_MAX + 2];
        s32 from = 0;

        Ps_Panel(TBO_KIT_WINDOW, 64.0f, 62.0f, 448.0f, 340.0f, 0x80);
        Ps_Text(84.0f, 70.0f, "SAY SOMETHING TO THE LOBBY", 0.6f, 340.0f, 2);
        Ps_Pill(TBO_KIT_BAR, 84.0f, 94.0f, 428.0f, 124.0f, 0x80);
        Ps_Copy(typed, sTb->chat, TB_CHAT_MAX + 2);
        Ps_Cat(typed, (sTb->frames / 16) & 1 ? "_" : " ", TB_CHAT_MAX + 2);
        while (typed[from] != 0 && Ps_TextWidth(typed + from, 0.66f) > 312.0f) { /* (the end of a long line) */
            from++;
        }
        Ps_Text(100.0f, Ps_TextTop(109.0f, 0.66f), typed + from, 0.66f, 0.0f, 1);
        Tb_Keypad(94.0f, 134.0f, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4, 34.0f);
    }
}

/* The box at the foot of the screen on this page: the last three things that happened (notes and chat), newest
   at the bottom, each cut to one line. NULL while nothing has (the hosts' hint then: Tb_Help). In the game's text,
   as Tb_BoxLine makes it; another buffer for another content (the screen reader tells lines apart by that). */
static u16 *Tb_LobbyBox(void) {
    static u16 buf[2][TB_BOX_LINE];
    static unsigned saidTotal = 0xFFFFFFFF;
    static s32 cur;
    PortLobbyView *v = &sTbLv;
    s32 n = 1;
    s32 room = MsgWin_PortLineRoom(400);
    s32 e;
    u16 *out;

    if (v->state != 2 || v->logCount == 0) {
        saidTotal = 0xFFFFFFFF;
        return NULL;
    }
    if (v->logTotal == saidTotal) {
        return buf[cur];
    }
    saidTotal = v->logTotal;
    cur = !cur;
    out = buf[cur];
    out[0] = 0xFEFF;
    out[1] = 0;
    for (e = v->logCount > 3 ? v->logCount - 3 : 0; e < v->logCount; e++) {
        static char text[224];
        s32 start;
        s32 k;

        if (v->logName[e][0] != 0) { /* a line of chat, "Name: what was said" (what a player wrote is not translated) */
            s32 t;

            Ps_Copy(text, v->logName[e], 224);
            Ps_Cat(text, ": ", 224);
            t = Ps_Len(text);
            for (k = 0; v->logText[e][k] != 0 && t < 222; k++) {
                text[t++] = v->logText[e][k];
            }
            text[t] = 0;
        } else {
            Tb_LobbyLine(text, 224, v->logText[e]);
        }
        if (n > 1) {
            out[n++] = '\n';
        }
        start = n;
        for (k = 0; text[k] != 0 && n < TB_BOX_LINE - 5; k++) { /* (UTF-8 to the box's 16-bit letters) */
            u32 c = (u8)text[k];

            if (c >= 0xC0 && c < 0xE0 && text[k + 1] != 0) {
                c = ((c & 0x1F) << 6) | ((u8)text[k + 1] & 0x3F);
                k += 1;
            } else if (c >= 0xE0 && c < 0xF0 && text[k + 1] != 0 && text[k + 2] != 0) {
                c = ((c & 0x0F) << 12) | (((u8)text[k + 1] & 0x3F) << 6) | ((u8)text[k + 2] & 0x3F);
                k += 2;
            }
            out[n++] = (u16)(c == '<' ? '(' : c == '>' ? ')' : c); /* (a < would start a tag of the box) */
            out[n] = 0;
            if (Font_GetWidth(out + start) > room) { /* one line each: the end cut off */
                do {
                    out[--n] = 0;
                } while (n > start + 1 && Font_GetWidth(out + start) > room - 20);
                out[n++] = '.';
                out[n++] = '.';
                out[n++] = '.';
                out[n] = 0;
                break;
            }
        }
        out[n] = 0;
    }
    return out;
}

static void Tb_KeyFocus(char *out, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb);
/* What the screen reader says the lobby's cursor is on (Tb_Speak). */
static void Tb_LobbyFocus(char *focus, char *now) {
    static char part[64];
    PortLobbyView *v = &sTbLv;
    s32 i = sTb->lbPlace;

    if (v->state == 1) {
        Ps_Copy(focus, v->owner ? "Opening the lobby" : "Joining the lobby", 160);
    } else if (v->state == 3) {
        if (v->error[0] != 0) {
            Tb_LobbyLine(focus, 160, v->error);
        } else {
            Tb_LobbyLine(focus, 160, "The lobby is closed.");
        }
    } else if (sTb->lbChat) {
        Tb_KeyFocus(focus, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        Ps_Copy(now, sTb->chat, 40);
    } else if (sTb->lbPop == LB_POP_LEAVE) {
        Ps_Copy(focus, v->owner ? "Close the lobby? " : "Leave the lobby? ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbPop == LB_POP_CALLOFF) {
        Ps_Copy(focus, "Call off the tournament? ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbPop == LB_POP_MEMBER) {
        Ps_Copy(focus, v->name[sTb->lbPopPlace], 160);
        Ps_Cat(focus, ": ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbCol == 0) {
        if (i < v->entrants) {
            sprintf(part, Tb_Fmt("Player %d"), (int)(i + 1));
        } else {
            sprintf(part, Tb_Fmt("Spectator %d"), (int)(i - v->entrants + 1));
        }
        Ps_Copy(focus, sTb->lbPicked >= 0 ? "Move to " : "", 160);
        Ps_Cat(focus, part, 160);
        Ps_Cat(focus, ": ", 160);
        if (v->taken[i]) {
            Ps_Cat(focus, v->name[i], 160);
        } else {
            Ps_Cat(focus, "empty", 160);
        }
        if (v->taken[i] && v->isOwner[i]) {
            Ps_Cat(focus, ", owner", 160);
        }
        if (v->taken[i] && v->ready[i]) {
            Ps_Cat(focus, ", ready", 160);
        }
    } else if (sTb->lbRight < LB_BTN) {
        Ps_Copy(focus, Tb_RuleName(sTb->lbRight), 160); /* (the row's: Tb_RuleValue takes the row too) */
        Ps_Cat(focus, ": ", 160);
        Tb_RuleValue(part, sTb->lbRight);
        Ps_Cat(focus, part, 160);
    } else {
        Ps_Copy(focus, Tb_LobbyActName(Tb_LobbyAct(sTb->lbRight - LB_BTN)), 160);
    }
}

/* ---------------------------------------------------------------------------------------------- the bracket */
/* A lobby's tournament (port/src/gs/net_lobby.c; docs/port/README.md, "Tournaments"): the bracket the owner's game
   keeps, as every member has it. Two halves meet at the final in the middle, as the game's own tournament draws its
   tree: the entrants' boxes on the outer edges (byes greyed), the lines of each match turning inwards, gold up to
   where an entrant has got, the match to play (or being played) glowing, the champion's box over the final. Under
   it the owner's buttons (Start Next Match or New Tournament, Back to the Lobby), a member's Back to the Lobby; the
   box at the foot says which match is next. Shown by itself when a tournament is drawn and after each of its
   matches; the lobby's page has a Bracket button while there is one. */
#define BR_TOP 86.0f      /* the leaves' span (the halves' first-round entrants), */
#define BR_BOTTOM 266.0f  /* ... whose middle is the final's line */
#define BR_LEAF_X0 22.0f  /* a left leaf's box (the right's: mirrored) */
#define BR_LEAF_X1 128.0f
#define BR_MID_X 200.0f   /* where the halves' lines end, at the champion's box */
#define BR_CH_Y0 114.0f   /* the champion's box */
#define BR_CH_Y1 142.0f
#define BR_BTN_Y 280.0f
#define BR_ACT_START 1
#define BR_ACT_BACK 2
#define BR_ACT_READY 5
#define BR_ACT_PICK_A 3 /* the owner's choice of a match's winner (its two games disagreed twice): its first, */
#define BR_ACT_PICK_B 4 /* ... its second */

static char *sTbRoundName[5] = {"Final", "Semifinal", "Quarterfinal", "Round of 16", "Round of 32"};

static f32 Tb_BrMid(void) {
    return (BR_TOP + BR_BOTTOM) * 0.5f;
}

static s32 Tb_BrRoundsFor(const PortLobbyView *v) {
    s32 rounds = 0;
    for (s32 size = v->tourSize; size > 1; size /= 2) ++rounds;
    return rounds;
}

static s32 Tb_BrRoundFor(const PortLobbyView *v, s32 m) {
    s32 r = 0;

    while (r + 1 < Tb_BrRoundsFor(v) && m >= v->tourSize - (v->tourSize >> (r + 1))) {
        r++;
    }
    return r;
}

/* Match m's round by its name: the final, a semifinal, a quarterfinal (by how many its round has). */
static char *Tb_BrRoundName(s32 m) {
    if (m == LOBBY_TOUR_BRONZE) return "Third place";
    s32 count = sTbLv.tourSize >> (Tb_BrRoundFor(&sTbLv, m) + 1);

    return sTbRoundName[count >= 16 ? 4 : count >= 8 ? 3 : count >= 4 ? 2 : count >= 2 ? 1 : 0];
}

static f32 Tb_BrLeafY(const PortLobbyView *v, s32 j) { /* the j-th leaf of a half, from the top */
    s32 per = v->tourSize / 2;

    return BR_TOP + ((f32)j + 0.5f) * (BR_BOTTOM - BR_TOP) / (f32)(per > 0 ? per : 1);
}

/* Where match m's lines meet (its node): x, y. The final's is in the middle. */
static void Tb_BrNode(const PortLobbyView *v, s32 m, f32 *x, f32 *y) {
    s32 size = v->tourSize;
    s32 rounds = Tb_BrRoundsFor(v);
    s32 r = Tb_BrRoundFor(v, m);
    s32 i = m - (size - (size >> r));
    s32 per = (size >> (r + 1)) / 2; /* (the round's matches in each half) */
    s32 half;
    s32 span;

    if (r == rounds - 1) {
        *x = 256.0f;
        *y = Tb_BrMid();
        return;
    }
    half = i >= per;
    i -= half * per;
    span = 2 << r; /* (the leaves under it) */
    *y = (Tb_BrLeafY(v, i * span) + Tb_BrLeafY(v, i * span + span - 1)) * 0.5f;
    *x = BR_LEAF_X1 + (BR_MID_X - BR_LEAF_X1) * (f32)(r + 1) / (f32)rounds;
    if (half) {
        *x = 512.0f - *x;
    }
}

/* Where match m's side s comes from: a leaf's box edge, or the node of the match before. */
static void Tb_BrFrom(const PortLobbyView *v, s32 m, s32 s, f32 *x, f32 *y) {
    s32 size = v->tourSize;
    s32 r = Tb_BrRoundFor(v, m);
    s32 i = m - (size - (size >> r));

    if (r == 0) {
        s32 leaf = 2 * i + s;
        s32 half = leaf >= size / 2;

        *y = Tb_BrLeafY(v, leaf - half * (size / 2));
        *x = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X1;
        return;
    }
    Tb_BrNode(v, size - (size >> (r - 1)) + 2 * i + s, x, y);
}

static s32 Tb_BrPart(const PortLobbyView *v, s32 m, s32 s) {
    return s == 0 ? v->tourA[m] : v->tourB[m];
}

/* Entrant e has lost a match (out of the tournament). */
static s32 Tb_BrOut(const PortLobbyView *v, s32 e) {
    s32 m;

    for (m = 0; m < v->tourSize - 1; m++) {
        if (v->tourHow[m] && v->tourWin[m] != e && (v->tourA[m] == e || v->tourB[m] == e)) {
            return 1;
        }
    }
    return 0;
}

/* The match the box and the glow are about: the one being played, else the next. */
static s32 Tb_BrFocusMatch(void) {
    return sTbLv.tourOn >= 0 ? sTbLv.tourOn : sTbLv.tourChoose >= 0 ? sTbLv.tourChoose : sTbLv.tourCur;
}

/* Each page keeps the original eight-place tree; the last page joins the
   section winners. Only drawing is projected: all actions use the full bracket. */
static s32 Tb_BrPageCount(void) {
    return sTbLv.tourSize > LOBBY_CLASSIC_SLOTS ? sTbLv.tourSize / 8 + 1 : 1;
}

static s32 Tb_BrPageIndex(void) {
    const s32 sections = Tb_BrPageCount() - 1;
    const s32 focus = Tb_BrFocusMatch();
    if (sTb->brPage >= 0) return sTb->brPage % (sections + 1);
    if (!sections) return 0;
    if (sTbLv.tour == 2) return sections;
    if (focus < 0) return 0;
    const s32 r = Tb_BrRoundFor(&sTbLv, focus);
    return r >= 3 ? sections : (focus - (sTbLv.tourSize - (sTbLv.tourSize >> r))) / (8 >> (r + 1));
}

static void Tb_BrPageChip(s32 index, f32 *x0, f32 *x1) {
    const s32 sections = Tb_BrPageCount() - 1;
    const f32 width = sections * 25.0f + 69.0f;
    *x0 = 256.0f - width * 0.5f + index * 25.0f;
    *x1 = *x0 + (index == sections ? 69.0f : 22.0f);
}

static void Tb_BrPageView(PortLobbyView *page) {
    const PortLobbyView *full = &sTbLv;
    *page = *full;
    if (full->tourSize <= LOBBY_CLASSIC_SLOTS) {
        /* Empty first-round seats are byes, never pending qualifiers. */
        for (s32 l = 0; l < full->tourSize; ++l)
            if (page->tourLeaf[l] < 0) page->tourLeaf[l] = -2;
        return;
    }
    const s32 sections = full->tourSize / 8, index = Tb_BrPageIndex();
    const s32 finals = index == sections, size = finals ? sections : 8;
    page->tourSize = size;
    page->tourCur = page->tourOn = page->tourChoose = -1;
    for (s32 l = 0; l < size; ++l) {
        page->tourLeaf[l] = finals ? full->tourWin[full->tourSize - (full->tourSize >> 2) + l] : full->tourLeaf[index * 8 + l];
        if (!finals && page->tourLeaf[l] < 0) page->tourLeaf[l] = -2;
    }
    for (s32 r = 0; r < Tb_BrRoundsFor(page); ++r) {
        const s32 globalRound = r + (finals ? 3 : 0);
        const s32 localFirst = size - (size >> r);
        const s32 globalFirst = full->tourSize - (full->tourSize >> globalRound) + (finals ? 0 : index * (8 >> (r + 1)));
        for (s32 i = 0; i < (size >> (r + 1)); ++i) {
            const s32 local = localFirst + i, global = globalFirst + i;
            page->tourA[local] = full->tourA[global];
            page->tourB[local] = full->tourB[global];
            page->tourWin[local] = full->tourWin[global];
            page->tourHow[local] = full->tourHow[global];
            if (global == full->tourCur) page->tourCur = local;
            if (global == full->tourOn) page->tourOn = local;
            if (global == full->tourChoose) page->tourChoose = local;
        }
    }
    page->tourChamp = page->tourWin[size - 2];
}

/* The owner chooses a match's winner now (the bracket's buttons are the two names). */
static s32 Tb_BrChoosing(void) {
    s32 m = sTbLv.tourChoose;

    return sTbLv.owner && !sTbLv.phase && m >= 0 && sTbLv.tourA[m] >= 0 && sTbLv.tourB[m] >= 0;
}

static s32 Tb_BrReadyBit(void) {
    PortLobbyView *v = &sTbLv;
    s32 m = v->tourCur;
    if (v->tour!=1 || m < 0 || (m>=v->tourSize-1 && m!=LOBBY_TOUR_BRONZE) || v->phase || v->tourMe < 0 || v->tourChoose>=0)
        return 0;
    return v->tourA[m] == v->tourMe ? 1 : v->tourB[m] == v->tourMe ? 2 : 0;
}

static s32 Tb_BracketCount(void) {
    return Tb_BrChoosing() ? 3 : 1 + sTbLv.owner + (Tb_BrReadyBit() != 0);
}

static s32 Tb_BracketAct(s32 k) {
    if (Tb_BrChoosing()) {
        return k == 0 ? BR_ACT_PICK_A : k == 1 ? BR_ACT_PICK_B : BR_ACT_BACK;
    }
    if (Tb_BrReadyBit() && k-- == 0)
        return BR_ACT_READY;
    return sTbLv.owner && k == 0 ? BR_ACT_START : BR_ACT_BACK;
}

static char *Tb_BracketActName(s32 act) {
    PortLobbyView *v = &sTbLv;

    if (act == BR_ACT_PICK_A || act == BR_ACT_PICK_B) { /* (a name: not translated) */
        s32 m = v->tourChoose;

        return v->tourName[act == BR_ACT_PICK_A ? v->tourA[m] : v->tourB[m]];
    }
    if (act == BR_ACT_START) {
        return v->phase ? "Match On" : v->tour == 2 ? "New Tournament" : "Start Match";
    }
    if (act == BR_ACT_READY)
        return v->tourReadySides & Tb_BrReadyBit() ? "Ready Confirmed" : "Ready";
    return "Back to the Lobby";
}

static s32 Tb_BracketCanStart(void) {
    PortLobbyView *v = &sTbLv;

    return v->owner && !v->phase && (v->tour == 1 ? Tb_TourNextReady() : v->mode && v->entrantCount >= 2);
}

static void Tb_BracketOpen(void) {
    sTb->brCur = 0;
    sTb->brPage = -1;
    sTb->lbPop = 0;
    sTb->lbPicked = -1;
    if (sTb->lbChat) {
        Tb_ChatClose();
    }
    Tb_SetMode(TB_BRACKET);
}

static void Tb_BracketStart(void) {
    PortLobbyView *v = &sTbLv;

    if (Tb_BracketCanStart()) {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(v->tour == 1 ? LOBBY_START : LOBBY_TOUR_NEW, 0, 0);
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note(v->phase ? "A MATCH IS ON ALREADY" : v->tour == 1 ? (v->tourChoose >= 0 ? "CHOOSE THE WINNER OF THE DISPUTED MATCH ON THE BRACKET" : v->tourCur >= 0 ? "WAITING FOR A PLAYER WHO LOST THE CONNECTION" : "NO MATCH LEFT TO PLAY") : "PUT AT LEAST TWO PLAYERS IN THE PLAYER PLACES");
    }
}

static void Tb_BracketUpdate(s32 live) {
    Pad *pad = &gPad[0];
    PortLobbyView *v = &sTbLv;
    s32 count = Tb_BracketCount();

    if (Tb_LobbyNews()) return;
    if (v->state != 2 || v->tour == 0) { /* closed, left, called off: the lobby's page says what there is to say */
        sTb->lbHostPose = -1;
        Tb_SetMode(TB_LOBBY);
        return;
    }
    if (sTb->brCur >= count) {
        sTb->brCur = 0;
    }
    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (Tb_BracketCanStart()) {
        Ps_Prompt(7, Tb_BracketActName(BR_ACT_START));
    }
    if (v->tourSize > LOBBY_CLASSIC_SLOTS) Ps_Prompt(3, "Change Bracket");
    Ps_Prompt(8, "Export JSON");
    if (!live) {
        return;
    }
    if (pad->gamePressed & PADG_SELECT) {
        Tb_Note(Port_LobbyExportBracket() ? "Tournament JSON saved next to the game." :
                                          "Could not save the tournament JSON.");
        return;
    }
    if (v->tourSize > LOBBY_CLASSIC_SLOTS && ((pad->gamePressed & PADG_SQUARE) ||
        (pad->gameRepeat & (PADG_UP | PADG_DOWN | PADG_UP2 | PADG_DOWN2)))) {
        const s32 step = (pad->gameRepeat & (PADG_UP | PADG_UP2)) ? -1 : 1;
        sTb->brPage = (Tb_BrPageIndex() + step + Tb_BrPageCount()) % Tb_BrPageCount();
        Snd_PlaySe(1,0);
    }
    if (Ps_Side() != 0 && count > 1) {
        sTb->brCur = (sTb->brCur + Ps_Side() + count) % count;
        Snd_PlaySe(1, 0);
    }
    if (pad->gamePressed & PADG_CROSS) {
        if (Tb_BracketAct(sTb->brCur) == BR_ACT_START) {
            Tb_BracketStart();
        } else if (Tb_BracketAct(sTb->brCur) == BR_ACT_READY) {
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_READY, 1, 0);
        } else if (Tb_BracketAct(sTb->brCur) != BR_ACT_BACK) { /* the owner's choice of the winner: final */
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_TOUR_CHOOSE, Tb_BracketAct(sTb->brCur) == BR_ACT_PICK_A ? 0 : 1, 0);
            sTb->brCur = 0;
        } else {
            Snd_PlaySe(1, 2);
            sTb->lbHostPose = -1;
            Tb_SetMode(TB_LOBBY);
        }
    } else if (pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Snd_PlaySe(1, 2);
        sTb->lbHostPose = -1;
        Tb_SetMode(TB_LOBBY);
    } else if ((pad->gamePressed & PADG_START) && v->owner) {
        Tb_BracketStart();
    }
}

/* A line of the bracket, from (x0, y0) along to x1, then up or down to y1 (a match's side: from where its entrant
   comes to the match's node). */
static void Tb_BrLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 c) {
    f32 a = x0 < x1 ? x0 : x1;
    f32 b = x0 < x1 ? x1 : x0;

    Ps_Rect(a - 1.0f, y0 - 1.0f, b + 1.0f, y0 + 1.0f, c, c);
    if (y1 != y0) {
        Ps_Rect(x1 - 1.0f, (y0 < y1 ? y0 : y1) - 1.0f, x1 + 1.0f, (y0 < y1 ? y1 : y0) + 1.0f, c, c);
    }
}

static void Tb_BrBtnBox(s32 k, f32 *x0, f32 *x1) {
    if (Tb_BracketCount() == 3) { /* (the two names, then Back to the Lobby) */
        *x0 = 52.0f + 140.0f * (f32)k;
        *x1 = *x0 + 128.0f;
    } else if (Tb_BracketCount() == 1) {
        *x0 = 186.0f;
        *x1 = 326.0f;
    } else {
        *x0 = k == 0 ? 120.0f : 262.0f;
        *x1 = k == 0 ? 250.0f : 392.0f;
    }
}

static void Tb_DrawBracket(void) {
    PortLobbyView page;
    Tb_BrPageView(&page);
    PortLobbyView *v = &page;
    s32 size = v->tourSize;
    s32 focus = v->tourOn >= 0 ? v->tourOn : v->tourChoose >= 0 ? v->tourChoose : v->tourCur;
    u32 dim = Ps_Rgba(0x78, 0x80, 0xB0, 0x70);
    u32 bye = Ps_Rgba(0x50, 0x50, 0x60, 0x40);
    u32 gold = Ps_Rgba(0xFF, 0xD0, 0x48, 0x80);
    u32 glow = Ps_Mix(Ps_Rgba(0x58, 0xD8, 0xFF, 0x80), Ps_Rgba(0xE8, 0xFF, 0xFF, 0x80), Tb_Beat(48)) | 0x80000000u; /* (Ps_Mix: the colour alone) */
    s32 m;
    s32 l;
    s32 k;

    if (v->state != 2 || size < 2) {
        return;
    }
    Ps_Panel(TBO_KIT_WINDOW, 12.0f, 52.0f, 500.0f, 316.0f, 0x80);
    if (Tb_BrPageCount() > 1) {
        const s32 active = Tb_BrPageIndex();
        for (s32 index = 0; index < Tb_BrPageCount(); ++index) {
            f32 x0, x1;
            Tb_BrPageChip(index, &x0, &x1);
            Ps_Pill(index == active ? TBO_KIT_SEL : TBO_KIT_BAR, x0, 71.0f, x1, 86.0f, 0x80);
        }
    }
    /* the lines: each match's two sides, from where they come to where they meet */
    for (m = 0; m < size - 1; m++) {
        f32 nx;
        f32 ny;
        s32 s;

        Tb_BrNode(v, m, &nx, &ny);
        for (s = 0; s < 2; s++) {
            s32 p = Tb_BrPart(v, m, s);
            f32 fx;
            f32 fy;
            u32 c = dim;

            Tb_BrFrom(v, m, s, &fx, &fy);
            if (p == -2) {
                c = bye;
            } else if (p >= 0 && v->tourWin[m] == p) {
                c = gold;
            } else if (m == focus && p >= 0) {
                c = glow;
            }
            Tb_BrLine(fx, fy, nx, ny, c);
        }
    }
    /* the final up to the champion */
    Ps_Rect(255.0f, BR_CH_Y1, 257.0f, Tb_BrMid() + 1.0f, v->tourChamp >= 0 ? gold : dim, v->tourChamp >= 0 ? gold : dim);
    /* the entrants' boxes */
    for (l = 0; l < size; l++) {
        s32 half = l >= size / 2;
        f32 y = Tb_BrLeafY(v, l - half * (size / 2));
        f32 x0 = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X0;
        f32 x1 = half ? 512.0f - BR_LEAF_X0 : BR_LEAF_X1;
        s32 e = v->tourLeaf[l];

        if (e < 0) {
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, 0x40);
        } else if (e == v->tourChamp) {
            Ps_Pill(TBO_KIT_GOLD, x0, y - 11.0f, x1, y + 11.0f, 0x80);
        } else if (v->tourDrop[e] > 0) { /* (away: its place held) */
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, 0x58);
        } else if (focus >= 0 && (v->tourA[focus] == e || v->tourB[focus] == e)) {
            Ps_Pill(TBO_KIT_SEL, x0 - 2.0f, y - 13.0f, x1 + 2.0f, y + 13.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, v->tourGone[e] || Tb_BrOut(&sTbLv, e) ? 0x58 : 0x80);
        }
    }
    /* the champion's box */
    if (v->tourChamp >= 0) {
        Ps_Pill(TBO_KIT_GOLD, 186.0f, BR_CH_Y0, 326.0f, BR_CH_Y1, 0x80);
    } else {
        Ps_Pill(TBO_KIT_BAR, 196.0f, BR_CH_Y0 + 2.0f, 316.0f, BR_CH_Y1 - 2.0f, 0x58);
    }
    for (k = 0; k < Tb_BracketCount(); k++) {
        f32 x0;
        f32 x1;
        s32 act = Tb_BracketAct(k);

        Tb_BrBtnBox(k, &x0, &x1);
        if (k == sTb->brCur) {
            Ps_Pill(TBO_KIT_SEL, x0 - 2.0f, BR_BTN_Y - 2.0f, x1 + 2.0f, BR_BTN_Y + 26.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0, BR_BTN_Y, x1, BR_BTN_Y + 24.0f, act == BR_ACT_START && !Tb_BracketCanStart() ? 0x58 : 0x80);
        }
    }
}

static void Tb_DrawBracketText(void) {
    static char line[96];
    PortLobbyView page;
    Tb_BrPageView(&page);
    PortLobbyView *v = &page;
    s32 size = v->tourSize;
    s32 focus = v->tourOn >= 0 ? v->tourOn : v->tourChoose >= 0 ? v->tourChoose : v->tourCur;
    const s32 section = sTbLv.tourSize > LOBBY_CLASSIC_SLOTS && Tb_BrPageIndex() < Tb_BrPageCount() - 1;
    s32 l;
    s32 k;

    if (v->state != 2 || size < 2) {
        return;
    }
    sprintf(line, Tb_Fmt("%d ENTRANTS"), (int)v->tourCount);
    Ps_Text(26.0f, Ps_TextTop(66.0f, 0.46f), line, 0.46f, 160.0f, 2);
    const s32 match = sTbLv.tourOn >= 0 ? sTbLv.tourOn : sTbLv.tourCur;
    const s32 wins = Lobby_TournamentWinsNeeded(sTbLv.tourSize, match);
    if (wins) {
        if (match == LOBBY_TOUR_BRONZE)
            snprintf(line, sizeof(line), Tb_Fmt("Third place (FT%d)"), (int)wins);
        else snprintf(line, sizeof(line), "FT%d", (int)wins);
        Ps_Align(1);
        Ps_TextRaw(256.0f, Ps_TextTop(64.0f, .46f), line, .46f, 155.0f, 2);
    }
    Ps_Align(2);
    Ps_Text(486.0f, Ps_TextTop(64.0f, 0.46f), sTbLv.tourOn >= 0 ? "A MATCH IS ON" : v->tour == 2 ? "TOURNAMENT OVER" : "TOURNAMENT ON", 0.46f, 160.0f, v->tour == 2 ? 4 : 5);
    Ps_Align(0);
    if (Tb_BrPageCount() > 1) {
        const s32 active = Tb_BrPageIndex();
        Ps_Align(1);
        for (s32 index = 0; index < Tb_BrPageCount(); ++index) {
            f32 x0, x1;
            Tb_BrPageChip(index, &x0, &x1);
            sprintf(line, "%c", 'A' + (int)index);
            Ps_Text((x0+x1)*0.5f, Ps_TextTop(78.5f, .42f), index == Tb_BrPageCount() - 1 ? "Final Rounds" : line,
                    .42f, x1-x0-6.0f, index == active ? 1 : 0);
        }
        Ps_Align(0);
    }
    for (l = 0; l < size; l++) {
        s32 half = l >= size / 2;
        f32 y = Tb_BrLeafY(v, l - half * (size / 2));
        f32 x0 = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X0;
        f32 x1 = half ? 512.0f - BR_LEAF_X0 : BR_LEAF_X1;
        s32 e = v->tourLeaf[l];
        s32 on = e >= 0 && focus >= 0 && (v->tourA[focus] == e || v->tourB[focus] == e) && e != v->tourChamp;
        s32 tag = e >= 0 && v->tourDrop[e] == 0 && (v->tourGone[e] || e == v->tourMe);
        f32 room = x1 - x0 - (tag ? 50.0f : 24.0f);

        Ps_Align(half ? 2 : 0);
        if (e < 0) {
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y, 0.5f), e == -2 ? "BYE" : "Pending", 0.5f, x1 - x0 - 24.0f, 4);
        } else if (v->tourDrop[e] > 0) { /* its game fell silent: the place is held, the time left under the name */
            static char away[48];

            sprintf(away, Tb_Fmt("DISCONNECTED %d:%02d"), (int)(v->tourDrop[e] / 60), (int)(v->tourDrop[e] % 60));
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y - 5.0f, 0.44f), v->tourName[e], 0.44f, x1 - x0 - 24.0f, 4);
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y + 6.0f, 0.38f), away, 0.38f, x1 - x0 - 24.0f, 1);
        } else {
            Ps_TextRaw(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y, 0.54f), v->tourName[e], 0.54f, room,
                    on ? 1 : v->tourGone[e] || Tb_BrOut(&sTbLv, e) ? 4 : e == v->tourMe ? 3 : 0);
        }
        Ps_Align(0);
        if (tag) {
            Ps_Align(1);
            Ps_Text(half ? x0 + 22.0f : x1 - 22.0f, Ps_TextTop(y, 0.34f), v->tourGone[e] ? "LEFT" : "YOU", 0.34f, 30.0f, v->tourGone[e] ? 4 : 0);
            Ps_Align(0);
        }
    }
    Ps_Align(1);
    Ps_Text(256.0f, Ps_TextTop(BR_CH_Y0 - 11.0f, 0.46f), section ? "QUALIFIED" : "CHAMPION", 0.46f, 160.0f, 2);
    if (v->tourChamp >= 0) {
        Ps_TextRaw(256.0f, Ps_TextTop((BR_CH_Y0 + BR_CH_Y1) * 0.5f, 0.7f), v->tourName[v->tourChamp], 0.7f, 124.0f, 0);
    } else {
        Ps_Text(256.0f, Ps_TextTop((BR_CH_Y0 + BR_CH_Y1) * 0.5f, 0.50f), v->tour == 2 ? "No Champion" : "Pending", 0.50f, 102.0f, 4);
    }
    Ps_Text(256.0f, Ps_TextTop(Tb_BrMid() + 15.0f, 0.42f), section ? "QUALIFIER" : "FINAL", 0.42f, 92.0f, focus == size - 2 && v->tour == 1 ? 1 : 4);
    if (!v->phase && v->tourReadySeconds > 0) {
        char timer[96];
        sprintf(timer, Tb_Fmt("Confirm Ready within %d s"), v->tourReadySeconds);
        Ps_Text(256.0f, Ps_TextTop(BR_BTN_Y - 9.0f, 0.42f), timer, 0.42f, 440.0f, 1);
    } else if (sTbLv.tourChoose >= 0 && !sTbLv.phase) {
        Ps_Text(256.0f, Ps_TextTop(BR_BTN_Y - 9.0f, 0.42f), v->owner ? "THE TWO GAMES DISAGREE ON THIS MATCH: CHOOSE THE WINNER" : "THE OWNER IS CHOOSING THE WINNER",
                0.42f, 440.0f, 1);
    }
    Ps_Align(1);
    for (k = 0; k < Tb_BracketCount(); k++) {
        f32 x0;
        f32 x1;
        s32 act = Tb_BracketAct(k);

        Tb_BrBtnBox(k, &x0, &x1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(BR_BTN_Y + 12.0f, 0.54f), Tb_BracketActName(act), 0.54f, x1 - x0 - 14.0f,
                k == sTb->brCur ? 1 : act == BR_ACT_START && !Tb_BracketCanStart() ? 4 : 0);
    }
    Ps_Align(0);
}

/* The box's line on the bracket page: the match on or next, and its round; the champion. */
static char *Tb_BracketHelp(void) {
    static char line[224];
    s32 m = Tb_BrFocusMatch();

    if (sTbLv.tour == 2) {
        if (sTbLv.tourChamp >= 0) {
            Tb_Subst(line, 224, "%s is the champion! Congratulations!", sTbLv.tourName[sTbLv.tourChamp], NULL, 0);
        } else {
            Ps_Copy(line, Tb_Fmt("The tournament is over."), 224);
        }
        if (sTbLv.tourWin[LOBBY_TOUR_BRONZE] >= 0) {
            static char placement[64];
            Tb_Subst(placement, sizeof(placement), "Third place: %s.",
                     sTbLv.tourName[sTbLv.tourWin[LOBBY_TOUR_BRONZE]], NULL, 0);
            Ps_Cat(line, " ", 224);
            Ps_Cat(line, placement, 224);
        }
        if (sTbLv.owner) {
            Ps_Cat(line, " ", 224);
            Ps_Cat(line, Tb_Fmt("New Tournament draws another of the player places."), 224);
        }
        return line;
    }
    if (m < 0 || sTbLv.tourA[m] < 0 || sTbLv.tourB[m] < 0) {
        return "Waiting for the next match...";
    }
    if (sTbLv.tourChoose >= 0 && sTbLv.tourOn < 0) { /* the two games disagreed twice: the owner's choice */
        Tb_Subst(line, 224, "%s vs %s", sTbLv.tourName[sTbLv.tourA[m]], sTbLv.tourName[sTbLv.tourB[m]], 0);
        Ps_Cat(line, ": ", 224);
        Ps_Cat(line, Tb_Fmt(sTbLv.owner ? "The two games disagree on this match: choose the winner." : "The owner is choosing the winner."), 224);
        return line;
    }
    Tb_Subst(line, 224, sTbLv.tourOn >= 0 ? "Now: %s vs %s" : "Next: %s vs %s", sTbLv.tourName[sTbLv.tourA[m]], sTbLv.tourName[sTbLv.tourB[m]], 0);
    Ps_Cat(line, " (", 224);
    Ps_Cat(line, Tb_Fmt(Tb_BrRoundName(m)), 224);
    Ps_Cat(line, ").", 224);
    if (sTbLv.tourOn < 0 && (sTbLv.tourDrop[sTbLv.tourA[m]] > 0 || sTbLv.tourDrop[sTbLv.tourB[m]] > 0)) {
        static char wait[96];

        Tb_Subst(wait, 96, "Waiting for %s to come back.", sTbLv.tourName[sTbLv.tourDrop[sTbLv.tourA[m]] > 0 ? sTbLv.tourA[m] : sTbLv.tourB[m]], NULL, 0);
        Ps_Cat(line, " ", 224);
        Ps_Cat(line, wait, 224);
    } else if (sTbLv.tourOn < 0) {
        Ps_Cat(line, " ", 224);
        Ps_Cat(line, Tb_Fmt(sTbLv.owner ? "Start it when both are here!" : "The owner starts it."), 224);
    }
    return line;
}

/* What the screen reader says the bracket page's cursor is on. */
static void Tb_BracketFocus(char *focus) {
    s32 act = Tb_BracketAct(sTb->brCur);

    Ps_Copy(focus, act == BR_ACT_PICK_A || act == BR_ACT_PICK_B ? "Choose the winner: " : "", 160);
    Ps_Cat(focus, Tb_BracketActName(act), 160);
}

/* What the hosts say in the box at the foot of the screen (two lines at most). */
static char *Tb_Help(void) {
    switch (sTb->mode) {
    case TB_HUB:
        return sTbHubSay[sTb->hubCur];
    case TB_TRAINING:
        return sPracticeHelp[sPracticeRow];
    case TB_DIOS_TUBE: {
        if(sDiosTubeRow>=0&&sDiosTubeRow<sDiosTubeCatalog.count){
            static char caption[TB_BOX_LINE];
            const Bt4DiosEntry *fight=&sDiosTubeCatalog.entries[sDiosTubeRow];
            snprintf(caption,sizeof(caption),"\xC2\xA1" "Disfrut\xC3\xA1 del combate de %s contra %s!",
                     fight->players[0][0]?fight->players[0]:"Jugador 1",
                     fight->players[1][0]?fight->players[1]:"Jugador 2");
            return caption;
        }
        return "Mira los combates destacados de las ultimas 24 horas. "
               "La cartelera se renueva el domingo a las 23:59 (hora argentina).";
    }
    case TB_TUTORIAL:
        return sTutorialHelp[sTutorialRow];
    case TB_ROOM_MENU:
        return sRoomMenuRow ? "Enter the code shared by the host." : "Browse open duel, tournament and Tag Team rooms.";
    case TB_OPEN_ROOMS:
        return "Select an open room to join it.";
    case TB_ROOM_PRIVACY:
        return sPrivacyRow?"Anyone can find and join this room.":"Share the room code with the people you invite.";
    case TB_TAG:{
        static char *offlineHelp[TAG_OFF_ROWS]={
            "Choose solo play, two local opponents, two allied players or spectator mode.",
            "Choose one to five fighters for Team 1.",
            "Choose one to five fighters for Team 2.",
            "Set the match time limit.",
            "Set the difficulty of the CPU fighters.",
            "Allow saved Custom 1, Custom 2 and Custom 3 presets.",
            "Set each team's revival rules, CPU rescues and Senzu Beans.",
            "Set health rules for each fighter in this local battle.",
            "Choose the referee, stage destruction and CPU transformations for this local battle.",
            "Choose the fighters and the stage."};
        if(Tb_TagOffline())return offlineHelp[sTb->tagCur];
        if(sTb->tagCur==TAG_NET_BATTLE_RULES)return "Set shared battle rules. The host's settings apply to everyone in this room.";
        if(!sTb->tagSetup)return sTb->tagCur==0?"Search for a simultaneous 2 vs 2 battle.":sTb->tagCur==1?"Create a team battle or Free for All room for up to ten fighters.":"Join a room with its code.";
        static char *help[9]={
            "Choose team battles or Free for All with up to ten fighters.",
            "Set the number of slots on Team 1. Both teams can have up to ten fighters in total.",
            "Set the number of slots on Team 2. The teams can have different numbers of fighters.",
            "Choose a time limit or play until one team is defeated.",
            "Fill empty slots with CPU fighters or leave them open. You can also edit each slot in the room.",
            "Set the starting CPU difficulty. Each CPU slot can have its own difficulty in the room.",
            "Create a room and share its code. You can start with empty slots if both teams have a fighter.",
            "Join your friends with a six-character room code. Everyone must use the same BT4 build.",
            "Search for a simultaneous 2 vs 2 battle."};
        return help[sTb->tagCur>=0&&sTb->tagCur<9?sTb->tagCur:0];}
    case TB_TAG_OPTIONS:
        if(sTagSettingsRow==TAG_OPT_JOINT)return "Local battles: hold L2 and press R3 near a CPU ally to coordinate your energy attacks. Both fighters need ki and compatible techniques.";
        return "Set the camera for your Tag Team battles.";
    case TB_TAG_BATTLE_RULES:
        if(sTagBattleRuleRow==TAG_RULE_ROLLBACK)
            return "Set how many frames your game can predict in online Tag Team battles.";
        if(sTagBattleRuleReturn==TB_TAG_ROOM&&!Port_TagHost())return "These are the host's battle rules. All players use the same settings.";
        if (sTagBattleRuleRow == TAG_RULE_DELAY)
            return sTagBattleRuleReturn==TB_TAG_ROOM ?
                "The minimum input delay was set when the room was created." :
                "Set the minimum input delay in frames. Automatic adapts to the connection.";
        if (sTagBattleRuleRow == TAG_RULE_REFEREE) return "Choose who announces the fight.";
        if (sTagBattleRuleRow == TAG_RULE_STAGE)
            return "Allow powerful attacks to destroy stages that have a destroyed version.";
        return "Allow CPU fighters on this team to transform. Players and cooperative fusion have their own controls.";
    case TB_TAG_SHARED:return "Set shared battle rules. The host's settings apply to everyone in this room.";
    case TB_TAG_HEALTH:
        if(sTagFighterPage){
            if(sTagHealthRow==TAG_COMBAT_PRESET)return "Boss preset: no flinching, 150% damage dealt and 50% damage received. Health is set separately.";
            if(sTagHealthRow==TAG_COMBAT_APPLY)return "Copy this fighter's combat settings to the active slots on the same team.";
            return "Tune each fighter's damage, resistance and reaction to hits.";
        }
        if (sTagHealthRow == TAG_HP_MAX || sTagHealthRow == TAG_HP_START)
            return "Exact HP overrides the multiplier or percentage.";
        if (sTagHealthRow == TAG_HP_SCALE) return "Press Confirm to cycle x1, x10, x40 and x100. Use Left/Right for other values.";
        if (sTagHealthRow == TAG_HP_PERCENT) return "Press Confirm for half, near defeat or full health. Use Left/Right for a custom percentage.";
        if (sTagHealthRow == TAG_HP_APPLY) return "Copy this fighter's health settings to the active slots on the same team.";
        return "Choose a fighter slot to edit. Each slot has its own health settings.";
    case TB_TAG_FUSION:
        if(sTagFusionTimeEdit)return "Left/Right selects minutes or seconds. Up/Down changes the selected value. X or Triangle finishes editing.";
        return "Modern: tap R3 for Transformations or hold R3 for Fusions. Press R3 again to close. Press a D-pad direction to select, then press it again to confirm. Circle closes the wheel. Hold L3 + R3 to request separation. Once accepted, it starts automatically at the required whole Blast Stocks. Choose Accept or Decline with D-pad Left/Right and confirm with R3. Preparation ON: approach your partner and stay still. An interruption resets the countdown. OFF: fuse after acceptance. Requester control or timed alternation follows these settings.";
    case TB_TAG_RECOVERY:
        if(sTagRecoveryRow==TAG_REC_TEAM1||sTagRecoveryRow==TAG_REC_TEAM2)
            return "Enable revival independently for each team. A fully defeated team cannot revive itself.";
        if(sTagRecoveryRow==TAG_REC_BEANS)return "Set the number of Senzu Beans each fighter can use. Hold L2 and press SELECT to heal.";
        if(sTagRecoveryRow==TAG_REC_CPU)return "CPU allies assess nearby enemies before approaching a downed teammate. Interrupted progress is retained.";
        return "Stay near a downed ally to revive them. Extra helpers speed up recovery; movement and hits interrupt your contribution.";
    case TB_TAG_ROOM:
        if(sTb->tagQuick&&Port_TagPhase()<2)return "Waiting for four players to join the 2 vs 2 battle.";
        if(sTb->tagChatTyping)return "Type your message with the keyboard. ENTER sends it and ESC closes the chat.";
        if(!Port_TagHost())return "The host arranges the teams and starts character selection.";
        if(sTb->tagMoving>=0)return "Choose a destination slot for this player.";
        return "Arrange the teams and choose your fighters.";
    case TB_CREATE:
        if (sTb->crCur == CR_DELAY && sTb->delay < 0)
            return "Automatic input delay uses the ping and the room's rollback setting.";
        return sTb->createAddress?"Host a lobby by address. Share your address and port with the other players.":"Choose the match rules, create a room and share its code.";
    case TB_ADDR:
        return "Enter the host address and port, then choose Join.";
    case TB_BRACKET:
        return Tb_BracketHelp();
    case TB_JOIN:
        return sTb->tagJoin?"Enter the six-character room code or paste it from the clipboard, then confirm to join.":"Enter the six-character room code or paste it from the clipboard, then confirm to join.";
    case TB_WAIT:
        if(sTb->found)return "Here we go! The match is starting!";
        if(sTb->host==2)return "Quick Match searches its public queue. It only matches players using the same battle type. To enter a room code, choose Join Room.";
        if(sTb->host)return "Your private room is open. Share its code; your rival must choose Join Room and enter it. Quick Match does not use room codes.";
        return "Joining the private room with this code. Wait for the host to connect.";
    case TB_BLOCK:
        return sTb->blockBack==TB_TAG||(sTb->blockBack==TB_JOIN&&sTb->tagJoin)?"Every player needs the same BT4 B14 Rev2 build and verified game data.":"Online fights require the same BT4 B14 Rev2 build and verified data on both computers.";
    case TB_SPAR:
        return "Warm up at the tournament while we search! Pick yourself and a sparring partner.";
    case TB_QUICK:
        return sTb->qkCur == 1 ? "Auto: rivals near you first. A region: players there first, everyone after 40 s. Anywhere: the fastest."
                               : "Press Search to enter the public queue. It only matches players searching the same battle type. To use a room code, choose Join Room.";
    case TB_NAME:
        return "Enter your player name, then choose Done. SQUARE deletes a character; START confirms.";
    case TB_RANKED:
        return sTb->rankedPage==2?"Ranked rules, monthly seasons and rewards.":"Play one-on-one Ranked matches and view the global standings.";
    case TB_PROFILE:
        return "Choose the player name shown to opponents and other players in your rooms.";
    case TB_LOBBY:
        if (sTbLv.state == 1) {
            return sTbLv.owner ? "Opening your lobby! The others join it with its code." : "Knocking at the lobby's door...";
        }
        if (sTbLv.state == 3) {
            return "You are out of that lobby. OK takes you back to the online menu.";
        }
        if (sTb->lbChat) {
            return "Type a line for everyone in the lobby, then Done! Start sends it too.";
        }
        if (sTbLv.mode) {
            if(Tb_BrReadyBit()&&!(sTbLv.tourReadySides&Tb_BrReadyBit())){
                static char timer[96];
                if(sTbLv.tourReadySeconds>0){
                    snprintf(timer,sizeof(timer),Tb_Fmt("Confirm Ready within %d s"),sTbLv.tourReadySeconds);
                    return timer;
                }
                return "Confirm Ready for your next match.";
            }
            if (sTbLv.tour != 0) return "Open the bracket to see who's up next. Spectator slots can watch the match.";
            if (!sTbLv.owner) return "Players in numbered slots enter the draw. The other slots are for spectators.";
            return sTbLv.code[0] ? "Share the room code. Players in numbered slots enter the draw."
                                : "Share your address and port. Players in numbered slots enter the draw.";
        }
        if (!sTbLv.owner) {
            return "Welcome to the lobby! Its owner picks who plays and starts the match. Chat while you wait!";
        }
        return sTbLv.code[0] != 0 ? "Your lobby is open! Give the others its code: they join with Join Room. Then put two of you in 1P and 2P."
                                  : "Your lobby is open! The others join with your address and port. Then put two of you in 1P and 2P.";
    }
    return "";
}

/* Each page's title (by TB_ mode), as its heading shows it and the screen reader says it. */
static char *sTbTitle[] = {"Tenkaichi Budokai Online","New Lobby","Join","Searching","Profile","Profile","Quick Match","Train While Waiting","Tenkaichi Budokai Online","Tag Team","Tag Team Room","Lobby","Join by Address","Tournament","Ranked","Tag Team Settings", [TB_TAG_HEALTH] = "Fighter settings", [TB_TAG_RECOVERY] = "Recovery settings", [TB_TAG_FUSION] = "Cooperative fusion", [TB_TAG_BATTLE_RULES] = "Battle rules", [TB_TAG_SHARED] = "Tag Team Settings", [TB_TRAINING] = "Training", [TB_TUTORIAL] = "Tag Team Tutorial", [TB_OPEN_ROOMS] = "Public Rooms", [TB_ROOM_PRIVACY] = "Room Access", [TB_ROOM_MENU] = "Public Rooms", [TB_DIOS_TUBE] = "Dios Tube", [TB_ONLINE_RULES] = "Online Game Rules", [TB_BANNED] = "Online Access Suspended"};

/* ---- the screen reader (port/src/gs/a11y.c; silent unless the player has it on). The game's own screens are read
   from their state by port/src/a11y_game.c; these pages say what they show themselves: the page's title as it opens,
   then what the cursor is on (and its value), the code or the name typed so far, and the notes. The hosts' line is
   the box's, which the reader reads as it reads the game's. ---- */
extern void PortA11y_Say(const char *text, int flags);
#define TB_SAY_INTERRUPT 1

/* A lobby's code letter by letter ("J D Y 2 T E"). */
static void Tb_Spell(char *out, const char *code, s32 max) {
    s32 n = 0;
    s32 i;

    for (i = 0; code[i] != 0 && n < max - 3; i++) {
        if (n > 0) {
            out[n++] = ' ';
        }
        out[n++] = code[i];
    }
    out[n] = 0;
}

/* What a keypad's cursor is on: a key's character, or a button's label. */
static void Tb_KeyFocus(char *out, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb) {
    s32 k;

    out[0] = 0;
    if (sTb->keyRow < rows) {
        out[0] = keys[sTb->keyRow][sTb->keyCol];
        out[1] = 0;
        return;
    }
    for (k = 0; k < nb; k++) {
        if (sTb->keyRow == rows + b[k].row && sTb->keyCol >= b[k].c0 && sTb->keyCol <= b[k].c1) {
            Ps_Copy(out, b[k].label, 32);
        }
    }
}

/* Once a frame, after the page's update. */
static void Tb_Speak(void) {
    static s32 mode = -1;
    static char said[160];
    static char typed[40];
    static s32 noted;
    char focus[160];
    char part[64];
    char now[40];

    if (sTb->frames == 0) { /* (the screens opened again) */
        mode = -1;
        typed[0] = 0;
    }
    focus[0] = 0;
    now[0] = 0;
    switch (sTb->mode) {
    case TB_HUB:
        Ps_Copy(focus, sTbHubName[sTb->hubCur], 160);
        if (!sTbHubReady[sTb->hubCur]) {
            Ps_Cat(focus, ", soon", 160);
        }
        break;
    case TB_RANKED:
        Ps_Copy(focus, sTbRankedActions[sTb->rankedPage ? sTb->rankedPage : sTb->rankedCur], 160);
        break;
    case TB_TRAINING:
        Ps_Copy(focus,sPracticeActions[sPracticeRow],160);break;
    case TB_TUTORIAL:
        Ps_Copy(focus,sTutorialActions[sTutorialRow],160);break;
    case TB_ROOM_PRIVACY:
        Ps_Copy(focus,sPrivacyActions[sPrivacyRow],160);break;
    case TB_ROOM_MENU:
        Ps_Copy(focus,sRoomMenuActions[sRoomMenuRow],160);break;
    case TB_OPEN_ROOMS:
        if(sRooms.count)Ps_Copy(focus,sRooms.rooms[sDirectoryRow].name,160);
        break;
    case TB_TAG:
        Ps_Copy(focus, "Tag Team", 160); break;
    case TB_TAG_SHARED:Ps_Copy(focus,sTagSharedLabels[sTagSharedCur],160);break;
    case TB_TAG_OPTIONS:
        Ps_Copy(focus,sTagOptions[sTagSettingsRow],160);break;
    case TB_TAG_HEALTH:
        Ps_Copy(focus,sTagFighterPage?(char *)sTagFighterCombatLabels[sTagHealthRow]:sTagHealthLabels[sTagHealthRow],160); break;
    case TB_TAG_FUSION:
        Ps_Copy(focus,sTagFusionLabels[sTagFusionRow],160);break;
    case TB_TAG_RECOVERY:
        Ps_Copy(focus,sTagRecoveryLabels[sTagRecoveryRow],160);break;
    case TB_TAG_BATTLE_RULES:
        Ps_Copy(focus, sTagBattleRuleLabels[sTagBattleRuleRow], 160); break;
    case TB_TAG_ROOM:
        sprintf(focus, "Tag Team Room, %d of %d fighters", Port_TagCount(), Port_TagCapacity()); break;
    case TB_CREATE:
        Ps_Copy(focus,sTbCreateLabel[sTb->crCur],160);
        break;
    case TB_ADDR:
        Ps_Copy(focus,"Join by Address",160);
        break;
    case TB_BRACKET:
        Tb_BracketFocus(focus);
        break;
    case TB_JOIN:
        Tb_KeyFocus(focus, KEY_ROWS, sTbKeys, sTb->tagJoin?sTagJoinBtn:sTbJoinBtn, 3);
        Ps_Copy(now, sTb->code, 40);
        break;
    case TB_NAME:
        Tb_KeyFocus(focus, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        Ps_Copy(now, sTb->typed, 40);
        break;
    case TB_WAIT:
        if (sTb->found) {
            Ps_Copy(focus, "Your rival is here! The match begins.", 160);
            if (Port_LobbyRivalRegion()[0] != 0) {
                Ps_Cat(focus, " Your rival is from ", 160);
                Ps_Cat(focus, (char *)Port_LobbyRivalRegion(), 160);
            }
        } else if (sTb->host == 2) {
            Ps_Copy(focus, sTb->queue ? "Quick match, teams: searching" : "Quick match, one on one: searching", 160);
        } else {
            Ps_Copy(focus, "Joining lobby ", 160);
            Tb_Spell(part, sTb->code, 64);
            Ps_Cat(focus, part, 160);
        }
        break;
    case TB_QUICK:
        if (sTb->qkCur == 0) {
            Ps_Copy(focus, sTb->queue ? "Battle: teams" : "Battle: one on one", 160);
        } else if (sTb->qkCur == 1) {
            Ps_Copy(focus, "Region: ", 160);
            Ps_Cat(focus, sTbRegionName[sTb->region], 160);
        } else {
            Ps_Copy(focus, "Search", 160);
        }
        break;
    case TB_SPAR:
        if (sTb->spCur == 0) {
            Ps_Copy(focus, "You: ", 160);
            Ps_Cat(focus, Tb_Fighter(sTb->spMe), 160);
        } else if (sTb->spCur == 1) {
            Ps_Copy(focus, "Partner: ", 160);
            Ps_Cat(focus, Tb_Fighter(sTb->spFoe), 160);
        } else {
            Ps_Copy(focus, "Start training", 160);
        }
        break;
    case TB_BLOCK:
        Ps_Copy(focus, "Cannot go online. Online matches are only between two matching BT4 B14 Rev2 builds.", 160);
        break;
    case TB_LOBBY:
        Tb_LobbyFocus(focus, now);
        break;
    default:
        Ps_Copy(focus, "Name: ", 160);
        Ps_Cat(focus, (char *)Port_NetNameGet(), 160);
        break;
    }
    if (sTb->mode != mode) {
        static char line[224];

        mode = sTb->mode;
        const char *title = (u32)mode < sizeof(sTbTitle) / sizeof(sTbTitle[0]) ? sTbTitle[mode] : NULL;
        Ps_Copy(line, title ? title : sTbTitle[TB_HUB], sizeof(line));
        Ps_Cat(line, ". ", 224);
        Ps_Cat(line, focus, 224);
        PortA11y_Say(line, TB_SAY_INTERRUPT);
        Ps_Copy(said, focus, 160);
        Ps_Copy(typed, now, 40);
    } else { /* what was typed, then where the cursor went (one line: two in one blank, the second cuts the first) */
        static char line[256];
        s32 k;

        line[0] = 0;
        for (k = 0; now[k] == typed[k] && now[k] != 0; k++) {
        }
        if (now[k] != typed[k]) { /* the code or the name typed so far */
            Ps_Copy(typed, now, 40);
            Ps_Copy(line, sTb->mode == TB_JOIN ? "Code: " : sTb->mode == TB_LOBBY ? "Chat: " : "Name: ", 256);
            if (sTb->mode == TB_JOIN) {
                Tb_Spell(part, now, 64);
                Ps_Cat(line, now[0] != 0 ? part : (sTb->tagJoin?"empty":"empty"), 256);
            } else {
                Ps_Cat(line, now[0] != 0 ? now : "empty", 256);
            }
        }
        for (k = 0; focus[k] == said[k] && focus[k] != 0; k++) {
        }
        if (focus[k] != said[k]) {
            Ps_Copy(said, focus, 160);
            if (line[0] != 0) {
                Ps_Cat(line, ". ", 256);
            }
            Ps_Cat(line, focus, 256);
        }
        if (line[0] != 0) {
            PortA11y_Say(line, TB_SAY_INTERRUPT);
        }
    }
    if (sTb->note > 0 && !noted) { /* a note (copied, a code that did not work ...) */
        PortA11y_Say(sTb->noteLine, 0);
    }
    {   /* the lobby: what happened (who came, the chat) as it comes */
        static unsigned heard;
        static char line[200];

        if (sTb->mode == TB_LOBBY && sTbLv.state == 2 && sTbLv.logCount > 0 && sTbLv.logTotal != heard) {
            s32 e = sTbLv.logCount - 1;

            if (sTbLv.logName[e][0] != 0) {
                Ps_Copy(line, sTbLv.logName[e], 200);
                Ps_Cat(line, ": ", 200);
                Ps_Cat(line, sTbLv.logText[e], 200);
            } else {
                Tb_LobbyLine(line, 200, sTbLv.logText[e]);
            }
            PortA11y_Say(line, 0);
        }
        heard = sTbLv.logTotal;
    }
    noted = sTb->note > 0;
}

/* The hosts' line (Tb_Help) for the game's box, in the game's text: 16-bit, 0xFEFF first, cut at spaces into lines of
   what fits (three at most) up to the step of the box's top right corner (at about 410 of the screen's 512: the box
   is the game's movie, over the whole screen). Another buffer for another line (the screen reader tells them apart by
   that). NULL: no line. */
static u16 *Tb_BoxLine(void) {
    static u16 buf[2][TB_BOX_LINE];
    static char said[TB_BOX_LINE];
    static s32 cur = -1;
    char *say = (char *)PortOnline_Text(sTb->say > 0 ? sTb->sayLine : Tb_Help());
    u16 *out;
    s32 room;
    s32 n;
    s32 start;
    s32 lines;
    s32 at;
    s32 k;

    if (say == NULL || say[0] == 0) {
        return NULL;
    }
    {   /* in the chosen language (its file's line for this one), as the rest of the menu */
        static char tr[512];
        extern int Port_TrLine(const char *original, char *out, int size);

        if (Port_TrLine(say, tr, sizeof(tr))) {
            say = tr;
        }
    }
    for (k = 0; cur >= 0 && say[k] == said[k] && say[k] != 0; k++) {
    }
    if (cur >= 0 && say[k] == said[k]) {
        return buf[cur];
    }
    Ps_Copy(said, say, TB_BOX_LINE);
    cur = cur == 0 ? 1 : 0;
    out = buf[cur];
    room = MsgWin_PortLineRoom(400);
    out[0] = 0xFEFF;
    n = 1;
    start = 1;
    lines = 1;
    at = 0;
    while (say[at] == ' ') {
        at++;
    }
    while (say[at] != 0 && n < TB_BOX_LINE - 2) {
        s32 end = at;
        s32 mark = n;

        while (say[end] != 0 && say[end] != ' ') {
            end++;
        }
        if (n > start) {
            out[n++] = ' ';
        }
        for (k = at; k < end && n < TB_BOX_LINE - 1; k++) { /* (UTF-8 to the box's 16-bit letters: a translation's accents) */
            u32 c = (u8)say[k];

            if (c >= 0xC0 && c < 0xE0 && k + 1 < end) {
                c = ((c & 0x1F) << 6) | ((u8)say[k + 1] & 0x3F);
                k += 1;
            } else if (c >= 0xE0 && c < 0xF0 && k + 2 < end) {
                c = ((c & 0x0F) << 12) | (((u8)say[k + 1] & 0x3F) << 6) | ((u8)say[k + 2] & 0x3F);
                k += 2;
            }
            out[n++] = (u16)c;
        }
        out[n] = 0;
        if (mark > start && lines < 3 && Font_GetWidth(out + start) > room) { /* the word goes to the next line */
            out[mark] = '\n';
            start = mark + 1;
            lines++;
        }
        at = end;
        while (say[at] == ' ') {
            at++;
        }
    }
    out[n] = 0;
    return out;
}

/* Captions use the same proportional font pipeline as the menu labels. Their
 * original message record remains attached for screen readers. */
static s32 Tb_HelpWrap(char *text,char lines[3][128],f32 scale,f32 width){
    s32 at=0,row=0,used=0;char trial[128];
    memset(lines,0,3*128);
    while(text[at]){
        s32 end=at,k,n=used;
        while(text[at]==' ')++at;if(!text[at])break;end=at;
        while(text[end]&&text[end]!=' ')++end;
        if(end-at+used+(used!=0)>=128){
            if(!used||++row>=3)return 4;used=0;continue;
        }
        for(k=0;k<used;++k)trial[k]=lines[row][k];trial[used]=0;
        if(n&&n<127)trial[n++]=' ';
        for(k=at;k<end&&n<127;++k)trial[n++]=text[k];trial[n]=0;
        if(used&&Ps_MsgWidthLiteral(trial,scale)>width){
            if(++row>=3)return 4;used=0;continue;
        }
        for(k=0;k<=n;++k)lines[row][k]=trial[k];used=n;at=end;
    }
    return row+1;
}
static void Tb_DrawHelpCaption(void){
    if(sTb->mode==TB_DIOS_TUBE&&sDiosTubeRow>=0&&sDiosTubeRow<sDiosTubeCatalog.count){
        Bt4DiosEntry *fight=&sDiosTubeCatalog.entries[sDiosTubeRow];
        Ps_Align(1);
        Ps_Text(256,343,"Disfrut\xC3\xA1 del combate",.75f,215,2);
        Ps_TextRaw(147,366,fight->players[0][0]?fight->players[0]:"Jugador 1",1.12f,160,1);
        Ps_Text(256,368,"VS",.86f,35,2);
        Ps_TextRaw(365,366,fight->players[1][0]?fight->players[1]:"Jugador 2",1.12f,160,3);
        Ps_Align(0);
        return;
    }
    static char previous[TB_BOX_LINE],lines[3][128];
    static unsigned generation;
    static s32 count;
    static f32 scale,lastWidth;
    char *text=(char *)PortOnline_Text(Tb_Help());static char translated[TB_BOX_LINE];
    extern int Port_TrLine(const char *,char *,int);
    if(Port_TrLine(text,translated,sizeof(translated)))text=translated;
    f32 width=(512.0f-2.0f*Ps_Left())*.72f;
    unsigned current=PortTbo_TextGeneration();s32 i,same=1;
    for(i=0;text[i]||previous[i];++i)if(text[i]!=previous[i]){same=0;break;}
    if(!same||current!=generation||width!=lastWidth||!count){
        for(i=0;text[i]&&i<TB_BOX_LINE-1;++i)previous[i]=text[i];previous[i]=0;
        generation=current;lastWidth=width;
        for(scale=1.08f;scale>.80f;scale-=.04f){count=Tb_HelpWrap(text,lines,scale,width);if(count<=3)break;}
        if(count>3)count=3;
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TBO_TEXT_CAPTURE"))
            fprintf(stderr,"tag typography caption: lines=%d scale=%.2f width=%.1f\n",count,scale,width);
    }
    for(i=0;i<count;++i)Ps_MsgLiteral(Ps_Left()+34.0f,344.0f+i*22.0f,lines[i],scale,0x80);
}

/* What a page draws comes in from the left as it opens, as the hub's bars do (the hub moves its own: Tb_DrawHub);
   the title, the player card and the box stay where they are. The name's keypad comes in over the profile, which
   stays (on: 2 for the keypad). */
static void Tb_PageIn(s32 on) {
    s32 page = on == 2 || (on == 1 && sTb->mode != TB_HUB && sTb->mode != TB_BLOCK && sTb->mode != TB_NAME);

    Ps_SetShift(page&&!sTagHomeEntry ? (1.0f - Tb_In(0)) * -160.0f : 0.0f);
}

static s32 Tb_DiosTubeIsPreview(void) {
    return getenv("BT4_RENDER_TEST") && getenv("BT4_DIOS_TUBE_PREVIEW");
}

static void Tb_DrawDiosTube(void) {
    const int sample=Tb_DiosTubeIsPreview();
    const s32 total=sample?10:sDiosTubeCatalog.count;
    if(total){
        Ps_Prompt(3,"Elegir combate");
        Ps_Prompt(1,"Me gusta");
        if(!sample)Ps_Prompt(0,sDiosTubeFetching?"Abriendo...":"Ver combate");
    }
    Ps_Prompt(2,"Volver");
    Ps_Sprite(TBO_DIOS_STUDIO,Ps_Left(),60,512-Ps_Left(),324,0,0,1,1,PS_PLAIN,0x80);
    Ps_Text(26,67,"Combates destacados",.88f,252,0);
    if(!total){
        const char *message=sDiosTubeCatalog.state<0?"El servidor de prueba no responde."
            : sDiosTubeCatalog.state==0?"Consultando el catalogo...":"Aun no hay repeticiones disponibles.";
        if(sDiosTubeCatalog.state<0)Ps_Prompt(0,"Reintentar");
        Ps_Text(26,132,message,.77f,460,0);
        return;
    }
    if(getenv("BT4_DIOS_TUBE_VIDEO")){
        sDiosTubeRow=(sTb->frames/55)%10;
        if(sTb->frames>290)sDiosTubeLikes|=1u<<5;
    }
    if (sample) Ps_Text(334,70,"Demostraci\xC3\xB3n",.59f,150,2);
    else if (Port_ReplayVideoAvailable()) Ps_Text(332,70,"R2 / RT  Guardar MP4",.59f,150,2);
    const s32 first=sDiosTubeRow<5?0:5;
    s32 playableClip[BT4_DIOS_LIMIT]={0};
    if(!sample&&!sTb->leaving)for(s32 i=0;i<BT4_DIOS_LIMIT;++i)
        playableClip[i]=Port_DiosPreviewSlot(i,i<total&&sDiosTubeCatalog.entries[i].hasPreview?sDiosTubeCatalog.entries[i].id:NULL);
    for(s32 slot=0;slot<5;++slot){
        const s32 i=first+slot, selected=i==sDiosTubeRow;
        if(i>=total)break;
        const s32 frame=(sTb->frames/5+i*7)%24;
        const s32 bezel=selected?3:i%3;
        const f32 x=26+156*(slot%3)+((slot>=3)?78:0);
        const f32 y=89+112*(slot/3);
        char count[64];
        if(selected){
            const u32 gold=Ps_Rgba(255,203,80,0x80),edge=Ps_Rgba(208,116,32,0x80);
            Ps_Rect(x-4,y-3,x+153,y+110,gold,edge);
            Ps_Rect(x-1,y,x+150,y+107,Ps_Rgba(24,21,31,0x80),Ps_Rgba(33,24,36,0x80));
        }
        if(sample)Ps_Sprite(TBO_DIOS_CLIPS,x+8,y+7,x+122,y+78,i*.1f,frame/24.0f,(i+1)*.1f,(frame+1)/24.0f,PS_PLAIN,0x80);
        else if(playableClip[i]>0)Ps_Sprite(TBO_DIOS_GIF+i,x+8,y+7,x+122,y+78,0,0,1,1,PS_PLAIN,0x80);
        else Ps_Rect(x+8,y+7,x+122,y+78,Ps_Rgba(14,19,33,0x80),Ps_Rgba(28,36,52,0x80));
        Ps_Sprite(TBO_DIOS_CRT,x,y,x+149,y+91,bezel*.25f,0,(bezel+1)*.25f,1,PS_PLAIN,0x80);
        if(!sample&&playableClip[i]<=0){
            char *status=sDiosTubeCatalog.entries[i].hasPreview&&playableClip[i]==0?"Cargando vista previa":"Sin vista previa";
            Ps_Align(1);
            Ps_Text(x+65,y+36,status,.59f,100,4);
            Ps_Align(0);
        }
        const s32 liked=sample?(sDiosTubeLikes>>i)&1:sDiosTubeCatalog.entries[i].liked;
        Ps_Sprite(TBO_DIOS_BADGES,x+8,y+87,x+140,y+108,0,.5f,1,1,PS_PLAIN,0x80);
        Ps_Sprite(TBO_DIOS_BADGES,x+23,y+90,x+38,y+104,liked/3.0f,0,(liked+1)/3.0f,.5f,PS_PLAIN,0x80);
        Ps_Sprite(TBO_DIOS_BADGES,x+79,y+90,x+94,y+104,2/3.0f,0,1,.5f,PS_PLAIN,0x80);
        snprintf(count,sizeof(count),"%d",sample?48-3*i+liked:sDiosTubeCatalog.entries[i].likes);
        Ps_Text(x+42,y+90,count,.63f,37,selected);
        snprintf(count,sizeof(count),"%d",sample?352-17*i:sDiosTubeCatalog.entries[i].views);
        Ps_Text(x+98,y+90,count,.63f,34,selected);
    }
}

static void Tb_Draw(void) {
    Tb_PageIn(1);
    if(sTagHomeEntry&&sTb->mode!=TB_TAG&&sTb->mode!=TB_TAG_OPTIONS&&sTb->mode!=TB_TAG_HEALTH&&sTb->mode!=TB_TAG_RECOVERY&&sTb->mode!=TB_TAG_FUSION&&sTb->mode!=TB_TAG_BATTLE_RULES&&sTb->mode!=TB_TAG_SHARED){
        u32 shade=Ps_Rgba(9,15,24,0x58);
        Ps_Rect(Ps_Left(),66,512-Ps_Left(),326,shade,shade);
    }
    switch (sTb->mode) {
    case TB_HUB:
        Tb_DrawHub();
        break;
    case TB_ONLINE_RULES:
    case TB_BANNED:
        Ps_Panel(TBO_KIT_WINDOW,14.0f,62.0f,488.0f,319.0f,0x80);
        if(sTb->mode==TB_BANNED)
            Ps_Pill(TBO_KIT_SEL,24.0f,255.0f+27*sBanAction,467.0f,280.0f+27*sBanAction,0x80);
        break;
    case TB_RANKED:
        Tb_DrawRanked();
        break;
    case TB_DIOS_TUBE:
        Tb_DrawDiosTube();
        break;
    case TB_TRAINING:
        Tb_TagOptionsPlate(sPracticeRow,PRACTICE_ROWS);break;
    case TB_TUTORIAL:
        Tb_TagOptionsPlate(sTutorialRow,TUTORIAL_ROWS);break;
    case TB_ROOM_PRIVACY:
        Tb_TagOptionsPlate(sPrivacyRow,2);break;
    case TB_ROOM_MENU:
        Tb_TagOptionsPlate(sRoomMenuRow,2);break;
    case TB_OPEN_ROOMS: {
        s32 rows=sRooms.count-sDirectoryTop;
        if(rows>DIRECTORY_ROWS)rows=DIRECTORY_ROWS;
        Tb_TagOptionsPlate(rows?sDirectoryRow-sDirectoryTop:-1,rows?rows:1);
        break;
    }
    case TB_TAG:
        Tb_DrawTag(); break;
    case TB_TAG_SHARED:Tb_TagOptionsPlate(sTagSharedCur,7);break;
    case TB_TAG_OPTIONS:
        Tb_TagOptionsPlate(sTagSettingsRow,Tb_TagCameraRows());break;
    case TB_TAG_HEALTH:
        Tb_TagOptionsPlate(sTagHealthRow,sTagFighterPage?TAG_COMBAT_ROWS:TAG_HP_ROWS); break;
    case TB_TAG_FUSION:
        Tb_TagOptionsPlate(sTagFusionRow-Tb_TagFusionFirst(),F35_VISIBLE);break;
    case TB_TAG_RECOVERY:
        Tb_TagOptionsPlate(sTagRecoveryRow-Tb_TagRecoveryFirst(),TAG_REC_VISIBLE);break;
    case TB_TAG_BATTLE_RULES:
        Tb_TagOptionsPlate(sTagBattleRuleRow, Tb_TagBattleRuleCount()); break;
    case TB_TAG_ROOM:
        Tb_DrawTagRoom(); break;
    case TB_CREATE:
        Tb_DrawCreate();
        break;
    case TB_JOIN:
        Tb_DrawJoin();
        break;
    case TB_ADDR:
        Tb_DrawAddr();
        break;
    case TB_WAIT:
        Tb_DrawWait();
        break;
    case TB_QUICK:
        Tb_DrawQuick();
        break;
    case TB_SPAR:
        Tb_DrawSpar();
        break;
    case TB_BLOCK:
        break; /* (drawn last, over the rest) */
    case TB_LOBBY:
        Tb_DrawLobby();
        break;
    case TB_BRACKET:
        Tb_DrawBracket();
        break;
    default:
        Tb_DrawProfile();
        break;
    }
    Tb_PageIn(0);
    {   /* the game's box with the hosts' line (the buttons under it: Tb_DrawText); in a lobby what happened last */
        u16 *box = NULL;

        if (sTb->mode == TB_LOBBY && !sTb->lbChat && sTb->say <= 0) {
            box = Tb_LobbyBox();
        }
        if (box == NULL) { /* (not `?:`: the 32-bit pointers) */
            box = Tb_BoxLine();
        }
        MsgWin_PortDrawStringHd(box);
    }
    Tb_DrawHelpCaption();
    if (sTb->mode == TB_BLOCK) {
        Tb_DrawBlock();
    }
}

static void Tb_DrawPracticeText(s32 tutorial) {
    s32 i, rows=tutorial?TUTORIAL_ROWS:PRACTICE_ROWS;
    s32 selected=tutorial?sTutorialRow:sPracticeRow;
    char **labels=tutorial?sTutorialActions:sPracticeActions;
    for(i=0;i<rows;++i)Tb_TagOptionText(i,i==selected,labels[i],"");
}

static void Tb_DrawDirectoryText(void) {
    s32 i;
    if(!sRooms.count){
        char *status=sRooms.state==0?"Looking for open rooms...":sRooms.state<0?
            "Room list unavailable":"No open rooms right now";
        Tb_TagOptionText(0,0,status,"");
        return;
    }
    for(i=0;i<DIRECTORY_ROWS && i+sDirectoryTop<sRooms.count;++i){
        Bt4PublicRoom *room=&sRooms.rooms[i+sDirectoryTop];
        char detail[64];
        snprintf(detail,sizeof(detail),"%s  %d/%d",PortOnline_Text(sRoomKinds[room->kind]),room->occupancy,room->capacity);
        PortOnline_Raw(1);
        Tb_TagOptionText(i,i+sDirectoryTop==sDirectoryRow,room->name,detail);
        PortOnline_Raw(0);
    }
}

static void Tb_DrawText(void) {
    char **title = sTbTitle;
    const char *heading=title[sTb->mode];
    if(sTb->mode==TB_WAIT&&!sTb->found&&sTb->host!=2)heading=sTb->host?"Room Open":"Joining Room";
    if(sTb->mode==TB_TAG_ROOM&&sTb->tagQuick&&Port_TagPhase()<2)heading="Quick Match";

    /* its capitals centred on the crest beside it (y 32); up to the player card */
    if(sTagHomeEntry){
        f32 x=Ps_Left();
        if(sTb->mode==TB_TAG)heading=Tb_TagOffline()?"Local Battle":"Online Battles";
        else if(sTb->mode==TB_TAG_OPTIONS)heading="Options";
        else if(sTb->mode==TB_JOIN)heading="Join Room";
        else if(sTb->mode==TB_TAG_ROOM&&!(sTb->tagQuick&&Port_TagPhase()<2))heading="Lobby";
        Ps_Sprite(TBO_TAG_LOGO,x+4,4,x+189,76,0,0,1,1,PS_PLAIN,0x80);
        Ps_Text(x+196,Ps_TextTop(36,.79f),(char*)heading,.79f,180,0);

    }else{
        Ps_Heading(Tb_TitleLeft() + 44.0f, Ps_TextTop(32.0f, 1.3f), (char *)PortOnline_Text((sTb->mode==TB_JOIN&&sTb->tagJoin)?"Join Room":heading), 1.3f, 248.0f, 0x80);
    }
    Tb_PageIn(1);
    switch (sTb->mode) {
    case TB_HUB:
        Tb_DrawHubText();
        break;
    case TB_ONLINE_RULES:
    case TB_BANNED:
        Tb_DrawOnlinePolicyText();
        break;
    case TB_RANKED:
        Tb_DrawRankedText();
        break;
    case TB_DIOS_TUBE:
        break;
    case TB_TRAINING:
    case TB_TUTORIAL:
        Tb_DrawPracticeText(sTb->mode==TB_TUTORIAL);
        break;
    case TB_ROOM_PRIVACY:
        Tb_TagOptionText(0,sPrivacyRow==0,sPrivacyActions[0],"");
        Tb_TagOptionText(1,sPrivacyRow==1,sPrivacyActions[1],"");
        break;
    case TB_ROOM_MENU:
        Tb_TagOptionText(0,sRoomMenuRow==0,sRoomMenuActions[0],"");
        Tb_TagOptionText(1,sRoomMenuRow==1,sRoomMenuActions[1],"");
        break;
    case TB_OPEN_ROOMS:
        Tb_DrawDirectoryText();break;
    case TB_TAG:
        Tb_DrawTagText(); break;
    case TB_TAG_SHARED:Tb_DrawTagSharedText();break;
    case TB_TAG_OPTIONS:
        Tb_DrawTagSettingsText();break;
    case TB_TAG_HEALTH:
        Tb_DrawTagHealthText(); break;
    case TB_TAG_FUSION:
        Tb_DrawTagFusionText();break;
    case TB_TAG_RECOVERY:
        Tb_DrawTagRecoveryText();break;
    case TB_TAG_BATTLE_RULES:
        Tb_DrawTagBattleRulesText(); break;
    case TB_TAG_ROOM:
        Tb_DrawTagRoomText(); break;
    case TB_CREATE:
        Tb_DrawCreateText();
        break;
    case TB_JOIN:
        Tb_DrawJoinText();
        break;
    case TB_ADDR:
        Tb_DrawAddrText();
        break;
    case TB_WAIT:
        Tb_DrawWaitText();
        break;
    case TB_QUICK:
        Tb_DrawQuickText();
        break;
    case TB_SPAR:
        Tb_DrawSparText();
        break;
    case TB_BLOCK:
        break;
    case TB_LOBBY:
        Tb_DrawLobbyText();
        break;
    case TB_BRACKET:
        Tb_DrawBracketText();
        break;
    default:
        Tb_DrawProfileText();
        break;
    }
    Tb_PageIn(0);
    if (sTb->mode == TB_LOBBY) {
        Tb_DrawLobbyWin();
    }
    /* (no status and no title under it: "ONLINE" was not whether the game is connected, and the title is the
       screen's heading) */
    if(!sTagHomeEntry){
        const s32 full=sTb->mode==TB_PROFILE||sTb->mode==TB_NAME;
        const f32 right=sTb->mode==TB_HUB?Tb_MostWantedLeft()+TB_MOST_WANTED_WIDTH:
                        full?512.0f-Ps_Left()-16.0f:504.0f+Tb_TagCardShift();
        const f32 width=full?196.0f:204.0f;
        Port_UiProfileHeader(Port_NetNameGet(),(s32)Ps_X(right-width),(s32)Ps_Y(full?14.0f:10.0f),
                            (s32)Ps_X(right),(s32)Ps_Y(full?79.0f:44.0f),0);
    }else{
        Port_UiProfileHeader(NULL,0,0,0,0,0);
    }
    if (sTb->mode == TB_BLOCK) {
        Tb_DrawBlockText();
    }
    if (sTb->mode == TB_NAME) {
        Tb_PageIn(2);
        Tb_DrawName();
        Tb_PageIn(0);
    }
    if (sTb->note > 0) {
        s32 a = sTb->note > 16 ? 0x80 : sTb->note * 8;

        Ps_Align(1);
        Ps_TextEx(256.0f, 330.0f, (char *)PortOnline_Text(sTb->noteLine), 0.52f, 480.0f, Ps_Rgba(0xFF, 0xF8, 0xB0, a), Ps_Rgba(0xFF, 0xC8, 0x30, a), Ps_Rgba(0x5C, 0x24, 0x08, a));
        Ps_Align(0);
    }
}

/* ----------------------------------------------------------------------------------------------- the frame loop */
/* From the main menu's item until triangle on the hub. Returns 1 when it was left for "Train While Waiting" (the
   search is still on; Duel_Main goes on to the Ultimate Training menu), 0 back to the main menu. */
/* The Duel menu's screen unpacked (the windows' data), while the screens run. */
static void *sTbWinRes;

static void Tb_WinInit(void) {
    void *icons;

    sTbWinRes = Sprite_Unpack(MPACK_AT(gMenuArc5, 1), NULL, NULL); /* (Duel_Main: DuelMenu_Run(1)) */
    icons = MPACK_AT(sTbWinRes, 24);
    Res_RelocateOffsets(&icons, icons, icons);
    IconWin_Init(MPACK_AT(sTbWinRes, 23), icons);
    IconWin_PortHideWords(); /* "Versus Menu" and its emblem: the screens' own title is written there */
    IconWin_Open();
    MsgWin_Init(MPACK_AT(sTbWinRes, 22), MPACK_AT(sTbWinRes, 21), 1, 0);
    MsgWin_SetText(NULL); /* the box only: the hosts' lines are the screens' own (Tb_BoxLine) */
    MsgWin_PortSameTop();
    MsgWin_Open();
}

static void Tb_WinTerm(void) {
    if (sTbWinRes == NULL) {
        return;
    }
    MsgWin_Term();
    IconWin_Term();
    Heap_Free(sTbWinRes);
    sTbWinRes = NULL;
}

static void Tb_DrawCommunityButton(s32 live) {
    const char *original = "Join our Discord Server!";
    char label[96];
    extern int Port_TrLine(const char *original, char *out, int size);
    extern int PortInput_XboxGlyphs(int player);
    const char *shortcut = PortInput_XboxGlyphs(0) ? "VIEW" : "SELECT";
    if (!Port_TrLine(original, label, sizeof(label)))
        Ps_Copy(label, PortOnline_Text(original), sizeof(label));

    const f32 textWidth = Ps_MsgWidthLiteral(label, 1.0f);
    const f32 scale = textWidth * 0.90f > 140.0f ? 140.0f / textWidth : 0.90f;
    const f32 right = 512.0f - Ps_Left() - 12.0f;
    const f32 shortcutScale = 0.55f;
    const f32 shortcutTextWidth = Ps_MsgWidthLiteral(shortcut, 1.0f) * shortcutScale;
    const f32 shortcutLeft = right - shortcutTextWidth - 12.0f;
    const f32 left = shortcutLeft - (textWidth * scale + 33.0f);
    const f32 top = 413.0f, bottom = 437.0f, center = (top + bottom) * 0.5f;
    const f32 emblemX = left + 11.0f, labelX = left + 25.0f;
    const f32 underlineEnd = labelX + textWidth * scale;
    const u32 gold = Ps_Rgba(0xFF, 0xC4, 0x68, 0x5A), clearGold = Ps_Rgba(0xFF, 0xC4, 0x68, 0);

    Ps_Disc(emblemX, center + 1.0f, 11.0f, Ps_Rgba(0x2F, 0x21, 0x12, 0x70), Ps_Rgba(0x2F, 0x21, 0x12, 0));
    Ps_Disc(emblemX, center, 10.0f, Ps_Rgba(0xFF, 0xDB, 0x83, 0x80), Ps_Rgba(0x9D, 0x47, 0x12, 0x80));
    Ps_Disc(emblemX - 1.7f, center - 2.9f, 6.1f, Ps_Rgba(0xFF, 0xEB, 0xAD, 0x74), Ps_Rgba(0xFF, 0xBC, 0x41, 0));
    Ps_Icon(TBO_DISCORD, emblemX, center, 14.5f, 0x80);
    Ps_MsgLiteral(labelX, center - (PS_MSG_BASE - PS_MSG_CAP * 0.5f) * scale, label, scale, 0x80);
    Ps_Quad(labelX, center + 8.5f, underlineEnd, center + 8.5f,
            underlineEnd, center + 9.1f, labelX, center + 9.1f, gold, clearGold, clearGold, gold);
    Ps_Pill(TBO_KIT_STEEL, shortcutLeft, center - 6.0f, right, center + 6.0f, 0x75);
    Ps_MsgLiteral(shortcutLeft + 6.0f, center - (PS_MSG_BASE - PS_MSG_CAP * 0.5f) * shortcutScale,
                  shortcut, shortcutScale, 0x80);
    Ps_PromptsDrawAt(left - 9.0f);
    PortTbo_CommunityBounds(live && !sTb->leaving, Ps_X(left), Ps_Y(top), Ps_X(right), Ps_Y(bottom));
}

s32 PortTbo_Run(void) {
    const s32 communityTest = getenv("BT4_RENDER_TEST") && getenv("BT4_TBO_COMMUNITY_INPUT_TEST");
    s32 train,diosSmokeFrames=0;
    static s32 returnTestRuns;
    s32 returnedTest=getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_RETURN_TEST")&&returnTestRuns++;
    const s32 fromDiosViewer=Port_DiosViewerActive();
    if(fromDiosViewer)Port_DiosViewerEnd();

    sTb = Heap_Alloc(sizeof(TboScreen), 0x20, 0, 2);
    memset(sTb, 0, sizeof(TboScreen));
    sTb->tagMoving=-1;
    sTb->hubCur = HUB_CREATE;
    sTb->hubY = Tb_HubRowY(HUB_CREATE);
    Tb_LoadChoices();
    if(sTagHomeEntry)sTb->time=Tb_TagSetting("tag_team_time",sTb->time,0,4);
    sTb->tagDelay=0;sTb->tagPreset=(sTb->tagLeft==2&&sTb->tagRight==2)?0:(sTb->tagLeft==5&&sTb->tagRight==5)?1:3;
    if(sTagHomeEntry) {
        extern void Port_TagMenuMovieBegin(void);
        Port_TagMenuMovieBegin();
        sTb->hubCur=HUB_TAG;sTb->hubY=Tb_HubRowY(HUB_TAG);
        sTb->tagRules[0].left=Tb_TagSetting("tag_off_left",2,1,5);
        sTb->tagRules[0].right=Tb_TagSetting("tag_off_right",2,1,5);
        sTb->tagRules[0].time=Tb_TagSetting("tag_off_time",3,0,4);
        sTb->tagRules[0].difficulty=Tb_TagSetting("tag_off_cpu",2,0,4);
        sTagOfflinePresets=Port_Setting("tag_off_custom",1)!=0;
        sTagOfflineBeans=Tb_TagSetting("tag_off_senzu",0,0,5);
        Tb_TagHealthSettings(0);
        Tb_TagSection(sTagHomeEntry);
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_FFA_TEST")){sTb->tagFreeForAll=1;sTb->tagPreset=2;sTb->tagSetup=1;sTb->tagLeft=sTb->tagRight=3;}
    if (getenv("BT4_TAG_PREVIEW") != NULL) { sTb->hubCur = HUB_TAG; sTb->hubY = Tb_HubRowY(HUB_TAG); }
    if (!Tb_TagPrivate()&&Port_TagCapacity() > 0) Tb_SetMode(TB_TAG_ROOM);
    if(fromDiosViewer){
        sTb->hubCur=HUB_DIOS_TUBE;sTb->hubY=Tb_HubRowY(HUB_DIOS_TUBE);
        sDiosTubeFetching=0;Tb_SetMode(TB_DIOS_TUBE);
        Port_DiosTubeCatalog(&sDiosTubeCatalog,1);
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_DIOS_TUBE_CONTROL_TEST"))
            fprintf(stderr,"Dios Tube test: returned to catalogue\n");
    }
    if(!Tb_TagPrivate()){
        Port_NetNameGet();
        if (!sTagHomeEntry && !fromDiosViewer && !Port_LobbyWantsScreen() && !Port_LobbyInBackground() &&
            (getenv("BT4_RENDER_TEST") == NULL || getenv("BT4_TBO_LOGIN_PREVIEW"))) {
            Tb_OpenLogin(TB_HUB);
        } else if (!sTagHomeEntry && !getenv("BT4_RENDER_TEST")) Port_OnlineNicknameBegin();
    }
    gPortTboSpar = 0;
    if (!sTagHomeEntry&&Port_LobbyWantsScreen()) { /* in a lobby (joined from Dragon Net Battle, or the screens left meanwhile): its page */
        Port_LobbyView(&sTbLv);
        Tb_LobbyOpen();
    } else if (!sTagHomeEntry&&Port_LobbyInBackground()) { /* back with a room open (from the main menu after training): its search again */
        Port_LobbyBackground(0);
        sTb->host = sTbBgKind;
        sTb->queue = sTbBgQueue;
        Ps_Copy(sTb->code, sTbBgCode, CODE_LEN + 1);
        sTb->waitBack = TB_HUB;
        Tb_SetMode(TB_WAIT);
    }
    Tb_EscQuit(0);
    Tb_WinInit();
    if(!sTagHomeEntry&&gMenuArc5){
        extern void Port_CacheFighterNames(void *,void *);
        void *roster=Sprite_Unpack(MPACK_AT(gMenuArc5,2),NULL,NULL);
        if(roster){
            Port_CacheFighterNames(MPACK_AT(roster,43),MPACK_AT(roster,44));
            Tb_RankedLoadRoster(MPACK_AT(roster,42));
            Heap_Free(roster);
            if(getenv("BT4_RENDER_TEST")&&getenv("BT4_PROFILE_ROSTER_AUDIT")){
                extern int Port_CachedFighterName(int,char *,int);
                char name[80];
                for(s32 id=0;id<256;++id)
                    if(Port_CachedFighterName(id,name,sizeof(name)))fprintf(stderr,"profile roster %03d %s\n",id,name);
            }
        }
    }
    if (getenv("BT4_RENDER_TBO") != NULL) {
        const char *which = getenv("BT4_RENDER_TBO");
        if(!strcmp(which,"tag-quick-wait")&&getenv("BT4_RENDER_TEST")){sTb->tagQuick=4;Tb_SetMode(TB_TAG_ROOM);}
        else if (!strcmp(which,"dios-tube") && getenv("BT4_RENDER_TEST")) {
            sDiosTubeRow=0;
            Tb_SetMode(TB_DIOS_TUBE);
        }
        else if (!strncmp(which,"ranked",6) && getenv("BT4_RENDER_TEST")) {
            sTb->rankedCur=0;
            sTb->rankedPage=!strcmp(which,"ranked-top")?1:!strcmp(which,"ranked-rules")?2:
                !strcmp(which,"ranked-pick") && sRankedRosterCount ? 3 : 0;
            if (sTb->rankedPage==3) {
                sRankedPick=0;
                sRankedQueueFighter=sRankedRoster[0];
            }
            Tb_SetMode(TB_RANKED);
        }
        else if (which[0] == 't') Tb_SetMode(TB_TAG);
        else if (which[0] == 'c' && getenv("BT4_RENDER_TEST")) Tb_SetMode(TB_CREATE);
        else if (which[0] == 'j' && getenv("BT4_RENDER_TEST")) {sTb->tagJoin=1;Tb_SetMode(TB_JOIN);}
        else if (which[0] == 'p' && getenv("BT4_RENDER_TEST")) Tb_SetMode(TB_PROFILE);
        else if (which[0] == 'n' && getenv("BT4_RENDER_TEST")) Tb_SetMode(TB_NAME);
        else if (which[0] == 'q' && getenv("BT4_RENDER_TEST")) Tb_SetMode(TB_QUICK);
        else if (!strcmp(which,"most-wanted")&&getenv("BT4_RENDER_TEST")) {sTb->hubCur=HUB_RANKED;sTb->hubY=Tb_HubRowY(HUB_RANKED);}
        else if (which[0] == 'h') { sTb->hubCur = HUB_TAG; sTb->hubY = Tb_HubRowY(HUB_TAG); }
        else { sTb->host = 1; Tb_SetMode(TB_WAIT); }
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_UI_TEST_CODE")&&sTb->mode==TB_JOIN) {
        if(getenv("BT4_UI_TEST_JOIN_NORMAL"))sTb->tagJoin=0;
        const char *code=getenv("BT4_UI_TEST_CODE");s32 i;
        for(i=0;code[i]&&i<CODE_LEN;++i)sTb->code[i]=code[i];
        sTb->code[i]=0;sTb->codeLen=i;
    }
    /* Isolated room-profile fixture: ordinary Tag startup does not consume
     * the general-versus BT3_NET_NAME restart option. Use the real profile setter. */
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_TEST_NAME"))Port_NetNameSet(getenv("BT4_TAG_TEST_NAME"));
    if (!returnedTest && getenv("BT4_TAG_CREATE_TEST") && !getenv("BT4_TAG_VIDEO_TEST")) {
        sTb->tagCPU=1; sTb->tagCur=6;sTb->tagSetup=1;
        sTb->tagSize=getenv("BT4_TAG_TEST_SIZE")?atoi(getenv("BT4_TAG_TEST_SIZE")):5;
        sTb->tagLeft=getenv("BT4_TAG_TEST_LEFT")?atoi(getenv("BT4_TAG_TEST_LEFT")):sTb->tagSize;
        sTb->tagRight=getenv("BT4_TAG_TEST_RIGHT")?atoi(getenv("BT4_TAG_TEST_RIGHT")):sTb->tagSize;
        sTb->tagDifficulty=getenv("BT4_TAG_TEST_DIFFICULTY")?atoi(getenv("BT4_TAG_TEST_DIFFICULTY")):2;
        Tb_SetMode(TB_TAG);
    }
    if (getenv("BT4_TAG_DRAFT_TEST") != NULL && !getenv("BT4_NATIVE_TAG_OFFLINE_TEST") && !getenv("BT4_TAG_CREATE_TEST") && !getenv("BT4_TAG_VIDEO_TEST") && !getenv("BT4_TAG_JOIN_UI_TEST")) {
        Port_TagCPUOptions(getenv("BT4_TAG_CPU_TEST") != NULL, getenv("BT4_TAG_TEST_DIFFICULTY")?atoi(getenv("BT4_TAG_TEST_DIFFICULTY")):2);
        if (Port_TagConnect(getenv("BT4_TAG_SERVER"))) {
            const char *size = getenv("BT4_TAG_TEST_SIZE");
            const char *join = getenv("BT4_TAG_DRAFT_JOIN");
            Port_TagCPUOptions(getenv("BT4_TAG_CPU_TEST") != NULL, getenv("BT4_TAG_TEST_DIFFICULTY")?atoi(getenv("BT4_TAG_TEST_DIFFICULTY")):2);
            if (join) Port_TagJoin(join, Port_NetNameGet(), 0x123456789ABCDEF0ULL);
            else Port_TagOpen(size ? atoi(size) : 2, 4, 2, Port_NetNameGet(), 0x123456789ABCDEF0ULL);
            Tb_SetMode(TB_TAG_ROOM);
        }
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_VIDEO_TEST")){
        sTb->hubCur=HUB_TAG;sTb->hubY=Tb_HubRowY(HUB_TAG);sTb->tagLeft=sTb->tagRight=2;sTb->tagCPU=1;sTb->tagDifficulty=3;sTb->tagCur=6;
        if(getenv("BT4_TAG_LONG_VIDEO")){sTb->tagLeft=getenv("BT4_TAG_TEST_LEFT")?atoi(getenv("BT4_TAG_TEST_LEFT")):5;sTb->tagRight=getenv("BT4_TAG_TEST_RIGHT")?atoi(getenv("BT4_TAG_TEST_RIGHT")):5;sTb->tagAttacks=1;}
    }
    if(!returnedTest&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_JOIN_UI_TEST")){sTb->tagJoin=1;sTb->tagSetup=1;sTb->tagCur=7;Tb_SetMode(TB_TAG);}
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TOURNAMENT_PREVIEW")){
        extern void Port_LobbyReviewFixture(int);
        Port_LobbyReviewFixture(atoi(getenv("BT4_TOURNAMENT_PREVIEW")));Port_LobbyView(&sTbLv);Tb_BracketOpen();
        if (getenv("BT4_TOURNAMENT_BRACKET_PAGE")) sTb->brPage = atoi(getenv("BT4_TOURNAMENT_BRACKET_PAGE"));
        if (getenv("BT4_TOURNAMENT_LOBBY_FIXTURE")) {
            sTb->lbPlace = sTbLv.slots - 1;
            sTb->lbTourSeen = sTbLv.tourGen;
            sTb->lbHostPose = -1;
            Tb_SetMode(TB_LOBBY);
        }
        if(getenv("BT4_TOURNAMENT_GUEST_FIXTURE")){
            if(sTbLv.owner||!Tb_BrReadyBit()||Tb_LobbyAct(2)!=LB_ACT_READY||Tb_BracketAct(0)!=BR_ACT_READY)exit(3);
            fprintf(stderr,"tournament ready: guest action present in lobby and bracket\n");
        }
        if(getenv("BT4_TOURNAMENT_SELFTEST"))exit(0);
    }
    if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_QUICK_TEST")){
        sTb->tagCur=0;sTb->tagSetup=0;Tb_SetMode(TB_TAG);
    }
    ColorFade_StartIn(0, 0, 0, 0x14);
    while (1) {
        s32 live;

        Job_Run();
        Gfx_BeginFrame();
        Pad_Update();
        if (Tb_EscTake() && !sTb->typing) {
            gPad[0].gamePressed |= PADG_TRIANGLE;
        }
        Snd_Update();
        ColorFade_Update();
        if(!Tb_TagPrivate()&&!getenv("BT4_RENDER_TEST"))Port_OnlinePresence(1);
        live = !sTb->leaving && ColorFade_IsInDone();
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_NATIVE_TAG_OFFLINE_TEST")&&(sTb->frames==30||sTb->frames==90)){
            fprintf(stderr,"hp37 menu probe frames=%d live=%d mode=%d section=%d left=%d right=%d time=%d cpu=%d private=%d\n",sTb->frames,live,sTb->mode,sTb->tagSection,sTb->tagLeft,sTb->tagRight,sTb->time,sTb->tagDifficulty,Tb_TagPrivate());
            extern void Port_TagUiCapture(int);Port_TagUiCapture(70+sTb->frames/30);
        }

        if(sTagHomeEntry&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_MENU_CAPTURE")&&live){
            const char *action=getenv("BT4_TAG_HOME_ACTION");
            s32 section=action?atoi(action):0;
            if(sTb->frames==60){
                if(section==TAG_ONLINE||section==5||section==20)gPad[0].gamePressed=PADG_R1;
                if(section==TAG_CAMERA)gPad[0].gamePressed=PADG_L1;
                if(section==9)gPad[0].gamePressed=PADG_L1;
                if(section==TAG_SPECTATOR)gPad[0].gameRepeat=PADG_LEFT;
                if (section == 7) {
                    sTb->tagCur = TAG_OFF_HEALTH;
                    gPad[0].gamePressed = PADG_CROSS;
                }
                if(section==8){sTb->tagCur=TAG_OFF_RECOVERY;gPad[0].gamePressed=PADG_CROSS;}
                if(section==19){sTb->tagCur=TAG_OFF_BATTLE_RULES;gPad[0].gamePressed=PADG_CROSS;}
            }
            if(sTb->frames==134&&section==5&&sTb->mode==TB_TAG){
                sTb->tagCur=TAG_NET_JOIN;
                gPad[0].gamePressed=PADG_CROSS;
            }
            if(sTb->frames==70&&section==TAG_CAMERA&&sTb->mode==TB_TAG_OPTIONS&&getenv("BT4_TAG_JOINT_MENU_TEST"))
                sTagSettingsRow=TAG_OPT_JOINT;
            if(sTb->frames==70&&section==20&&sTb->mode==TB_TAG){sTb->tagCur=TAG_NET_BATTLE_RULES;gPad[0].gamePressed=PADG_CROSS;}
            if(sTb->frames==70&&section==9&&sTb->mode==TB_TAG_OPTIONS){sTagSettingsRow=TAG_OPT_FUSION;gPad[0].gamePressed=PADG_CROSS;}
            if (section == 19 && sTb->mode == TB_TAG_BATTLE_RULES) {
                if (sTb->frames == 100 || sTb->frames == 108) gPad[0].gameRepeat = PADG_DOWN;
                if (sTb->frames == 96 || sTb->frames == 104 || sTb->frames == 112)
                    gPad[0].gameRepeat = PADG_RIGHT;
                if (sTb->frames == 124) gPad[0].gamePressed = PADG_TRIANGLE;
            }
            if(sTb->frames==175&&section==5&&sTb->mode==TB_JOIN)gPad[0].gamePressed=PADG_TRIANGLE;
            if(sTb->frames==161&&section==TAG_ONLINE)sTb->tagCur=TAG_NET_CREATE;
            if(section==5&&sTb->frames==191){
                fprintf(stderr,"tag menu: join returned=%d section=%d row=%d\n",sTb->mode==TB_TAG,sTb->tagSection,sTb->tagCur);
            }
        }
        if (communityTest && live && sTb->mode == TB_HUB) {
            if (sTb->frames == 35) gPad[0].gamePressed |= PADG_SQUARE;
            if (sTb->frames == 45) gPad[0].gamePressed |= PADG_SELECT;
        }
        if(live&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TBO_TOP_INPUT_TEST")&&sTb->mode==TB_RANKED){
            if(sTb->frames==45)gPad[0].gameRepeat|=PADG_DOWN;
            if(sTb->frames==50)gPad[0].gamePressed|=PADG_CROSS;
            if(sTb->frames==100){
                fprintf(stderr,"ranked top input: page=%d\n",sTb->rankedPage);
                exit(sTb->rankedPage!=1);
            }
        }
        if(!Tb_TagPrivate()&&!getenv("BT4_RENDER_TEST")){
            if(sTb->mode!=TB_BANNED&&Bt4Signal_Ban(NULL,0)){
                if(sTb->lbChat)Tb_ChatClose();
                Port_TextMode(0);
                Port_LobbyCancel();
                Port_LobbyDo(LOBBY_LEAVE,0,0);
                Port_TagClose();
                sTb->nicknameState=BT4_NICKNAME_BANNED;
                sBanAction=0;
                Tb_SetMode(TB_BANNED);
            }
            if(!sTb->loginOpen&&(sTb->mode==TB_HUB||sTb->mode==TB_NAME||sTb->mode==TB_PROFILE||sTb->mode==TB_RANKED||
               (sTagHomeEntry&&sTb->mode==TB_TAG)))Tb_NicknameUpdate(live);
            if(!sTb->loginOpen&&(sTb->mode==TB_HUB||sTb->mode==TB_PROFILE||sTb->mode==TB_RANKED))Port_RankedRefresh(sTb->mode!=TB_RANKED||!sTb->rankedPage);
        }
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TBO_TEXT_CAPTURE")&&sTb->frames==90){
            extern void Port_TagUiCapture(int);Port_TagUiCapture(1);
            fprintf(stderr,"tag typography preview: page=%d menu-ready=1\n",sTb->mode);
        }
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_OFFLINE_TEST")&&Tb_TagOffline()&&live){
            if(getenv("BT4_TAG_SPLIT_HUD_CAPTURE"))sTagOfflineMode=4;
            gPad[0].gamePressed=PADG_START;
        }
        if (getenv("BT4_TAG_CREATE_TEST") && (sTb->mode==TB_TAG||sTb->mode==TB_ROOM_PRIVACY) && live) {
            gPad[0].gamePressed |= PADG_CROSS;
        }
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_CHAT_PREVIEW")&&sTb->mode==TB_TAG_ROOM&&live&&!sTb->tagChatTyping)
            gPad[0].gamePressed=PADG_CIRCLE;
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_LOBBY_PREVIEW")&&sTb->mode==TB_TAG_ROOM&&live&&Port_TagPhase()==1){
            static s32 previewTick;
            if(++previewTick==60){extern void Port_TagCapture(void);Port_TagCapture();
                fprintf(stderr,"tag text preview: room=1 chat=%d slots=%d\n",sTb->tagChatTyping,Port_TagSlots());}
        }
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_VIDEO_TEST")&&live){
            static s32 videoMode=-1,videoTick;
            if(videoMode!=sTb->mode){videoMode=sTb->mode;videoTick=0;fprintf(stderr,"tag video: online menu page=%d\n",videoMode);}
            ++videoTick;
            if(sTb->mode==TB_HUB&&videoTick==100)gPad[0].gamePressed=PADG_CROSS;
            if(sTb->mode==TB_TAG&&videoTick>=60&&videoTick%18==0){
                if(sTb->tagCur!=6)gPad[0].gameRepeat=PADG_DOWN;
                else if(videoTick>=216)gPad[0].gamePressed=PADG_CROSS;
            }
            if(sTb->mode==TB_TAG_ROOM&&videoTick==140)gPad[0].gamePressed=PADG_SQUARE;
        }
        if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_JOIN_UI_TEST")&&live){
            if(sTb->mode==TB_TAG)gPad[0].gamePressed=PADG_CROSS;
            else if(sTb->mode==TB_JOIN){const char *code=getenv("BT4_TAG_DRAFT_JOIN");s32 j,k;
                if(sTb->codeLen<6&&getenv("BT4_TAG_JOIN_PASTE_TEST")){
                    static s32 pasted;
                    if(!pasted){sTb->keyRow=KEY_ROWS;sTb->keyCol=3;gPad[0].gamePressed=PADG_CROSS;pasted=1;}
                }else if(sTb->codeLen<6){for(j=0;j<KEY_ROWS;++j)for(k=0;k<KEY_COLS;++k)if(code&&sTbKeys[j][k]==code[sTb->codeLen]){sTb->keyRow=j;sTb->keyCol=k;}
                    gPad[0].gamePressed=PADG_CROSS;
                }else{gPad[0].gamePressed=PADG_START;fprintf(stderr,"tag join fixture: original keypad submitted code %s\n",sTb->code);}
            }
        }
        if(sTagHomeEntry&&live&&sTb->mode==TB_TAG_HEALTH&&sTb->frames>=65&&!sTagFighterPage&&
            getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_MENU_CAPTURE")&&getenv("BT4_TAG_CAPTURE_COMBAT"))
            gPad[0].gamePressed=PADG_SQUARE;
        if (live && getenv("BT4_RENDER_TEST") && getenv("BT4_ONLINE_RULES_AUDIT")) {
            static s32 step, tick;
            if (step == 0) {
                Tb_SetMode(TB_HUB);
                sTb->hubCur = HUB_ONLINE_RULES;
                sTb->loginOpen = 0;
                gPad[0].gamePressed = PADG_CROSS;
                step = 1;
            } else if (step == 1 && sTb->mode == TB_ONLINE_RULES) {
                if (++tick % 10 == 0) gPad[0].gameRepeat = PADG_DOWN;
                if (tick == ONLINE_RULE_COUNT * 20 + 15) {
                    gPad[0].gamePressed = PADG_TRIANGLE;
                    step = 2;
                }
            } else if (step == 2 && sTb->mode == TB_HUB) {
                fprintf(stderr, "Online Rules audit: opened, paged and returned\n");
                exit(0);
            }
        }
        Ps_PromptsClear();
        Port_LobbyView(&sTbLv);
        const s32 diosSmoke=getenv("BT4_RENDER_TEST")&&getenv("BT4_DIOS_TUBE_NATIVE_SMOKE")&&sTb->mode==TB_DIOS_TUBE;
        if ((getenv("BT4_RENDER_TBO")==NULL||communityTest||diosSmoke||
             (getenv("BT4_RENDER_TEST")&&(getenv("BT4_TBO_TOP_INPUT_TEST")||getenv("BT4_TBO_LOGIN_PREVIEW"))))&&
            (!sTagHomeEntry||!Tb_TagShellUpdate(live))) switch (sTb->mode) {
        case TB_HUB:
            Tb_HubUpdate(live);
            break;
        case TB_ONLINE_RULES:
        case TB_BANNED:
            Tb_OnlinePolicyUpdate(live);
            break;
        case TB_RANKED:
            Tb_RankedUpdate(live);
            break;
        case TB_DIOS_TUBE:
            if(live){
                if(gPad[0].gamePressed & PADG_TRIANGLE){
                    Port_DiosTubeCancel();
                    Tb_SetMode(TB_HUB);
                }
                else if(Tb_DiosTubeIsPreview()){
                    Tb_DiosTubeMove(10);
                    if(gPad[0].gamePressed & PADG_SQUARE) sDiosTubeLikes^=1u<<sDiosTubeRow;
                }else{
                    if(sDiosTubeFetching){
                        const s32 state=Port_DiosTubeTake(NULL);
                        if(state!=1){
                            sDiosTubeFetching=0;
                            if(state==2){
                                Bt4DiosReplay *replay=Heap_Alloc(sizeof(*replay),0x40,0,2);
                                if(replay){
                                    const s32 loaded=Port_DiosTubeTake(replay)==2&&Bt4_DiosTubePrepareReplay(replay);
                                    if(loaded)Port_DiosViewerBegin(&replay->hud,sDiosTubeExport);
                                    Heap_Free(replay);
                                    if(loaded){
                                        if(diosSmoke)fprintf(stderr,"Dios Tube smoke: remote replay prepared and viewer launch requested\n");
                                        Port_DiosTubeViewed();
                                        sTb->train=PORT_TBO_DIOS_REPLAY;
                                        sTb->leaving=1;
                                        ColorFade_StartOut(0,0,0,20);
                                        break;
                                    }
                                }
                            }
                            if(diosSmoke)fprintf(stderr,"Dios Tube smoke: replay launch failed, state %d\n",state);
                            Tb_Note("No se pudo abrir esta repeticion.");
                        }
                    }
                    char selectedId[sizeof(sDiosTubeCatalog.entries[0].id)]={0};
                    if(sDiosTubeRow<sDiosTubeCatalog.count)
                        memcpy(selectedId,sDiosTubeCatalog.entries[sDiosTubeRow].id,sizeof(selectedId));
                    Port_DiosTubeCatalog(&sDiosTubeCatalog,0);
                    for(s32 i=0;selectedId[0]&&i<sDiosTubeCatalog.count;++i)
                        if(!strcmp(selectedId,sDiosTubeCatalog.entries[i].id)){sDiosTubeRow=i;break;}
                    if(sDiosTubeCatalog.state<0&&(gPad[0].gamePressed & PADG_CROSS))
                        Port_DiosTubeCatalog(&sDiosTubeCatalog,1);
                    if(sDiosTubeRow>=sDiosTubeCatalog.count)sDiosTubeRow=0;
                    if(sDiosTubeCatalog.count){
                        if(diosSmoke && !fromDiosViewer){
                            ++diosSmokeFrames;
                            if(diosSmokeFrames==30&&sDiosTubeCatalog.count>1&&(!getenv("BT4_DIOS_EXPECT_GIF")||getenv("BT4_DIOS_ALL_GIFS"))&&!getenv("BT4_DIOS_CAPTURE_TEST"))
                                gPad[0].gameRepeat|=PADG_RIGHT;
                            if(diosSmokeFrames==(getenv("BT4_DIOS_ALL_GIFS")?810:160))
                                gPad[0].gamePressed|=getenv("BT4_DIOS_MP4_TEST")?PADG_R2:PADG_CROSS;
                        }
                        if(!sDiosTubeFetching)Tb_DiosTubeMove(sDiosTubeCatalog.count);
                        const Bt4DiosEntry *entry=&sDiosTubeCatalog.entries[sDiosTubeRow];
                        if(gPad[0].gamePressed & PADG_SQUARE) Port_DiosTubeLike(entry->id,!entry->liked);
                        s32 exportPressed=Port_ReplayVideoAvailable()&&(gPad[0].gamePressed&PADG_R2);
                        if(!sDiosTubeFetching&&((gPad[0].gamePressed&PADG_CROSS)||exportPressed)){
                            sDiosTubeExport=exportPressed;
                            Port_DiosTubeFetch(entry->id);
                            sDiosTubeFetching=1;
                        }
                    }
                }
            }
            break;
        case TB_TRAINING:
        case TB_TUTORIAL:
            Tb_PracticeUpdate(live);break;
        case TB_ROOM_PRIVACY:
            Tb_PrivacyUpdate(live);break;
        case TB_ROOM_MENU:
            Tb_RoomMenuUpdate(live);break;
        case TB_OPEN_ROOMS:
            Tb_PublicRoomsUpdate(live);break;
        case TB_TAG:
            Tb_TagUpdate(live); break;
        case TB_TAG_SHARED:Tb_TagSharedUpdate(live);break;
        case TB_TAG_OPTIONS:
            Tb_TagSettingsUpdate(live);break;
        case TB_TAG_HEALTH:
            Tb_TagHealthUpdate(live); break;
        case TB_TAG_FUSION:
            Tb_TagFusionUpdate(live);break;
        case TB_TAG_RECOVERY:
            Tb_TagRecoveryUpdate(live);break;
        case TB_TAG_BATTLE_RULES:
            Tb_TagBattleRulesUpdate(live); break;
        case TB_TAG_ROOM:
            Tb_TagRoomUpdate(live); break;
        case TB_CREATE:
            Tb_CreateUpdate(live);
            break;
        case TB_JOIN:
            Tb_JoinUpdate(live);
            break;
        case TB_ADDR:
            Tb_AddrUpdate(live);
            break;
        case TB_WAIT:
            Tb_WaitUpdate(live);
            break;
        case TB_PROFILE:
            Tb_ProfileUpdate(live);
            break;
        case TB_NAME:
            Tb_NameUpdate(live);
            break;
        case TB_QUICK:
            Tb_QuickUpdate(live);
            break;
        case TB_SPAR:
            Tb_SparUpdate(live);
            break;
        case TB_BLOCK:
            Tb_BlockUpdate(live);
            break;
        case TB_LOBBY:
            Tb_LobbyUpdate(live);
            break;
        case TB_BRACKET:
            Tb_BracketUpdate(live);
            break;
        }
        Port_MenuPage(52); /* widescreen menus: the page stretched as before, the message window's text from its left at
                              its true shape (port/src/gs_marker.c) */
        Tb_Speak();
        Ps_PageSet();
        Tb_Backdrop();
        IconWin_Draw();
        Tb_Draw();
        Tb_DrawText();
        if (sTb->mode == TB_HUB && sTb->loginOpen) Tb_DrawLogin();
        else if (sTb->mode == TB_HUB) Tb_DrawCommunityButton(live);
        else Ps_PromptsDraw();
        if(sTagHomeEntry&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_MENU_CAPTURE")&&sTb->frames==85){
            extern void Port_TagUiCapture(s32);Port_TagUiCapture(91);
            fprintf(stderr,"tag menu: section=%d row=%d\n",sTb->tagSection,sTb->tagCur);
        }
        if(sTagHomeEntry&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_MENU_CAPTURE")&&sTb->frames==118){
            extern void Port_TagUiCapture(s32);Port_TagUiCapture(90);
        }
        if(sTagHomeEntry&&getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_MENU_CAPTURE")){
            extern void Port_TagUiCapture(s32);
            if(sTb->frames==166){
                if(sTb->mode==TB_JOIN)Port_TagUiCapture(95);
                else if(sTb->tagSection==TAG_ONLINE)Port_TagUiCapture(92);
            }
            if(sTb->frames==195&&sTb->tagSection==TAG_ONLINE)Port_TagUiCapture(96);
        }
        ColorFade_Draw();
        Port_MenuPage(0);
        File_Stub264D90();
        Gfx_EndFrame(1);
        Dma_Flush();
        sTb->frames++;
        if(returnedTest&&sTb->frames==60){extern void Port_TagUiCapture(int);Port_TagUiCapture(9);}
        if(returnedTest&&sTb->frames==65){fprintf(stderr,"tag return verified: online-hub=%d room-phase=%d\n",sTb->mode==TB_HUB,Port_TagPhase());fflush(NULL);exit(sTb->mode==TB_HUB?0:3);}
        sTb->modeT++;
        if (sTb->note > 0) {
            sTb->note--;
        }
        if (sTb->say > 0) {
            sTb->say--;
        }
        if (sTb->leaving && ColorFade_IsOutDone()) {
            break;
        }
    }
    PortTbo_CommunityBounds(0, 0, 0, 0, 0);
    sceGsSyncPath(0, 0);
    Tb_EscQuit(1);
    Port_TextMode(0);
    Tb_RankedClosePreview();
    Tb_WinTerm();
    Port_UiProfileHeader(NULL,0,0,0,0,0);
    if(!Tb_TagPrivate()&&!getenv("BT4_RENDER_TEST"))Port_OnlinePresence(0);
    if (sTb->train != 2) Port_TagClose();
    if (!sTb->train && (sTb->mode == TB_WAIT || sTb->mode == TB_SPAR)) {
        Port_LobbyCancel();
    }
    train = sTb->train;
    if (train == 2 || train == PORT_TBO_OPEN_TAG || train == PORT_TBO_NATIVE_TRAINING || train == PORT_TBO_DIOS_REPLAY) { Heap_Free(sTb); sTb = NULL; Dma_ResetBuffers(); return train; }
    if (train) {
        static u8 noItems[0x10]; /* an empty set of Z items */
        s32 me = sTb->spMe;
        s32 foe = sTb->spFoe;

        Heap_Free(sTb);
        sTb = NULL;
        Dma_ResetBuffers();
        Battle_ClearWork();
        BattleSetup_SetRule(0, 6, 8, 0, 1, TB_TOURNAMENT_STAGE, 0); /* training: no time limit, a partner who stands */
        BattleSetup_SetSide(0, 0, 0, 1, 1, 1, 0, NULL);
        BattleSetup_SetSide(1, 2, 1, 1, 1, 1, 0, NULL);
        BattleSetup_SetMember(0, 0, me, 0, 0, -1, 100.0f, noItems);
        BattleSetup_SetMember(1, 0, foe, 0, 0, -1, 100.0f, noItems);
        BattleSetup_Finish();
        gPortTboSpar = 1;
        return 1;
    }
    Heap_Free(sTb);
    sTb = NULL;
    Dma_ResetBuffers();
    return train;
}
/* The sign over the sparring fight (battle/hud_a.c, Hud_Draw, every frame): how long it has searched, what for, and
   how to go back. Nothing when the fight is not Train While Waiting's or the search is over. */
static s32 sTbSignFrames;

void PortTbo_SparSign(void) {
    static char line[64];
    s32 secs;

    if (!gPortTboSpar || !Port_LobbyInBackground()) {
        return;
    }
    sTbSignFrames++;
    secs = (sTbBgFrames + sTbSignFrames) / 60;
    Ps_PageSet();
    Ps_Panel(TBO_KIT_DIALOG, 128.0f, 66.0f, 384.0f, 124.0f, 0x70); /* (as much room under the lines as over them) */
    sprintf(line, Tb_Fmt("Searching for a rival...  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
    Ps_Msg(146.0f, 72.0f, line, 1.0f, 0x80);
    if (sTbBgKind == 2) {
        Ps_Copy(line, "Quick Match: ", 64);
        Ps_Cat(line, sTbBgQueue ? "Teams" : "One on One", 64);
    } else {
        Ps_Copy(line, "Joining lobby ", 64);
        Ps_Cat(line, sTbBgCode, 64);
    }
    Ps_Msg(146.0f, 93.0f, line, 1.0f, 0x80);
}
/* ----------------------------------------------------------------------------------------------- the spectator */
/* Watching a match (port/src/gs/net.c, "Spectators"): the line over the match, drawn over every screen of the match
   (character select, fights) from Gfx_EndFrame (sys/gfx.c). The spectator's own pause menu (START or Esc) is the
   game's animated window, as the PC's exit question (port/src/spec_menu.c); while it is up the line is not drawn. */
extern int Port_NetSpectating(void);
extern const char *Port_NetName(int player);
extern int Port_NetSpecView(void);
extern int Port_NetSpecStatus(int *out);
extern int Port_SpecLineShown(void);  /* headless.c: BT3_SPEC_LINE=0, the line left out (tests) */
extern int PortSpecMenu_Frame(int vsyncs); /* port/src/spec_menu.c: the pause menu; 1 while its window is up */

static char *sTbViewName[3] = {"PLAYER 1", "PLAYER 2", "SPLIT SCREEN"};

/* The line over the match: who plays, the view, and how to change it and open the menu; catching up, and a
   desync, when they are. At the foot of the screen, between the two gauges. */
static void Tb_SpecLine(void) {
    static char line[128];
    int st[3] = {-1, 0, 0};
    s32 known = Port_NetSpecStatus(st) != 0;
    f32 y = 382.0f;

    Ps_Panel(TBO_KIT_DIALOG, 136.0f, y, 376.0f, y + 52.0f, 0x60);
    Tb_Subst(line, 128, "Spectating %s vs %s", Port_NetName(0), Port_NetName(1), 0);
    Ps_Align(1);
    Ps_Text(256.0f, y + 4.0f, line, 0.56f, 220.0f, 1);
    if (known && st[0] >= 0) {
        sprintf(line, Tb_Fmt("CATCHING UP WITH THE MATCH... %d%%"), (int)st[0]);
        Ps_Text(256.0f, y + 26.0f, line, 0.46f, 220.0f, 5);
    } else if (known && st[2] != 0) {
        sprintf(line, Tb_Fmt("NO LONGER THE PLAYERS' FIGHT (SINCE FRAME %d)"), (int)st[2]);
        Ps_Text(256.0f, y + 26.0f, line, 0.42f, 220.0f, 4);
    } else {
        Ps_Copy(line, "VIEW: ", 128);
        Ps_Cat(line, sTbViewName[Port_NetSpecView() % 3], 128);
        Ps_Cat(line, "   R1: CHANGE   START: MENU", 128);
        Ps_Text(256.0f, y + 27.0f, line, 0.42f, 224.0f, 0);
    }
    Ps_Align(0);
}

/* Every frame of every screen (sys/gfx.c, Gfx_EndFrame): nothing of the game's touched unless this copy watches a
   match (and shows the line). */
void PortTbo_SpecDraw(s32 vsyncs) {
    if (PortSpecMenu_Frame(vsyncs) || !Port_NetSpectating() || !Port_SpecLineShown()) {
        return;
    }
    Ps_PageSet();
    Ps_SetShift(0.0f);
    Ps_Align(0);
    Tb_SpecLine();
}
#endif

#ifdef PORT
static TboScreen sHp35Context;
static s32 sHp35Open;
s32 PortHealth35_Editor(s32 mode,s32 left,s32 right,s32 action){
    TboScreen *saved=sTb; s32 done=0,entry=sTagHomeEntry;
    if(action==0){
        if(mode<0||mode>2||left<1||left>5||right<1||right>5)return 0;
        memset(&sHp35Context,0,sizeof(sHp35Context));sHp35Context.mode=TB_TAG_HEALTH;
        sHp35Context.tagLeft=left;sHp35Context.tagRight=right;
        sHp35Editor=mode;sTagHealthSlot=sTagHealthRow=sTagFighterPage=0;sTagHealthStep=3;
        sTagConfigRoom=0;sTagDetailReturn=TB_CREATE;sTb=&sHp35Context;Tb_TagHealthSettings(0);sHp35Open=1;
    }else if(sHp35Open){
        sTb=&sHp35Context;sTagHomeEntry=0;
        if(action==1){Tb_TagHealthUpdate(1);done=sTb->mode!=TB_TAG_HEALTH;if(done)sHp35Open=0;}
        if(action==2){Ps_PageSet();Ps_SetShift(0);Ps_Align(0);
            Ps_Panel(TBO_KIT_WINDOW,Ps_Left()+12,48,500-Ps_Left(),317,0x80);
            Ps_Text(Ps_Left()+32,56,"HP Editing",.7f,300,2);Tb_DrawTagHealthText();}
        if(action==3){Tb_TagHealthSettings(1);Port_SettingsWrite();sHp35Open=0;sHp35Editor=-1;}
    }
    sTb=saved;sTagHomeEntry=entry;return done;
}
#endif
