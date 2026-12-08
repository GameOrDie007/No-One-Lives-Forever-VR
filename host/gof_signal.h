/* Game Or Die Features: how a game talks to the features layer.
 *
 * The features run in a layer the OpenXR loader puts between the game and the
 * headset runtime (GameOrDieFeatures.dll).  The game carries none of its code:
 * only this block of shared memory, which the layer makes when the game's
 * OpenXR instance is created.  This layout is the whole interface.
 *
 *   name   "Local\GameOrDie.Features.<process id, decimal>": the process that
 *          made the OpenXR instance.
 *   size   sizeof(gof_signal).  Every field is 4 bytes or chars, so 32-bit and
 *          64-bit processes share it as is.
 *
 * Once, after xrCreateInstance with the layer enabled:
 *   OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, name), MapViewOfFile; check
 *   magic == GOF_SIGNAL_MAGIC and size >= the size of the struct you were built
 *   with (the block only grows at its end).  Write game, save_dir and the guns.
 *
 * The calibration room.  The player's fits come back as corrections; with no
 * layer (or before ready) every correction is "none" and the game draws and
 * shoots exactly as it does today.  Poses are OpenXR's: metres, x y z w,
 * in the grip space of the controller named.
 *
 *   each hand, drawn at:  grip(hand) * hand[hand] * <the game's own hand placement>
 *   the gun, drawn at:    grip(gun hand) * gun_fit * <the game's own gun placement>
 *   the shots leave from: grip(gun hand) * gun_fit * gun[i].muzzle
 *   the shots go along:   rot(grip(gun hand)) * rot(gun_fit) * shot_turn * gun[i].shot
 *
 * where gun[i].muzzle and gun[i].shot are the game's own, in the gun hand's grip
 * space with the gun where the game puts it by default (the right hand's; the
 * layer mirrors for the Leftorium).
 *
 * Each frame the game writes gun_in_hand and left_handed, and reads the fits
 * between two equal, even values of seq.
 *
 * The VR Options Holodeck page writes open = 1 (Setup, on the Grip station), open = 2 (the
 * Firing Range, ready to shoot), or reset = 1 (Reset the Holodeck's fit).  open = 3 (the old
 * Holsters row) opens on the Grip station too: players no longer move the holsters.  The room is one place: walking to a
 * station or the range changes room while it stays open, so read it every frame.  While room != 0 the game:
 *   - hides its menu panel and HUD, and never fires;
 *   - clears its eyes to transparent (0,0,0,0) and draws ONLY the player's hands
 *     and the gun, opaque (alpha 1): the room is drawn behind them;
 *   - while room == 2, puts gun[room_gun] in the gun hand.
 * The layer has the controllers meanwhile (the game's read idle), and until every
 * button is let go after the room closes. */
#ifndef GOF_SIGNAL_H
#define GOF_SIGNAL_H

/* Every whole number is 4 bytes on every platform: long on Windows (as it always was), int elsewhere (Android's long
 * is 8 bytes).  On Android the block is shared through xrGameOrDieShareGOD, not by name (gof_android.h). */
#ifdef _WIN32
typedef long gof_s32;
#else
typedef int gof_s32;
#endif

#define GOF_SIGNAL_NAME		"Local\\GameOrDie.Features.%lu"
#define GOF_SIGNAL_MAGIC	0x31464F47u	/* "GOF1" */
#define GOF_GUNS		48
#define GOF_CUTS		8	/* the Firing Range's cutout places */
#define GOF_MENU_PANELS		4
#define GOF_MAGS		8	/* dropped magazines in the world at once (features 23.20) */

enum { GOF_ROOM_CLOSED = 0, GOF_ROOM_HANDS = 1, GOF_ROOM_GUN = 2, GOF_ROOM_HOLSTERS = 3 };

/* Controller vibration (features 11): what a cue is, and whose hand.  The size of each, per mille:
 * FIRE the gun's weight (a pistol ~200, a shotgun 1000), DAMAGE the hit's share of full health,
 * EXPLOSION how near (1000 at the player, 0 at the edge of hearing), STEP and LAND how hard. */
enum { GOF_HAP_NONE = 0, GOF_HAP_FIRE = 1, GOF_HAP_RELOAD = 2, GOF_HAP_EMPTY = 3, GOF_HAP_DAMAGE = 4,
	GOF_HAP_MELEE_HIT = 5, GOF_HAP_MELEE_WALL = 6, GOF_HAP_EXPLOSION = 7, GOF_HAP_TICK = 8,
	GOF_HAP_STEP = 9, GOF_HAP_LAND = 10, GOF_HAP_KINDS = 11 };
/* The off hand and the gun hand swap with the Leftorium; the body's left and right do not (a hit
 * from the left is on the left hand whichever hand holds the gun). */
enum { GOF_HAP_OFF_HAND = 0, GOF_HAP_GUN_HAND = 1, GOF_HAP_BOTH = 2, GOF_HAP_BODY_LEFT = 3, GOF_HAP_BODY_RIGHT = 4 };
#define GOF_HAP_QUEUE		16

typedef struct gof_pose {
	float q[4];			/* x, y, z, w */
	float p[3];			/* metres */
} gof_pose;

/* The Firing Range's cards, a table the game fills (briefs/sim-room-range-wow-hookup.md).  A kind says what a shot at it
 * means; how it moves is its own.  Any number left 0 is the plain card's. */
#define GOF_CARD_ROWS		32
enum { GOF_CARD_GUARD = 0, GOF_CARD_INNOCENT = 1, GOF_CARD_BOSS = 2 };
enum { GOF_MOVE_STAND = 0, GOF_MOVE_DART = 1, GOF_MOVE_RUSH = 2, GOF_MOVE_COVER = 3, GOF_MOVE_WALK = 4 };

typedef struct gof_card_row {
	gof_s32 kind;			/* GOF_CARD_* */
	gof_s32 hits;			/* hits that burst it */
	gof_s32 points;			/* for the burst; an innocent: what a shot at it loses */
	gof_s32 move;			/* GOF_MOVE_*: stands, darts side to side, rushes the player, slides from side to side
					 * and waits there, or stands a moment and then walks to the player */
	gof_s32 weight;			/* how often it comes up, against the others; 0 = never of itself */
	float w, h;			/* its width and height, metres */
	float speed;			/* metres a second */
	char label[24];			/* a name to show over it, "" none */
	char taunt[48];			/* and a line under that */
} gof_card_row;

/* A hit at the range, told to the game so it can throw a hat or play a sound. */
#define GOF_RANGE_HITS		8
enum { GOF_ZONE_BODY = 0, GOF_ZONE_HEAD = 1 };

typedef struct gof_range_hit {
	gof_s32 card;			/* the place, 0 .. GOF_CUTS - 1 */
	gof_s32 zone;			/* GOF_ZONE_* */
	gof_s32 burst;			/* 1 = this hit burst it */
	gof_s32 points;			/* what it did to the score, less than 0 for an innocent */
	float x, y;			/* where on the card: metres from its bottom middle */
} gof_range_hit;

/* The Firing Range's rounds: folders on the bench.  The game names them and gives each its cards. */
#define GOF_ROUNDS		6
#define GOF_RANKS		4
enum { GOF_ROUND_IDLE = 0, GOF_ROUND_COUNT = 1, GOF_ROUND_RUN = 2, GOF_ROUND_BOSS = 3, GOF_ROUND_DONE = 4 };

typedef struct gof_round_row {
	char name[24];			/* on the folder and the card */
	float seconds;			/* on the clock */
	gof_s32 boss;			/* the row of card[] that ends it, counted from 1; 0 none */
	gof_s32 rows;			/* which rows of card[] come up, one bit each from bit 0; 0 = as in the free range */
	gof_s32 rank_at[GOF_RANKS];	/* the score for each rank, lowest first */
} gof_round_row;

#define GOF_ARCHIVE		64	/* the archive gallery's pictures, at most */
#define GOF_WEAPONS		16	/* the weapon wall's stands */
#define GOF_ARCADE_CABS		8	/* Flynn's Arcade: its cabinets */

/* One row of the scoreboard wall (round 3): what it counts and how many, as the game words them. */
#define GOF_STATS		8
typedef struct gof_stat {
	char label[32];		/* "Best range score", "Light Cycles wins" */
	char value[16];		/* "2500", "3" */
} gof_stat;

/* One line of the scoreboard from the game's server. */
#define GOF_BOARD_ROWS		18
#define GOF_BOARD_PLACES	3
typedef struct gof_board_row {
	gof_s32 round;		/* index into round[] */
	gof_s32 place;		/* 1 first */
	gof_s32 score;
	gof_s32 rank;		/* index into rank_name[], -1 none */
	char name[20];
	char gun[16];
} gof_board_row;

/* The table of things at the Firing Range. */
#define GOF_GEAR_GRENADES	1
#define GOF_GEAR_MINES		2	/* the detonator comes with them */
#define GOF_GEAR_BARRELS	4
#define GOF_GEAR_THINGS		8
#define GOF_BARRELS		4
#define GOF_BLASTS		4
enum { GOF_ITEM_GRENADE = 1, GOF_ITEM_MINE = 2 };
enum { GOF_ITEM_HELD = 1, GOF_ITEM_FLYING = 2, GOF_ITEM_STUCK = 3 };
enum { GOF_BLAST_GRENADE = 1, GOF_BLAST_MINE = 2, GOF_BLAST_BARREL = 3 };

typedef struct gof_gear_out {
	gof_s32 kind;			/* GOF_ITEM_*, 0 none */
	gof_s32 state;			/* GOF_ITEM_HELD, _FLYING, _STUCK */
	float p[3];			/* room space, with the walk in it */
} gof_gear_out;

/* The Holodeck's settings as switches: one of the game's VR Options rows, as a lever on the console. */
#define GOF_SWITCHES		8
#define GOF_SWITCH_CHOICES	4
typedef struct gof_switch_row {
	char name[24];			/* game: the row's name as VR Options says it ("Turning"); "" no lever */
	char choice[GOF_SWITCH_CHOICES][16];	/* game: its choices ("Smooth", "Snap") */
	volatile gof_s32 n;		/* game: how many choices, 2 to 4 */
	volatile gof_s32 value;		/* game: the one in use now, 0 to n-1 (after a change too) */
} gof_switch_row;

/* One of the port's online servers, for the Holodeck's server window (room_style's servers, gof_signal srv[]). */
#define GOF_SERVERS	4
typedef struct gof_server {
	char name[48];			/* game: its hostname as the server says it */
	char map[32];			/* game: the map it is on */
	volatile gof_s32 players;	/* game: playing now */
	volatile gof_s32 max_players;	/* game: room for this many; 0 the server did not answer (shown as down) */
} gof_server;

typedef struct gof_blast_out {
	gof_s32 kind;			/* GOF_BLAST_* */
	float p[3];
} gof_blast_out;

typedef struct gof_gun {
	char name[32];			/* the game: as the card shows it; also its key in the player's file */
	float muzzle[3];		/* the game: where shots leave (see above) */
	float shot[3];			/* the game: the way they go, unit length (see above) */
} gof_gun;

/* Something that happened to one of the arcade's props (prop_ev below). */
#define GOF_PROP_EVS		8
#define GOF_PROP_MAX		36	/* props in all: 16 statics, the jukebox, 8 tokens, 3 discs, 8 cans */
#define GOF_PROP_EV_JUKE	1	/* a jukebox button pressed: a = the button, 1-based */
#define GOF_PROP_EV_COIN	2	/* a token in a cabinet's slot: a = the cabinet, 1-based, b = the token */
#define GOF_PROP_EV_TAKE	3	/* a prop taken in a hand: a = the prop, b = its kind (1 token, 2 disc, 3 can) */
#define GOF_PROP_EV_LET_GO	4	/* let go: a = the prop, b = its speed in cm/s */
#define GOF_PROP_EV_KNOCK	5	/* it hit something: a = the prop, b = how hard, 0..100 */
#define GOF_PROP_EV_SIP		6	/* a can at the mouth: a = the prop */
#define GOF_PROP_EV_TRASH	7	/* a can has come into a bin (it stays there): a = the prop, b = which trash line (1 the file's first) */
#define GOF_PROP_EV_HOME	8	/* back at its place: a = the prop */
#define GOF_PROP_EV_HOOP	9	/* a can fell down through a hoop: a = the prop, b = which hoop line (1 the file's first) */
#define GOF_PROP_EV_LIFT	10	/* the handset taken off its hook: a = the prop (the dial tone) */
#define GOF_PROP_EV_EAR		11	/* the handset's ear end at an ear: a = the prop (once a raise) */
#define GOF_PROP_EV_HANG	12	/* the handset back on its hook: a = the prop; hand -1 when it went back of itself */
#define GOF_PROP_MODEL_LEN	24	/* a prop's model name, with its 0 */
typedef struct gof_prop_ev {
	gof_s32 kind, a, b;
	gof_s32 hand;		/* 0 left, 1 right, -1 none */
	float p[3];		/* where, in the arcade's room model's frame (for the game's 3D sound) */
} gof_prop_ev;

typedef struct gof_signal {
	unsigned magic;			/* the layer: GOF_SIGNAL_MAGIC */
	unsigned size;			/* the layer: sizeof(gof_signal) */
	volatile gof_s32 ready;		/* the layer: 1 once the room can open in this session */
	volatile gof_s32 seq;		/* the layer: odd while it writes the fits below, even when done */

	/* the game, once at start */
	char game[32];			/* short name, safe in a file name: the file is <save_dir>\<game>-calibration.txt */
	char save_dir[260];		/* beside the game's own settings; empty = beside the game's exe */
	gof_s32 ngun;
	gof_gun gun[GOF_GUNS];

	/* the game, each frame */
	volatile gof_s32 gun_in_hand;	/* index into gun[], -1 = none */
	volatile gof_s32 left_handed;	/* the Leftorium: the gun is in the left hand */

	/* the game, from its Calibration page */
	volatile gof_s32 open;		/* GOF_ROOM_HANDS (the Grip station) or GOF_ROOM_GUN (the range); the layer sets 0 when it takes it */
	volatile gof_s32 reset;		/* 1 = Reset calibration; the layer sets 0 when done */

	/* the layer, each frame */
	volatile gof_s32 room;		/* GOF_ROOM_CLOSED, or the step showing: it changes as the player walks */
	volatile gof_s32 room_gun;		/* while room == GOF_ROOM_GUN: the gun the game puts in the hand */
	gof_pose hand[2];		/* 0 left, 1 right */
	gof_pose gun_fit;		/* for room_gun while the room shows, else gun_in_hand */
	float shot_turn[4];		/* x, y, z, w */
	char profile[16];		/* the controllers the fits are for: quest, index, vive, wmr, frame, other */

	/* The menu pointer (features 13).  The game names the swapchains of its menu panels (the
	 * quad layers it submits); while one of them is in the frame and the weapon hand's grip is
	 * held, the layer shows a ray and a pool of light where it lands, the trigger clicks, and
	 * the game's controllers read idle (until let go).  The game turns a click into a mouse
	 * click on that panel's canvas.  A bar under each menu, held with the trigger, moves it (it stays
 * level and 0.4 to 3 m away, for the session).  A handle is written as its low and high 32 bits. */
	volatile gof_s32 menu_sc[GOF_MENU_PANELS][2];	/* game: XrSwapchain lo, hi; 0, 0: none */
	volatile gof_s32 ptr_on;		/* layer: the ray shows */
	volatile gof_s32 ptr_panel;	/* layer: the menu_sc it lands on, -1: none */
	float ptr_px[2];		/* layer: where, in pixels of the panel's image rect, from its top left as shown */
	volatile gof_s32 ptr_down;		/* layer: a press is held */
	volatile gof_s32 clicks;		/* layer: counts the clicks (click_* written first) */
	volatile gof_s32 click_panel;	/* layer: the last click's menu_sc */
	float click_px[2];		/* layer: and where: where it was pressed, not where it was let go */
	volatile gof_s32 panel_reset;	/* game: 1 at a recenter: menus the player moved go back; layer: clears it */

	/* Holsters and the hand reload (features 23.1, 23.2).  The game says what its guns are and what
	 * the player has; the layer watches the body and the hands (the hip and the top of the shoulder on
	 * the gun side, the magazine pouch at the other hip), buzzes, shows a label by the hand, and asks
	 * the game to draw, put away or reload through the game's own calls.  The game draws the guns in
	 * the holsters and the fresh magazine in the hand, where the layer says.  With hol_on 0 the layer
	 * does none of it.  An ask is counted: the game acts when the count moves, then answers. */
	volatile gof_s32 hol_on;		/* game, each frame: holsters on and in play (not paused, dead, in a menu) */
	volatile gof_s32 reload_mode;	/* game: 0 the button only (no pouch), 1 full by hand, 2 one grab at the pouch */
	volatile gof_s32 seated_lift_mm;	/* game: the Seated reach row, millimetres up */
	volatile gof_s32 two_handed;	/* game: the gun hand holds the gun with both hands (its grip is not a draw) */
	volatile gof_s32 held_pair;	/* game: gun_in_hand is a pair, one in each hand */
	volatile gof_s32 gun_kind[GOF_GUNS];	/* game, once: 0 on no holster, 1 the hip (one-handed), 2 the shoulder (two-handed) */
	volatile gof_s32 gun_have[GOF_GUNS];	/* game, each frame: bits 1 owned, 2 has ammo, 4 the pair owned too */
	float gun_well[GOF_GUNS][3];	/* game, once: the magazine well, as gun[].muzzle (0, 0, 0: none) */
	volatile gof_s32 pouch_kind;	/* game, each frame: what the pouch gives for gun_in_hand: 0 nothing (it keeps the
					 * game's reload), 1 a magazine, 2 a speedloader, 3 a shell */
	volatile gof_s32 pouch_reserve;	/* game: rounds left to load */
	volatile gof_s32 mag_out;		/* game: the gun's magazine is out or it is dry (a pull clicks) */
	volatile gof_s32 hol_latch[2];	/* layer, by controller (0 left, 1 right): this grip press is the holsters': ignore it */
	volatile gof_s32 hol_ask;		/* layer: counts the asks (what, gun and pair written first) */
	volatile gof_s32 hol_ask_what;	/* layer: 1 draw, 2 put away (bare hands) */
	volatile gof_s32 hol_ask_gun;	/* layer: the gun to draw (index into gun[]) */
	volatile gof_s32 hol_ask_pair;	/* layer: draw it as a pair */
	volatile gof_s32 hol_answered;	/* game: hol_ask once acted on */
	volatile gof_s32 hol_answer;	/* game: 1 done, 0 refused (it would not switch now) */
	volatile gof_s32 reload_ask;	/* layer: counts "the fresh magazine went in: run your reload" */
	volatile gof_s32 reload_answered;	/* game: reload_ask once done */
	volatile gof_s32 reload_answer;	/* game: 1 reloaded, 0 nothing to load, -1 no ammo */
	volatile gof_s32 hol_gun[2];	/* layer: what the hip and the shoulder hold now, -1 empty: draw them on the body */
	volatile gof_s32 hol_gun_pair;	/* layer: the hip holds a pair */
	volatile gof_s32 hol_glow;		/* layer: bits 1 the hip, 2 the shoulder, 4 the pouch: a hand is in reach (glow it) */
	volatile gof_s32 mag_held;		/* layer: the off hand holds a fresh 1 magazine, 2 speedloader, 3 shell; 0 nothing */
	volatile gof_s32 hol_place_ok;	/* layer: 1 once hol_place holds the body's places */
	gof_pose hol_place[3];		/* layer: the hip, the shoulder, the pouch, turned with the body (x its right, y up,
					 * -z ahead), in the space of the game's projection layer */

	/* The wrist HUD (features 23.8).  A display on the cut end of each hand, drawn by the layer on
	 * top: the off hand's shows health and armor, the gun hand's ammo and the rest (the Leftorium
	 * swaps them with the gun).  It shows when the wrist is turned to the eyes, like a watch, and
	 * fades as it turns away; the numbers turn to stay upright.  The game says where its hand's
	 * end is and fills in its numbers.  With wrist_on 0 the layer draws nothing. */
	volatile gof_s32 wrist_on;		/* game, each frame: show it (on by default with our hands; off in menus, the room) */
	gof_pose wrist_end[2];		/* game, by controller: the end's face, as the game's own hand placement (the
					 * hand is drawn at grip * hand[] * that): +z out of the end, away from the
					 * fingers; +y toward the back of the hand.  A zero quaternion: no display */
	float wrist_size[2][2];		/* game, by controller: the face's width (along x) and height, metres */
	volatile gof_s32 wrist_shape[2];	/* game, by controller: 0 round (a ring), 1 a plate (a blocky wrist: the bar
					 * along its bottom edge) */
	volatile gof_s32 wrist_bar[2];	/* game, by role (0 the off hand, 1 the gun hand): the ring, per mille; -1 none */
	volatile gof_s32 wrist_big[2];	/* game, by role: the big number; -1 none */
	volatile gof_s32 wrist_small[2];	/* game, by role: the small number under it; -1 none */
	volatile gof_s32 wrist_big_mark[2];	/* game, by role: the mark beside each: 0 none, 1 cross (health), */
	volatile gof_s32 wrist_small_mark[2];	/* 2 shield (armor), 3 bullet, 4 grenade, 5 key, 6 fuel */
	volatile gof_s32 wrist_sc[2][2];	/* game, by role: its own picture (lo, hi XrSwapchain) shown in place of ours,
					 * for a game whose own HUD art is iconic; 0, 0: ours.  It shows while the
					 * wrist is turned well to the eyes (it cannot fade: the picture is the game's) */
	volatile gof_s32 wrist_sc_px[2][2];	/* game, by role: that picture's width and height, pixels */
	volatile gof_s32 wrist_look[2];	/* layer, by role: how far the wrist is turned to the eyes, per mille */

	/* Climbing by hand (features 23.10), only where the game already climbs.  The game says when a
	 * hand is within 12 cm of something it climbs (its own ladder, ledge or rope: never a surface we
	 * pick).  A fresh grip press there holds on (a pulse); while held the player moves opposite to
	 * the hand, 1:1, the newest grab leading.  The game runs that movement through its own climb or
	 * ladder state (its speed limits, scripts, falls, top-out and the bounded room-scale carry), and
	 * its own fall or ladder hold when the last hand lets go.  The button and stick climb stay. */
	volatile gof_s32 climb_on;		/* game, each frame: climbing by hand now (in play, not dead, not in a menu) */
	volatile gof_s32 climb_near[2];	/* game, by controller: this hand is within 12 cm of something the game climbs */
	volatile gof_s32 climb_held;	/* layer: bits 1 the left hand holds on, 2 the right (their grips are the climb's) */
	volatile gof_s32 climb_lead;	/* layer: the controller whose pull moves the player, -1 none */
	volatile gof_s32 climb_grabs;	/* layer: counts the catches (a game may play its own grab sound) */
	volatile gof_s32 climb_seq;	/* layer: odd while it writes climb_total, even when done */
	float climb_total[3];		/* layer: the player's climb movement so far, metres, in the space of the game's
					 * projection layer: apply the change since you last read it */

	/* Controller vibration (features 11).  The game says what happened, read from the result (ammo
	 * spent, health lost, a hit landed), never from weapon code; the layer plays the house pattern
	 * for it, stacked by taking the strongest (never the sum), at the player's strength, on the
	 * right hand for the Leftorium.  The layer's own buzzes (holsters, climbing) go the same way. */
	volatile gof_s32 haptic_strength;	/* game: the VR Options row: 0 Normal (also when never set), 1 Off, 2 Low, 3 High */
	volatile gof_s32 haptic_log;	/* game: 1 = log every pulse with its reason (the port's debug row): the desk proof */
	volatile gof_s32 haptic_n;		/* game: counts the cues: write haptic_q[n % GOF_HAP_QUEUE] first, then count */
	volatile gof_s32 haptic_q[GOF_HAP_QUEUE][3];	/* game: each cue: kind (GOF_HAP_*), hand (GOF_HAP_OFF_HAND ..), size per mille */
	volatile gof_s32 haptic_hum[2];	/* game, by role, every frame it wants one: a steady hum, per mille (a beam weapon
					 * held, an engine); kept low by the layer */
	volatile gof_s32 haptic_hum_tick;	/* game: counts the frames it wrote haptic_hum: a hum stops by itself when this stops */

	/* The Armory: the calibration room's gun racks.  In the gun step, racks build themselves up out of
	 * the floor at the Firing Range and hold the game's guns side-on; a grip press at one takes it (it is
	 * room_gun from then on, as A's next gun is).  The layer draws the racks and each gun's name; the
	 * game draws its own guns on them: gun[i] (all but room_gun) at rack[i], as a right hand holding it
	 * there would, while rack_show[i] > 0.  They wait until the player comes near (rack_show 0 until then), then each
	 * flies in: rack[i] moves, so drawing it where it says is all a game does.  A game that draws none still has racks of
	 * names to take. */
	volatile gof_s32 rack_on;		/* layer: the gun step: the game may draw its guns on the racks */
	volatile gof_s32 rack_n;		/* layer: guns on them: gun[0 .. rack_n - 1] */
	volatile gof_s32 rack_hot;		/* layer: the gun a hand can take now, -1 none (the layer lights its name; a game may glow it) */
	volatile gof_s32 rack_drawn;	/* game: 1 = it draws its guns on the racks (the names then sit small under them) */
	volatile gof_s32 rack_show[GOF_GUNS];	/* layer, per mille: how far each is built; draw it when over 0 (grow it in by this if you can) */
	gof_pose rack[GOF_GUNS];	/* layer: where a right hand would hold each gun, side-on on its rack (x the gun's right,
					 * y up, -z along its barrel), in the space of the game's projection layer */

	/* Walking the Sim Room.  While the room shows, the left stick walks the player through it: the
	 * layer moves the room round them, so the head, the hands and the gun in the hand stay exactly
	 * where they are tracked and the game changes nothing about them.  rack[] already has the walk in
	 * it: never add this to rack[].  This is for what the game itself stands in the room: a thing it
	 * would draw at P with the walk at zero, it draws at P + room_walk.  Zero as the room opens and
	 * while it is shut; a game that stands nothing in the room can leave it unread. */
	float room_walk[3];		/* layer: how far the room has moved, metres, in the space of the game's projection layer */

	/* The Firing Range's cutouts: flat cards that come up down the lane in the gun step, burst by a couple of shots
	 * (briefs/sim-room-range-hookup.md).  The layer draws each card and the burst, and has all the rules.  A game can
	 * draw its own figure on the card: at cut[i], while cut_show[i] > 0, and set cut_drawn.  cut[] has the walk in it, as
	 * rack[] has: never add room_walk.  Inside the lane the trigger is the range's, and each shot counts range_shots up:
	 * a game with a real flash and sound plays them on a new count, and spends no ammo. */
	volatile gof_s32 cut_n;		/* layer: places: cut[0 .. cut_n - 1], 0 = no range now (it is there on every step) */
	volatile gof_s32 cut_drawn;	/* game: 1 = it draws its figure on the cards (the layer's plain one then stays off them) */
	volatile gof_s32 cut_show[GOF_CUTS];	/* layer, per mille: how much of its height is up; draw it when over 0, its height
					 * cut by this; 0 = down, or burst */
	gof_pose cut[GOF_CUTS];		/* layer: the middle of the card's bottom edge, on the floor (x its right, y up it, +z out of
					 * its face toward the player), in the space of the game's projection layer.  It tips and rocks: a
					 * rising one starts flat on its back */
	float cut_size[2];		/* layer: a card's width and height, metres */
	volatile gof_s32 range_shots;	/* layer: shots fired at the range, counting up */
	volatile gof_s32 range_score;	/* layer: the score since the room opened */

	/* The observer view (features 19): the room is the layer's, so a game's desktop window never has it.  While the room
	 * shows, its left eye, the room alone with nothing of the game's in it, is copied into a plain GL_TEXTURE_2D the layer
	 * owns, in the game's share group (briefs/sim-room-observer-hookup.md).  OpenGL games only: obs_tex stays 0 for
	 * Direct3D 11 and Vulkan.  Read obs_tex fresh each frame and bind it each time: it alternates between two textures. */
	volatile gof_s32 obs_tex;		/* layer: the GL texture name, 0 = nothing to show */
	volatile gof_s32 obs_w;		/* layer: its size in pixels */
	volatile gof_s32 obs_h;
	volatile gof_s32 obs_seq;		/* layer: counts each new picture */
	volatile gof_s32 obs_over;		/* layer: 0 = it goes UNDER the game's eye (the room), 1 = OVER it */

	/* The Firing Range: how each gun fires (briefs/sim-room-range-wow-hookup.md).  Filled with gun[], before the room opens. */
	float gun_rate[GOF_GUNS];	/* game: shots a second while the trigger is held in the lane; 0 = one per pull (at most 30) */
	float gun_kick[GOF_GUNS][2];	/* game: each shot's buzz in the hand: its size 0 .. 1 and seconds; 0, 0 = the room's plain one */

	/* The Firing Range's kinds of card.  The game fills the table and can rewrite a row at any time: a card reads its row as
	 * it comes up, its label while it stands.  0 rows = the plain card, as before.  Each place says what stands on it. */
	volatile gof_s32 card_n;		/* game: rows in card[] */
	gof_card_row card[GOF_CARD_ROWS];	/* game */
	volatile gof_s32 cut_row[GOF_CUTS];	/* layer: its row, -1 the plain card */
	volatile gof_s32 cut_kind[GOF_CUTS];	/* layer: GOF_CARD_* */
	volatile gof_s32 cut_alive[GOF_CUTS];	/* layer: 1 = it has come alive and walks: a game with cut_drawn draws a real guard at cut[i], and the
					 * layer stops drawing the card.  cut[i] turns to face the player */
	float cut_wh[GOF_CUTS][2];	/* layer: its width and height, metres */

	/* Where each shot landed.  hit_seq counts every hit since the room opened; the last GOF_RANGE_HITS are in hit[], the n-th
	 * at hit[n % GOF_RANGE_HITS].  Read from your last count up to hit_seq each frame. */
	volatile gof_s32 hit_seq;		/* layer */
	gof_range_hit hit[GOF_RANGE_HITS];	/* layer */

	/* The streak: hits in a row.  Each five lifts the multiplier.  A game can build its music on these. */
	volatile gof_s32 range_streak;	/* layer: hits in a row now */
	volatile gof_s32 range_mult;	/* layer: what a hit is multiplied by now, 1 .. 4 */

	/* Rounds.  The game fills round[] and rank_name[] any time; no rounds, no folders. */
	volatile gof_s32 round_n;		/* game: rows in round[] */
	gof_round_row round[GOF_ROUNDS];	/* game */
	char rank_name[GOF_RANKS][16];	/* game: the ranks, lowest first */
	volatile gof_s32 round_on;		/* layer: the round running, counted from 1; 0 none */
	volatile gof_s32 round_state;	/* layer: GOF_ROUND_* */
	volatile gof_s32 round_left_ms;	/* layer: on the clock */
	volatile gof_s32 round_rank;	/* layer: the last result's rank, -1 none earned */
	volatile gof_s32 round_best;	/* layer: this round's best score */
	volatile gof_s32 round_ends;	/* layer: counts up as each round ends: its result is in range_score, round_rank, round_best */

	/* Ranks and medals, kept per gun and round in the player's file. */
	gof_s32 gun_need[GOF_GUNS];	/* game: 0 free; else the rank a gun waits for, counted from 1 */
	gof_s32 gun_power[GOF_GUNS];	/* game: 1: one shot from this gun bursts anything at the range */
	volatile gof_s32 rank_top;		/* layer: the highest rank earned with any gun, counted from 1; 0 none */
	volatile gof_s32 best_gun;		/* layer: the last new best: which gun */
	volatile gof_s32 best_round;	/* layer: which row of round[] */
	volatile gof_s32 best_score;
	volatile gof_s32 best_rank;	/* layer: -1 none earned */
	volatile gof_s32 best_rank_new;	/* layer: 1: the first time this gun has earned this rank in this round */
	volatile gof_s32 best_seq;		/* layer: last: counts up with each new best.  The diary's cue. */

	/* Cards that shoot back: slow red shots at the head, for the player to dodge. */
	float card_shoot[GOF_CARD_ROWS];	/* game: per row of card[], seconds between shots; 0 never */
	volatile gof_s32 bolt_fired;	/* layer: counts up as a card fires */
	volatile gof_s32 bolt_hits;	/* layer: counts up as one reaches the head */

	/* Slow motion on a big streak. */
	volatile gof_s32 range_rate;	/* layer: the range's clock, per thousand: 1000 normal, 500 slowed.  Pitch your music by it. */

	/* The table of things. */
	volatile gof_s32 gear_on;		/* game: GOF_GEAR_* bits; 0 no table, no barrels */
	volatile gof_s32 gear_drawn;	/* game: 1: you draw the things and the barrels yourself */
	gof_gear_out gear[GOF_GEAR_THINGS];	/* layer */
	float barrel_p[GOF_BARRELS][3];	/* layer: each barrel's foot */
	gof_s32 barrel_up[GOF_BARRELS];	/* layer */
	gof_blast_out blast[GOF_BLASTS];	/* layer: the n-th at blast[n % 4] */
	volatile gof_s32 blast_seq;	/* layer: last: counts up with each blast */

	/* Two guns: the off hand takes a gun from a rack and fires it on its own trigger in the lane. */
	volatile gof_s32 two_guns;		/* game: 1: you draw a gun in the off hand, so the racks offer it */
	volatile gof_s32 off_gun;		/* layer: the gun in the off hand, counted from 1; 0 none */
	gof_pose off_fit;		/* layer: drawn at grip(off hand) * off_fit * <the game's own gun placement> */
	float off_turn[4];		/* layer: x, y, z, w, as shot_turn */
	volatile gof_s32 off_shots;	/* layer: counts up with each shot from the off hand */

	/* The replay of a round's best burst, on the hall's far wall and in the observer's corner. */
	volatile gof_s32 replay_on;	/* layer: 1 while it plays */

	/* The game's own level, seen through a doorway in the hall's far wall.  The format is in gof_level.h. */
	char level_path[260];		/* game: the file; empty: no doorway */
	volatile gof_s32 level_state;	/* layer: 1 showing, 0 none, -1 the file would not do (the log says why) */
	volatile gof_s32 level_tris;	/* layer: triangles kept after the cut, at most 40000 */

	/* A way into the room: the moment before the lines draw in is the game's. */
	volatile gof_s32 room_hold;	/* game: 1 before `open` to keep the room dark, 0 to say go */
	volatile gof_s32 room_wait;	/* layer: 1 while it waits */

	/* The scoreboard from the game's server, on the wall over the player's bests. */
	volatile gof_s32 board_n;		/* game: rows filled; 0: no server answered, and nothing is drawn */
	gof_board_row board[GOF_BOARD_ROWS];	/* game */
	volatile gof_s32 board_seq;	/* game: last: count it up when the rows change */

	/* Magazines at the range: in a running round a gun runs dry and B reloads it. */
	gof_s32 gun_mag[GOF_GUNS];		/* game: rounds in a clip, 0 endless */
	volatile gof_s32 range_dry;	/* layer: counts up on each pull with nothing in the clip */
	volatile gof_s32 range_reload;	/* layer: counts up as a reload starts */
	volatile gof_s32 range_mag;	/* layer: rounds left in the gun in the hand, -1 endless just now */

	/* Turning in the room: the right stick turns the player about their head, as the left walks them (not on the Guns
	 * station, where its flick moves the test shots).  The game says how its player turns; the layer turns the room.
	 * rack[] and cut[] already have the turn in them.  For what the game itself stands in the room: a thing it would
	 * draw at P with the walk and the turn at zero, it draws at room_turn * P + room_walk (room_walk then includes the
	 * turn's swing; with no turn room_turn is 0, 0, 0, 1 and this is P + room_walk, as before). */
	volatile gof_s32 room_turn_mode;	/* game: 0 smooth (the house default), else degrees a snap: 30, 45, 90 */
	float room_turn_speed;		/* game: smooth, degrees a second at full stick; 0 = 120 (GoldenEye's own) */
	float room_turn[4];		/* layer: x, y, z, w, in the space of the game's projection layer */

	/* Free play's stages at the range: one card at a time and nothing shooting back at stage 1, more and faster as each
	 * is cleared, the red shots from stage 4; three red shots taken end the run.  A game can cue music and a voice on these. */
	volatile gof_s32 range_stage;	/* layer: 1 .. 5 now; 0 in a round of the game's */
	volatile gof_s32 range_stage_seq;	/* layer: counts up as a stage is cleared */
	volatile gof_s32 range_run_ends;	/* layer: counts up as a run ends; its stage and score below */
	volatile gof_s32 range_run_stage;
	volatile gof_s32 range_run_score;

	/* The room's name.  The house's is "Holodeck" (GOF_ROOM_NAME; his pick 14 Nov 2026): it stands under the game's
	 * name on the far wall, and a port's menu row says it ("Holodeck", "Open the Holodeck").  A game can give its own,
	 * where the house's would clash with the game's world. */
	char room_name[32];		/* game: its own name for the room, 0-terminated; empty = GOF_ROOM_NAME */

	/* At the range, the least time between two pulls, as the game's own gun allows (his test149: a pistol is not a
	 * machine gun however fast the finger).  A pull sooner does nothing: no shot, no click.  GoldenEye fills it from
	 * its tick table (PP7 and DD44 16 ticks, the shotguns 10, the sniper 16, the Golden Gun 20). */
	float gun_gap[GOF_GUNS];	/* game: seconds, 0 none (any pull fires) */

	/* The training lane (his order, 14 Nov 2026): a station in Setup's row where each move of physical play is
	 * tried once.  The holster draws and the pouch reload show from gun_kind[], gun_well[] and reload_mode; the
	 * dummy shows only for a game with melee by swinging. */
	volatile gof_s32 melee_on;		/* game: 1 the game has melee by swinging (features 23.3): the dummy stands */
	volatile gof_s32 train_done;	/* layer: the drills done since the room opened, bits: 1 hip, 2 shoulder, 4 reload, 8 dummy */
	volatile gof_s32 train_seq;	/* layer: counts up as a drill is done the first time (play a sound) */
	volatile gof_s32 train_hits;	/* layer: counts up with each hit on the dummy */

	/* The controls wall (his order, 14 Nov 2026): a board in Setup's row with every button's job; a press lights
	 * its row.  By the PHYSICAL button, as the game has it now (the Leftorium and any rebinding already applied):
	 * 0 left trigger, 1 left grip, 2 left stick, 3 left stick click, 4 X, 5 Y, 6 Menu, 7 right trigger, 8 right
	 * grip, 9 right stick, 10 right stick click, 11 A, 12 B (core/gof_ctls.h GOF_CTL_*).  Short words, the README's
	 * CONTROLS words ("Fire", "Jump", "Weapon wheel").  Refill whenever they change. */
	char ctl_job[13][32];		/* game: each button's job, 0-terminated; "" it has none.  All empty: no wall */
	char ctl_held[4][48];		/* game: the held and combined controls, a line each ("Both grips held: recenter") */

	/* Settings as switches (his order, 14 Nov 2026): a console in Setup's row with a lever for each row the game lists
	 * here, in its own order.  A pull at a lever asks for its next choice: the game, when sw_ask_seq changes, sets
	 * row sw_ask_row of its VR Options to sw_ask_value the way its own menu would (saving it), puts the new value in
	 * sw[].value and sw_ask_seq in sw_seen.  List what is safe to change mid-room (turning, its speed, vibration,
	 * holsters, the reload, room-scale, seated); keep the Leftorium and anything needing a restart in VR Options. */
	gof_switch_row sw[GOF_SWITCHES];	/* game */
	volatile gof_s32 sw_ask_seq;	/* layer: counts up with each flip */
	volatile gof_s32 sw_ask_row;	/* layer: which row of sw[] */
	volatile gof_s32 sw_ask_value;	/* layer: the choice asked for */
	volatile gof_s32 sw_seen;		/* game: the last sw_ask_seq it has applied */

	/* The walk-through door (his idea and go, 15 Nov 2026): the level's window in the far wall opens into a doorway once
	 * a mission is picked, and stepping through starts it.  The game picks (GoldenEye: its dossier), puts that mission's
	 * level in level_path, names it here and counts door_pick_seq up.  When door_through changes, the game starts
	 * door_mission and closes the room, as its own menu would.  Emptying door_mission makes it a window again. */
	char door_mission[48];		/* game: the mission's name for the sign over the doorway, 0-terminated; "" none */
	volatile gof_s32 door_pick_seq;	/* game: count it up as the pick changes */
	volatile gof_s32 door_open;	/* layer: 1 while the window is a doorway */
	volatile gof_s32 door_through;	/* layer: counts up as the player steps through */

	/* The mirror shows the game's own hands (his ask, 15 Nov 2026: "real bond hands, not the VR controllers").  While
	 * mirror_on, the game draws its hands (and the gun in them) a second time reflected in the plane mirror_o/mirror_n,
	 * clipped to the glass mirror_glass[], and sets mirror_hands = 1; the layer then leaves the controllers out of the
	 * reflection.  All in the game's projection layer's space, the walk and turn undone as rack[] is.  The reflection
	 * of point P: P - 2 dot(P - mirror_o, mirror_n) mirror_n.  It flips handedness: swap the cull face while drawing it. */
	volatile gof_s32 mirror_on;	/* layer: 1 while the mirror is drawn (the head near it and facing it) */
	float mirror_o[3];		/* layer: a point on the glass's plane */
	float mirror_n[3];		/* layer: the plane's normal, unit, facing into the room */
	float mirror_glass[4][3];	/* layer: the glass's corners: bottom, bottom, top, top, going round */
	volatile gof_s32 mirror_hands;	/* game: 1 it draws its hands in the mirror itself; 0 the layer's controllers show */

	/* The mission board beside the walk-through door (GoldenEye's ask, 15 Nov 2026): the game lists its missions, the
	 * layer draws them on a board by the far wall's window and takes the player's pick.  Fill the list before or as the
	 * room opens (refill when it changes).  When dossier_pick_seq changes, the game reads dossier_pick and
	 * dossier_pick_diff (-1 = taken back) and does what the door's fields above ask: door_mission, level_path,
	 * door_pick_seq.  An empty level_path is fine: the doorway opens with no view behind it. */
	volatile gof_s32 dossier_n;	/* game: missions listed, 0 .. 24; 0 = no board */
	char dossier_name[24][24];	/* game: each mission's name, 0-terminated */
	char dossier_open[24];		/* game: 1 this save has the mission; the rest show locked */
	volatile gof_s32 dossier_diff_n;	/* game: difficulties, 0 .. 4 */
	char dossier_diff_name[4][16];	/* game: "Agent", "Secret Agent", "00 Agent", "007" */
	char dossier_diff_open[24];	/* game: for each mission, the highest difficulty open (0 .. diff_n - 1) */
	volatile gof_s32 dossier_pick;	/* layer: the mission picked, -1 none */
	volatile gof_s32 dossier_pick_diff;	/* layer: at this difficulty, -1 none */
	volatile gof_s32 dossier_pick_seq;	/* layer: counts up with every pick, change of difficulty or take-back */
	/* Magazines are real things (features 23.20, his yes 17 Nov 2026).  A magazine out of the gun falls, bounces and
	 * settles in the game's world; it can be picked up, thrown (no damage) or put back in; a slap of the off hand at
	 * the well knocks an empty one out.  Dropped ones fade after 30 s and only 8 stay.  The layer keeps them in the
	 * GAME'S WORLD and the game draws each one where mag_pose[] says, in its own world, at mag_alpha[].  Fill mag_world
	 * each frame so they stay put while the player walks and turns; with a zero quaternion the room is the world. */
	volatile gof_s32 mag_on;		/* game, each frame: on and in play (with the hand reload: pouch_kind, gun_well[]) */
	volatile gof_s32 mag_dry;		/* game: the magazine in gun_in_hand is empty (a slap knocks only an empty one out) */
	gof_pose mag_world;		/* game, each frame: the game's projection layer's space in its world (metres, y up) */
	float mag_throw;		/* game: the throw strength row (23.4), 0 = 1.3 */
	volatile gof_s32 mag_eject_seq;	/* game: count it up each time the held gun lets its magazine go (its eject, its
					 * reload, an answer to mag_knock_ask): the layer drops one from the well */
	volatile gof_s32 mag_knock_ask;	/* layer: counts "eject the magazine", as the game's own button would */
	volatile gof_s32 mag_clear;	/* game: 1 at a level change or a load: they all go; layer: clears it */
	float mag_floor[GOF_MAGS];	/* game, optional: the floor's height in the world under mag_pose[i] (its own trace) */
	volatile gof_s32 mag_floor_ok[GOF_MAGS];	/* game: 1 mag_floor[i] holds; else the room's floor */
	volatile gof_s32 mag_state[GOF_MAGS];	/* layer: 0 none, 1 flying, 2 resting, 3 held in a hand */
	volatile gof_s32 mag_kind[GOF_MAGS];	/* layer: 1 a magazine, 2 a speedloader, 3 a shell (as pouch_kind) */
	gof_pose mag_pose[GOF_MAGS];	/* layer: the game's world; +y along it, out of the well as it left the gun */
	float mag_alpha[GOF_MAGS];	/* layer: 0..1, it fades over its last second */
	/* Holster gear you can see (features 23.21, his yes 22 Nov 2026; the look modeled in Blender, his pick B).  One
	 * weapon belt with the hip holster threaded on it, the magazine pouch on its loop and a sling for the long gun, in
	 * sizes for the player's waist, the Game Or Die skull on the
	 * holster, the pouch and the buckle.  A mesh with its textures ships next to the layer, in holgear_dir:
	 * holgear.gdm (the pieces, core/gof_holgear.h has the layout and a reader), holgear_color.png (its colours, for a
	 * game that lights it), holgear_normal.png (OpenGL tangent space, optional), holgear_shaded.png (lit in already,
	 * for a game that draws it flat).  The layer picks the pieces and where; the GAME draws them, so its hands and guns
	 * go in front and its world behind.  Each frame of play that holgear_body_ok holds, for each piece k with bit
	 * (1 << k) in holgear_show (0 belt, 1 holster, 2 pouch, 3 sling), the file's piece k of variant holgear_variant
	 * (the belt: variant holgear_size):
	 *   corner in the game's projection layer's space = holgear_body * (holgear_mat[k] * vertex.p)
	 * holgear_mat[k] rows of [R | t], row-major: m[0..3] the first row, m[4..7] the second, m[8..11] the third.
	 * Opaque, depth-tested and written, counter-clockwise from outside.  The game's holstered guns stay its own
	 * models at hol_place[]; a game that drew its own pouch stops.  Show Body off changes nothing.  Not while room
	 * != 0: the layer draws it in the Holodeck itself.  (This replaced a list of flat triangles, 23 Nov 2026.) */
	volatile gof_s32 holgear_on;		/* game: 1 it draws the gear (with hol_on, or its own holsters, holgear_own) */
	volatile gof_s32 holgear_pieces;	/* game, optional: bits 1 the holster, 2 the sling, 4 the pouch; 0 the layer picks
					 * them: the holster with a hip gun, the sling with a long gun (gun_kind[]), the
					 * pouch with the hand reload (the Reload row not Button) */
	volatile gof_s32 holgear_own;		/* game, optional: 1 it has its own holsters: holgear_mid[] are its places and it draws
					 * the gear at its own body's pose (x right, y up, -z ahead, the neck at the origin) */
	float holgear_mid[3][3];		/* game, with holgear_own: the hip's, the shoulder's, the pouch's middle: metres down
					 * from the neck, out to its own side, ahead */
	volatile gof_s32 holgear_body_ok;	/* layer: 1 holgear_body holds (the holsters' body is known) */
	gof_pose holgear_body;		/* layer: the body in the game's projection layer's space */
	volatile gof_s32 holgear_show;		/* layer: bits (1 << piece) to draw now */
	volatile gof_s32 holgear_variant;	/* layer: 0 the pieces as made (the gun on the right), 1 the Leftorium's */
	volatile gof_s32 holgear_size;		/* layer: the belt's size for the player's waist (the belt piece's variant) */
	float holgear_mat[4][12];		/* layer: each piece from where it was made to where it goes, in holgear_body's
					 * space (the holster and the pouch slide along the belt and turn with it) */
	char holgear_dir[260];		/* layer: the folder with holgear.gdm and its textures; "" not found (draw nothing) */
	/* The Holodeck as the game's start (his idea and go, GoldenEye 28 Nov 2026): the first place the player loads into,
	 * its doorway the way into the game.  The game sets room_start = 1 before it asks the room open at launch, with
	 * door_mission naming where the doorway goes ("Main Menu") and door_pick_seq counted up, and 0 before any other
	 * opening.  The layer reads it as the room opens.  A returning player (any visit before) then opens a step or two
	 * back from the doorway, facing it; a first visit opens in the lobby (no tour on screen since his test169).  The sign over the doorway says "Walk through to play".  The step through counts door_through up as
	 * for a mission, and the room closes itself GOF_DOOR_CLOSE_S later. */
	volatile gof_s32 room_start;	/* game: 1 this opening is the game's start */
	/* Where the level through the doorway stands (his test170, for a seamless step through): the level file's
	 * space placed in the game's projection layer's space, so a point of the file goes to
	 *     level point = level_pose.q * file point + level_pose.p      (metres, the file's x, y, z as written)
	 * The turn is about +Y only: level_yaw is the same turn in radians (0: the file's -z along the layer's -z,
	 * positive turns left).  The file's y = 0 stands on the room's floor.  Written every frame the level shows;
	 * kept as it was when the room closes (the step through, door_through), so the game reads where the player
	 * was looking as it takes over.  0 again when a room opens with no level showing. */
	volatile gof_s32 level_pose_ok;	/* layer: 1 level_pose and level_yaw hold */
	gof_pose level_pose;		/* layer: the level file's space in the game's projection layer's space */
	float level_yaw;		/* layer: level_pose's turn about +Y, radians */
	/* The settings station's console as the port's own model (his test170, his pick 28 Nov 2026: GoldenEye's A, beige):
	 * a folder holding panel.gdm and panel.png (core/gof_console.h, made by art/panel/export_panel.py).  The layer draws
	 * it round the settings face, which stays the layer's.  "" (an older game): the folder "panel" beside the layer;
	 * no files there either: the plain stand.  Read once, the first time the room opens. */
	char panel_dir[260];		/* game, optional: the panel model's folder */
	/* What each setting's choices do (his pick from the Holodeck list, 28 Nov 2026: "settings say what they do"): one
	 * line per choice, in the same order as sw[].choice, written once with the names and choices.  The console shows
	 * the line of the choice in use under the setting, and while a hand turns its dial the line of the choice it lands
	 * on, so the player reads what they pick before letting go.  "" no line.  American spelling, no em dashes. */
	char sw_says[GOF_SWITCHES][GOF_SWITCH_CHOICES][64];	/* game, optional */
	/* A disc range (Tron 2.0, his pick 28 Nov 2026): the Firing Range's lane with the Holodeck's own disc instead of
	 * guns on racks (core/gof_disc.h).  No racks are drawn; stepping into the lane puts the disc in the gun hand: hold
	 * the trigger, swing and let go to throw it, it ricochets and comes back to the hand.  The cutouts derez on a hit.
	 * The disc's model: disc.gdm and disc.png in the level file's folder (GODPANL1, face 0,0,0: core/gof_console.h);
	 * none there, a ring of light.  Set it before the room opens. */
	volatile gof_s32 range_disc;	/* game: 1 the range is a disc range */
	/* The game's own look for the Holodeck (Tron 2.0's remodel, his picks 1 Dec 2026).  0 the house's room as every
	 * port has it.  1 the Tron arena: the room builds itself round the player in about two seconds (the grid out from
	 * the feet, the walls up as lines, then filled), a floor of glowing arena tiles, the far wall open on the game's
	 * level (the city) above the sill, drifting bits of light, the range's cards as arena tiles that drop away when hit,
	 * a scan of light that forms the hands on the Grip station, the Game Tome on a glowing terminal and the settings as
	 * a wall of light panels touched to change.  Set it before the room opens.  The hum is the game's own sound. */
	volatile gof_s32 room_style;	/* game: 0 the house's room, 1 the Tron arena */
	/* The scan on the Grip station (room_style 1): how far the band of light has passed over the controllers, 0 at
	 * their fronts to 1 behind them (the gloves formed).  1 off the Grip station and once a scan is done.  A game that
	 * draws its own gloves may form them behind the band (draw them from 0.6 on, say); one that does not, ignores it. */
	volatile float hand_scan;	/* layer */
	/* The server window: a panel on the Setup wall listing the port's online servers, the map each is on and how many
	 * are playing.  The game asks its servers (GameSpy status, say) and writes what came back, srv_seq counted up
	 * each time; srv_n 0 shows no window. */
	volatile gof_s32 srv_n;		/* game: servers listed, 0 to GOF_SERVERS */
	volatile gof_s32 srv_seq;	/* game: counted up after each write of srv[] */
	gof_server srv[GOF_SERVERS];	/* game */
	/* The disc in the palm (his test220: "floating and spinning instead of my hands holding it"): where the game holds
	 * its disc, in the gun hand's grip space, its flat face along the pose's local y and its throw along local -z.
	 * Held, the layer draws it there, still; a slow let-go flies along its -z.  disc_fit_ok 0: in the grip, as it is. */
	gof_pose disc_fit;		/* game, with range_disc */
	volatile gof_s32 disc_fit_ok;	/* game: 1 disc_fit holds */
	/* The game draws its own hands in the room (Tron's gloves, his test220): the layer leaves out its controller
	 * models, in the room and in the scan (the band still passes), and a touch on the light panels is at the
	 * fingertip of a hand where a hand is drawn, not at the controller's middle. */
	volatile gof_s32 game_hands;	/* game: 1 it draws its hands in the room */
	/* The player's name, written in light over the doorway, facing the room (seen as they leave): the game's own
	 * multiplayer name, written once before the room opens.  "" none drawn. */
	char player_name[32];		/* game */
	/* The scoreboard wall (round 3): rows of light high on the back wall, over the stations, what the player has done
	 * as the game keeps it (best range score, matches played, points won, Light Cycles wins).  The game writes the
	 * rows, stat_seq counted up after each write; stat_n 0 draws no wall.  range_best is the layer's: the best range
	 * score this visit (0 at each room open), for the game to keep the all-time best. */
	volatile gof_s32 stat_n;	/* game: rows, 0 to GOF_STATS */
	gof_stat stat[GOF_STATS];	/* game */
	volatile gof_s32 stat_seq;	/* game: counted up after each write of stat[] */
	volatile gof_s32 range_best;	/* layer: the best range score this visit */
	/* Byte by the door (round 3, room_style 1): he floats beside the doorway, turned to the player.  The layer cues
	 * him, byte_cue_seq counted up after byte_cue is written: 1 the room has built round the player (arrived), 2 the
	 * player came near the door (again after walking off), 3 they stepped through it; 4 the disc lesson begins, 5 it is
	 * done (range_lesson).  The game plays Byte's own line
	 * for each.  His model: byte.gdm and byte.png in the level file's folder (gof_console.h, gof_console_parse_model:
	 * metres, his middle at 0, +y up, +z his front, within 3 m), read at each room open; none there yet, a shape of
	 * light. */
	volatile gof_s32 byte_cue;	/* layer: 1 arrived, 2 near the door, 3 stepped through, 4 lesson begins, 5 lesson done */
	volatile gof_s32 byte_cue_seq;	/* layer */
	/* The Recognizer flyover (round 3, room_style 1): a skylight in the arena's ceiling, and every 40 to 90 s a
	 * Recognizer passes over it, about 10 m above the roof, 13 s from first sight to gone.  flyover_seq is counted up
	 * as each pass starts: the game plays the Recognizer's own sound.  Its model: recognizer.gdm and .png in the level
	 * file's folder (as byte.gdm; within 60 m of its middle, +z the way it flies); none there yet, an arch of light. */
	volatile gof_s32 flyover_seq;	/* layer */
	/* Server doors (round 3, room_style 1): the server window becomes doors along the Setup wall, one for each of the
	 * first three srv[] (the game names them: Disc Arena, Team Derez, Light Cycles), each with its name, map and live
	 * count glowing over it.  A server with max_players 0 is shut (dim, no way through).  Walking through one: the
	 * layer writes door_server (1-based into srv[]) and counts door_server_seq up, and the room closes a beat later, as
	 * the main doorway does; the game joins that server.  The main doorway stays as it is. */
	volatile gof_s32 door_server;	/* layer: 1..3, 0 none */
	volatile gof_s32 door_server_seq;	/* layer */
	/* The color mirror (round 3, room_style 1): seven swatches of light in a column beside the mirror, the team
	 * colors in this order: 0 blue, 1 red, 2 yellow, 3 green, 4 orange, 5 purple, 6 white.  A touch on one writes
	 * suit_color and counts suit_color_seq up; the game sets its gloves' glow and the player's multiplayer color.  The
	 * swatch in use is ringed: the game's suit_color_now, read at each room open, then the last touched.  The game
	 * draws its gloves in the glass as it already may (mirror_hands). */
	volatile gof_s32 suit_color;	/* layer: 0..6 */
	volatile gof_s32 suit_color_seq;	/* layer */
	volatile gof_s32 suit_color_now;	/* game: the color in use, 0..6 */
	/* The archive gallery (round 3, room_style 1): framed pictures on the back wall, the range's half, filling from the
	 * bottom row up, eight to a row: the game's archive bins.  Picture k is archive\NN.png in the level file's folder,
	 * NN = k + 1 with two digits (01.png for archive_found[0]); one not found yet shows locked.  Pointing at a found
	 * one shows it large over the gallery.  The layer reads the pictures at each room open and again when archive_seq
	 * changes. */
	volatile gof_s32 archive_n;	/* game: pictures in all, 0 to GOF_ARCHIVE; 0 no gallery */
	volatile gof_s32 archive_found[GOF_ARCHIVE];	/* game: 1 found */
	volatile gof_s32 archive_seq;	/* game: counted up after archive_found[] or the pictures change */
	/* The weapon wall (round 3, room_style 1): the player's unlocked weapons on lit stands along the mirror's wall,
	 * behind the glass, two rows of eight (weapon k: row k / 8, column k % 8).  A grip squeeze at one picks it up in
	 * that hand; a squeeze at its own stand puts it back, at another stand swaps.  Held, it is drawn at the hand's grip
	 * times weap_fit[k] (weap_fit_ok[k] 0: a little out along the grip).  A disc weapon (weap_disc[k] 1) throws as the
	 * range's disc does, in the lane; the others fire a bolt of light along the hand's aim on each trigger pull, anywhere,
	 * that derezzes the cutouts it meets.  Each throw or shot counts weap_fire_seq up with the held weapon in weap_held
	 * (1-based, 0 none): the game plays that weapon's own sound.  Models: wNN.gdm and .png in the level file's folder,
	 * NN = k + 1 in two digits (w01 is weapon 0): metres, +y up, -z the way it fires or throws, the model's frame what
	 * weap_fit places, within 1.5 m (as byte.gdm); none there yet, a shape of light.  Read at each room open. */
	volatile gof_s32 weap_unlocked[GOF_WEAPONS];	/* game: 1 on the wall */
	volatile gof_s32 weap_disc[GOF_WEAPONS];	/* game: 1 thrown as the disc */
	char weap_name[GOF_WEAPONS][24];	/* game: under its stand */
	gof_pose weap_fit[GOF_WEAPONS];	/* game */
	volatile gof_s32 weap_fit_ok[GOF_WEAPONS];	/* game: 1 weap_fit[k] holds */
	volatile gof_s32 weap_held;	/* layer: the weapon in a hand, 1-based, 0 none */
	volatile gof_s32 weap_fire_seq;	/* layer: counted up on each throw or shot of the held weapon */
	/* The training duel (round 3, room_style 1): a floating pad in the hall's middle and, near the far wall, a
	 * program's pad.  Stepping on the player's pad brings the program in; one point: hit him with the disc, or be hit
	 * by his.  He throws every 2 to 4 s, aimed at the player with some miss, at half the game's speed, glowing for
	 * 0.7 s before each throw; a grip held blocks (Jet's block: no throw while blocking).  Stepping off ends it with no
	 * result.  At the end the layer writes duel_result and counts duel_seq up: the game plays the derez sound and the
	 * scoreboard counts it.  His model: program.gdm and .png in the level file's folder (as byte.gdm; his feet at 0,
	 * +y up, +z his front, within 3 m); none there yet, a figure of light. */
	volatile gof_s32 duel_result;	/* layer: 1 won, 2 lost */
	volatile gof_s32 duel_seq;	/* layer */
	/* The light cycle lap (round 3, room_style 1): a cycle on a stand in the hall; grabbing its baton (a grip at it)
	 * takes the player onto a grid of its own, the cycle under them, for one lap round the grid's middle and back over
	 * the start line, leaving a trail of light.  Its own trail or the grid's edge derezzes them.  Then back at the
	 * stand.  At the end the layer writes lap_result (1 a lap, 2 derezzed) and lap_ms (the lap's time, 0 when
	 * derezzed), and counts lap_seq up; the game plays DEREZ_01 on a lap_seq with lap_result 2, cycle_rezin as
	 * lap_riding goes 1, CycleCruise while it is 1, CycleTurn on each lap_turn_seq, and keeps the best lap.  The
	 * controls are Tron VR's own: 90 degree turns by the left stick (past 0.5), handlebars (both grips, tilted past 20
	 * degrees, right hand down turns right) or a lean (15 cm); left stick up speeds up, down brakes; a turn costs 45%
	 * of the speed; riding near the trail speeds it.  Its model: cycle.gdm and .png in the level file's folder (as
	 * byte.gdm; on its wheels at 0, +y up, -z ahead, within 5 m); none there yet, a cycle of light. */
	/* 4 Dec 2026, his word: the ride is cut (the layer's CYC_RIDE 0).  The cycle stands as a model; the layer still reads
	 * cycle.gdm again within a second of each write (its time to 100 ns, and its size).  The lap_* fields stay, never
	 * written. */
	volatile gof_s32 lap_ms;	/* layer */
	volatile gof_s32 lap_result;	/* layer: 1 a lap, 2 derezzed */
	volatile gof_s32 lap_seq;	/* layer */
	volatile gof_s32 lap_riding;	/* layer: 1 on the grid */
	volatile gof_s32 lap_turn_seq;	/* layer: counts each turn */
	/* (No new fields for these, his test228: each server door shows its match as a 3D window, the game's own stereo
	 * picture <level folder>/doors/<srv[k].name>-L.png and -R.png, the left to the left eye and the right to the
	 * right, cropped to the door; none there yet, a lit panel with the name.  Read at each room open and when a
	 * door's name changes.  His test231: before the pictures, each door is a doorway onto its match's own map, as the
	 * main doorway shows the level: <level folder>/doors/<srv[k].name>.bin, a GOFLEVEL file in level.bin's space
	 * (metres, the door's floor middle at 0, +x right as one faces the door, +y up, -z away), at most 16000 triangles
	 * past the door and 16 MB; read again when the file's time or size changes.  The duel's program throws progdisc.gdm and .png from the level's folder (as byte.gdm:
	 * the disc lying flat, its middle at 0, +y up, within 1 m); none there, a ring of light.) */
	/* The disc range's sounds (his test232: "put effort into the firing range"), each counted up by the layer as it
	 * happens; the game plays its own: DiscThrow, the ricochet, catch1, a hit, DEREZ_01.  (His call: the duel is gone;
	 * duel_* stay, unused.  The range's targets are the game's programs, program.gdm, once it is there.) */
	volatile gof_s32 disc_throw_seq;	/* layer: the disc thrown */
	volatile gof_s32 disc_bounce_seq;	/* layer: off a wall, floor or ceiling */
	volatile gof_s32 disc_catch_seq;	/* layer: back in the hand */
	volatile gof_s32 range_hit_seq;		/* layer: a target hit (the disc or a weapon's bolt) */
	volatile gof_s32 range_derez_seq;	/* layer: a target derezzed by that hit */
	/* Flynn's Arcade (his ask 2 Dec 2026: "a little arcade section in the Holodeck with those arcade cabinets that are
	 * fully playable games inside of them, and a 'Flynn's Arcade' area").  A room past the far wall, through a doorway
	 * beside the game's own; arcade_n cabinets (0: no arcade, no doorway) in a row along its back wall.  The games run
	 * in the game's process; cabinet k's picture (k 0-based) is the named section "Local\GameOrDie.Arcade.<pid>.<k>":
	 * the header of arcade_plug.h (magic 'ARCS', width, height, seq, running, name[32], reserved[4]) then width x
	 * height pixels, rows top to bottom, bytes R G B A, at most 1024 x 1024; the layer copies it when seq has changed.
	 * A cabinet's model: arcade/cabNN.gdm and .png in the level file's folder (NN from 01; as byte.gdm: metres, +y up,
	 * its middle on the floor at 0, its front toward -z, within 3 m), and its screen in arcade/cabNN.txt, one line:
	 * "screen" then twelve numbers, the corners top left, top right, bottom right, bottom left as the player sees
	 * them, x y z each, in the model's frame.  None there: a cabinet of light with arcade_name on its marquee.  The
	 * sign over the doorway: arcade/flynns.gdm and .png (its middle at 0, its front toward -z, within 6 m), else
	 * FLYNN'S in neon.  The room's inside (his ask 2 Dec 2026: "an old brick wall look" and the black-light carpet):
	 * arcade/room.gdm and .png, one model of the whole inside in the same frame: its middle on the floor at 0, the
	 * doorway's wall toward -z, +x the left of someone walking in.  The room is 5.8 wide (x -2.9 .. 2.9), 5 deep (z
	 * -2.5 .. 2.5), 3 tall, the doorway 1.2 wide and 2.2 tall in the middle of the -z wall (his test259: 1.8 by 2.4 was "a bit too tall and wide"); nothing of the model
	 * nearer the hall than z -2.45 except the doorway's own reveal (x within 0.6, back to z -2.49), or it shows
	 * through the hall's wall.  Cabinet k of n (k from 1) stands with its middle at x ((n + 1) / 2 - k) * 0.70, z
	 * 2.01.  Its texture is drawn once over, 0 .. 1 (not tiled), unlit, solid; none there: plain dark walls.  All
	 * read again at each room open when their files have changed.
	 * The player stands at a cabinet (arcade_at); A or B there takes its controls (arcade_play: the sticks no longer
	 * walk or turn), Y or a step away lets go.  While arcade_play is not 0 the layer writes the controls every frame
	 * and counts arcade_seq up: arcade_buttons are arcade_plug.h's ARC_* bits held now (B = ARC_COIN 0x01, A =
	 * ARC_START1 0x02, X = ARC_START2 0x04, right trigger = ARC_FIRE 0x08, left trigger = ARC_B2 0x10, right grip =
	 * ARC_B3 0x20, left grip = ARC_B4 0x40, and the stick past half way as ARC_UP 0x100, DOWN 0x200, LEFT 0x400,
	 * RIGHT 0x800); arcade_stick is the RIGHT stick (x right, y up, -1..1); arcade_dial is the spinner as a RUNNING
	 * TOTAL in turns, clockwise positive (the LEFT stick's x, 1.5 turns a second at full; his test289: the hands are on them that way round): the host takes the
	 * difference since it last looked, so nothing is lost between its frames and the room's. */
	volatile gof_s32 arcade_n;				/* game: cabinets, 0 none */
	char arcade_name[GOF_ARCADE_CABS][32];			/* game: each one's name */
	volatile gof_s32 arcade_model[GOF_ARCADE_CABS];		/* game: 1 its cabNN.gdm is written */
	volatile gof_s32 arcade_at;				/* layer: the cabinet the player stands at, 1-based, 0 none */
	volatile gof_s32 arcade_play;				/* layer: the cabinet whose controls the player has, 1-based, 0 none */
	volatile gof_s32 arcade_buttons;			/* layer: ARC_* held now */
	volatile float arcade_stick[2];				/* layer */
	volatile float arcade_dial;				/* layer: turns, a running total */
	volatile gof_s32 arcade_seq;				/* layer: counted up with each frame's controls */
	/* The room's own props (his overnight ask 2 Dec 2026: a jukebox, a high-score board, the door to Flynn's office,
	 * a change machine, a pay phone...), which the game models into arcade/room.gdm and brings to life itself:
	 * - arcade_inside: 1 while the player's head is in the arcade's room (its music there, faded in the hall).
	 * - Extra screens: arcade/panelNN.txt (NN 01 .. 04), one line "screen" and twelve numbers as cabNN.txt but in the
	 *   ROOM model's frame; panel k's picture (k 0-based) is the section "Local\GameOrDie.Arcade.<pid>.p<k>", the
	 *   same header; drawn solid at those corners, no light added round it.
	 * - Places to press: arcade/spots.txt, up to 16 lines "name x y z radius" (name one word, the rest metres in the
	 *   room model's frame).  arcade_spot is the place a hand is in now (1-based in the file's order, 0 none);
	 *   when that hand's trigger or A is pressed there, arcade_spot_hit is that place and arcade_spot_seq counts
	 *   up.  None while a cabinet's controls are held (arcade_play).
	 * And in cabNN.txt a second line "blend add": that cabinet's picture adds its light to the model behind it
	 * (Discs of Tron's half-mirror: the backdrop shows through the picture's black). */
	volatile gof_s32 arcade_inside;				/* layer */
	volatile gof_s32 arcade_spot;				/* layer: 1-based, 0 none */
	volatile gof_s32 arcade_spot_hit;			/* layer: the place of the last press, 1-based */
	volatile gof_s32 arcade_spot_seq;			/* layer: counted up at each press in a place */
	/* The disc range as a game (his ask 2 Dec 2026: "after they have been up for a moment they should turn into the
	 * real enemies and come alive and walk toward the player.  There is no timer or button to start, no
	 * objectives").  With range_disc, the game's card[], card_shoot[], round[] and rank_name are read as on any range.
	 * - The start: with round_n above 0 the lane is quiet, and a tile of light stands across it for each round (its
	 *   name, its goal, the best score and rank).  The disc thrown through a tile, or a hand put to it, starts that
	 *   round: a count of three, then its cards for round[].seconds (0: no clock, it runs until the lives are gone),
	 *   then its boss, then the result, with the tiles back.  round_goal is each round's one line (two short lines
	 *   on the tile, one over the lane at the count).  The bests are kept in the player's file.
	 * - Coming alive: card_alive_after is each row's seconds standing as a card before it turns into the game's own
	 *   figure and walks to the player (0: never of itself; a GOF_MOVE_WALK row with 0 does so after 1.2 s, and a row that
	 *   shoots comes alive for its first shot, as before).  It walks at the row's speed, or with none at its figure's
	 *   own pace.  At the player's reach it swings: hit it while it swings, or a life is lost.  A row of card_shoot
	 *   throws: a red disc (progdisc.gdm) that flies at the head at 6 m/s in a ring of red light, to be stepped or ducked away from; one that
	 *   lands costs a life, and for 1.5 s after it nothing else lands (his test248).  Three lives; the third ends the round, its score kept.  A throw hits one target: the
	 *   disc takes one of that row's `hits` (a row with hits 0 derezzes at once), stops there and comes straight
	 *   home, hitting nothing on its way back (his test247), so a row's hits are throws.
	 * - The figures: figures/figNN.gda and figNN.png in the level file's folder, NN the row of card[] counted from
	 *   01, the format in core/gof_figure.h (GODANIM1; at most 30000 corners' places, 1500000 places over all its
	 *   frames, everything within 4 m of its feet).  "rise" plays once as it comes alive (it stands while it does),
	 *   "walk" by the metres it has walked (metres_per_loop: its feet stay planted at any speed), "throw" or "swing"
	 *   over its attack (the thrown disc leaves 0.6 of the way through), "idle" otherwise.  Drawn at the card's
	 *   height over 1.81, as program.gdm.  None there: the card stays the program and slides.
	 * The sounds are the game's, on these counts.  cut[], cut_show, cut_row, cut_kind, cut_alive, cut_wh, cut_n,
	 * range_score, range_best, range_streak, range_mult, round_on, round_state, round_left_ms, round_rank,
	 * round_best, round_ends, bolt_fired, bolt_hits, hit[], hit_seq, best_round, best_score, best_rank and best_seq
	 * are written on a disc range too. */
	float card_alive_after[GOF_CARD_ROWS];			/* game: per row of card[], seconds; 0 never */
	char round_goal[GOF_ROUNDS][48];			/* game: per row of round[], its one line; "" none */
	volatile gof_s32 range_alive_seq;			/* layer: counted up as a card comes alive */
	volatile gof_s32 range_reach_seq;			/* layer: counted up as one reaches the player and swings */
	volatile gof_s32 range_life_seq;			/* layer: counted up as a life is lost (a swing, or a thrown disc that landed) */
	volatile gof_s32 range_lives;				/* layer: lives left in the round running (3 .. 0); -1 no round */
	volatile gof_s32 round_start_seq;			/* layer: counted up as a round is started (round_on says which): its count begins */
	volatile gof_s32 round_count;				/* layer: the number the count shows now, 3 2 1; 0 not counting */
	volatile gof_s32 round_go_seq;				/* layer: counted up as the count ends and the round runs */
	volatile gof_s32 round_why;				/* layer: how the last round ended: 1 its time ran out, 2 its boss is down (or left), 3 the lives are gone, 4 the player left the lane (nothing kept) */
	/* The weapon wall's holograms (his ask 2 Dec 2026: "the weapon wall is basic shapes. Can we make simple hologram
	 * type versions for it and then the regular weapon when it gets earned?").  weap_holo[k] 1: weapon k is not earned
	 * yet, and its stand shows a hologram of it: light that adds to what is behind it, in the room's line color,
	 * brighter at its edges, lines of light drifting up it, a flicker, a cone of light up from its plate, turning as
	 * the real ones do, and under its name FIND IT IN THE GAME.  A hologram cannot be taken: a grip at it is a soft
	 * buzz and counts weap_holo_seq up, nothing more (whatever weap_unlocked[k] says).  Its model: holo/hNN.gdm in the
	 * level file's folder (NN = k + 1 in two digits; GODPANL1 as wNN.gdm, within 0.75 m; at most 3000 triangles for
	 * the edge light) with one picture for them all, holo/holo.png, tinted, never shown plain; none there: wNN.gdm in
	 * light, else the shape of light.  Read at each room open.  When weap_holo[k] goes back to 0 (the weapon earned,
	 * its wNN.gdm written), the next time the player is near that stand the hologram gives way to the real weapon over
	 * a second and a half, and weap_rez_seq counts up with the weapon in weap_rez_k (1-based): the game plays a sound. */
	volatile gof_s32 weap_holo[GOF_WEAPONS];		/* game: 1 not earned yet: its hologram */
	volatile gof_s32 weap_holo_seq;				/* layer: counted up on a grip at a hologram (nothing is taken) */
	volatile gof_s32 weap_rez_seq;				/* layer: counted up as an earned weapon takes its hologram's place */
	volatile gof_s32 weap_rez_k;				/* layer: which, 1-based; 0 none yet */
	/* Solid hands in the room (features skill 23.22; his words 2 Dec 2026: "the hands do not have collision in the
	 * Holodeck").  The room's solid things are the layer's, so the layer says where each bare hand must be drawn.
	 * Solid: the floor, the hall's four walls (the mirror's glass with them; open at the game's doorway, the servers'
	 * doors and the arcade's doorway), the wall between Setup and the range (open at its gate), and the arcade: its
	 * room and every cabinet, by their own models' triangles (plain walls and boxes where there is no model).  Not
	 * solid: the stations and what is on them (the console's levers, the lectern, the weapons' stands, the boards),
	 * which hands are meant to reach into.
	 * room_hand_hold[h] (0 left, 1 right) is the grip pose to draw that hand at, in the space of the game's projection
	 * layer (as rack[] and cut[]: the walk and the turn are in it): the tracked grip, moved out of whatever it is in
	 * and no further, its turn left as tracked.  room_hand_push[h] is the same thing as a move: add it to wherever the
	 * game draws that hand.  room_hand_touch[h] is 1 while the hand is held on a surface: buzz on its 0 to 1.  The
	 * hand is a ball of 6 cm, 4 cm along the grip's -z; past 25 cm from the real hand it lets go and is the real hand
	 * again until that is back in the open on the player's side.  His rule, 2 Dec 2026 ("All VR hands have collision
	 * and don't pass through walls, and all weapons in hands have collision and don't pass through walls"; no option): a
	 * hand that holds something is solid too, WITH the thing in it: a weapon from the wall (its model, out to its far
	 * end), the disc in the lane, a gun on the range (out to its muzzle), a token or a can.  Hand and thing are held off
	 * as one, by the one move: what is the layer's is drawn, thrown and fired from there (prop_held_pose has it too);
	 * the game adds room_hand_push[h] to anything of its own in that hand (its gun's picture; the range's shots already
	 * leave from the moved muzzle).  Left alone (hold the tracked grip, push 0, touch 0): the hand under the Game Tome
	 * (its book is another layer's) and both hands while a cabinet is played.
	 * A game takes this up by writing room_hand_held 1 once it draws its hands at room_hand_hold and adds room_hand_push
	 * to its own things in a hand.  Until it does, a hand that holds something is left alone as it always was, so a game
	 * that draws its own gun never has its shots leave from anywhere but that gun.
	 * room_hand_solid is 1 while the layer fills these (the room shows and its solids are built); 0: leave them unread. */
	gof_pose room_hand_hold[2];				/* layer */
	float room_hand_push[2][3];				/* layer: metres, the game's projection layer's space */
	volatile gof_s32 room_hand_touch[2];			/* layer: 1 held on a surface */
	volatile gof_s32 room_hand_solid;			/* layer: 1 the three above are filled this frame */
	/* The arcade's props (his go 2 Dec 2026: "Physical items like arcade tokens that get put into the machines, soda
	 * cans? Maybe Tron Posters and Identity discs ... The jukebox ... Maybe we can make it interactable?").  The game
	 * says what stands where in arcade/props.txt beside room.gdm: core/gof_prop.h has every line of it.  Each prop
	 * is a model of its own with its own picture, arcade/<model>.gdm and .png (+y up, metres, within 3 m of its
	 * middle), read at each room open and again when its files have changed; the layer draws them (as the cabinets:
	 * unlit, solid) and they are solid to bare hands.
	 * - static: drawn where it is put (a poster, the wall's frames).
	 * - jukebox: its buttons are balls in its model's frame.  A fingertip into one is a press: no trigger, and it
	 *   must come well out before it counts again.  The fingertip is 11 cm along the grip's -z and 1 cm under it
	 *   (a hand held out; the layer has no fingers).  The layer buzzes that hand and says so in prop_ev
	 *   (GOF_PROP_EV_JUKE, a = the button); the game plays or stops what it likes and lights the buttons' lamps:
	 *   juke_lit bit k-1 lights button k's lamp (its card's corners in the file), a warm light added over it.
	 * - token: the cup's tokens lie in it.  A grip squeezed with the palm or the fingertips within 10 cm of one takes
	 *   it (the nearest): it sits at the fingertips.  Let go within 3 cm of a cabinet's coin slot (cabNN.txt, a
	 *   line "slot x y z r": a ball in the CABINET model's frame), or pushed to within 3 cm of the slot's middle,
	 *   it is a coin for that cabinet (GOF_PROP_EV_COIN: the game gives the cabinet its coin and plays the clink)
	 *   and the token is back in the cup.  Let go anywhere else it flies on at the hand's speed (12 m/s at most),
	 *   falls and bounces off the room's solid things; three seconds after it lies still it is back in the cup.
	 * - can: taken the same way, held in the fist.  Its middle within 13 cm of the mouth is a sip
	 *   (GOF_PROP_EV_SIP), once a raise (25 cm away before the next).  Let go, it is thrown as a token is and
	 *   lies on its side; ten seconds after it lies still it is back on its shelf.
	 * - trash (his words, test267: "We want it to just drop through the hoop, into the trash and just stay in the
	 *   trash can"): a bin, up to four.  A can whose middle comes into the line's column (let go there, or falling
	 *   in) is in the bin (GOF_PROP_EV_TRASH, b = which line) and STAYS: it falls to the bin's floor (y - h) or
	 *   onto the cans before it and lies there, drawn, kept inside the column whatever the bin's model is made of.
	 *   It is not back on its shelf of itself: a hand can take it out again, and every can is on its shelf when
	 *   the room is next opened.
	 * - hoop: a ring lying flat, "hoop x y z r h", up to two.  A can whose middle falls down through it (within r)
	 *   is told (GOF_PROP_EV_HOOP, b = which line) and falls on.  h is its net's length (0: no net, nothing else
	 *   happens): through the net the can is not stopped by the room's solid things (the net's strands in the
	 *   model), it keeps a tenth of its speed across and no more than 3 m/s down, the net narrows to half the
	 *   ring and lets it out straight down.  A bin's trash line standing under it (its r not less than half the
	 *   hoop's) then has it every time.
	 * - A thing that meets something at 0.6 m/s or faster knocks (GOF_PROP_EV_KNOCK, b = how hard, 100 at 6 m/s);
	 *   prop_kind says what each prop is, for the sound.  A hand holding a prop is never stopped by the room's
	 *   solid things, and takes nothing else.
	 * - handset (his pick 5 Dec 2026, "Lift and listen"): the pay phone's handset, one.  Taken as a can is, it sits
	 *   in the fist (its ear end, the model's +y end, toward the thumb).  Off its hook it says so (GOF_PROP_EV_LIFT,
	 *   after GOF_PROP_EV_TAKE); its ear end within 12 cm of either ear is GOF_PROP_EV_EAR, once a raise (25 cm
	 *   from both before the next).  Let go with its middle within 8 cm of its hook it is hung up
	 *   (GOF_PROP_EV_HANG).  Let go anywhere else it dangles on its cord (GOF_PROP_EV_LET_GO) and is hung up a
	 *   second later (GOF_PROP_EV_HANG, hand -1).  Pulled 25 cm farther than its cord goes, it leaves the hand.
	 *   The layer draws the cord, from where it leaves the phone to the model's -y end.
	 * - hold: the first one given for a kind serves every prop of that kind.
	 * - disc: read and kept, not drawn yet (the next drop).
	 * prop_ev is a ring of the last GOF_PROP_EVS things that happened: event n (counted from 1) is
	 * prop_ev[(n - 1) % GOF_PROP_EVS], and prop_ev_seq is how many there have been: the game reads on from the last
	 * count it saw.  Props are numbered from 1 in the file's order, each token of a cup its own number.  Every sound
	 * is the game's.  prop_held is the prop in each hand (0 none).  prop_n is how many props
	 * the file gave, 0 none (no file, or no arcade).
	 * A prop in a hand the game draws (his words, test267: "I grabbed the soda can, it's in my hand, but my hand is
	 * visible over the can"): where the game draws its own hands over the room (game_hands 1) the layer's picture
	 * of a held prop is always behind them.  So the game may draw it itself, with its hands and their depth: it
	 * sets prop_held_own 1 and the layer leaves a prop out of its picture while it is in a hand.  While
	 * prop_held[h] is not 0, prop_held_pose[h] is that prop's MODEL frame (the model's points go through it as they
	 * are, metres, no scale) in the space of the game's projection layer (as room_hand_hold), and
	 * prop_held_model[h] is its model's name (arcade/<name>.gdm and .png); "" while the hand holds none. */
	gof_prop_ev prop_ev[GOF_PROP_EVS];			/* layer */
	volatile gof_s32 prop_ev_seq;				/* layer: events so far */
	volatile gof_s32 juke_lit;				/* game: bit k-1 lights button k's lamp */
	volatile gof_s32 prop_held[2];				/* layer: the prop in the left, the right hand; 0 none */
	volatile gof_s32 prop_n;				/* layer: props read, 0 none */
	volatile gof_s32 prop_kind[GOF_PROP_MAX];		/* layer: what prop k+1 is: 1 token, 2 disc, 3 can, 4 static, 5 the jukebox, 6 the handset; 0 none */
	gof_pose prop_held_pose[2];				/* layer: the held prop's model frame, the game's projection layer's space */
	char prop_held_model[2][GOF_PROP_MODEL_LEN];		/* layer: its model's name, "" none */
	volatile gof_s32 prop_held_own;				/* game: 1 it draws a prop that is in a hand */
	volatile gof_s32 room_hand_held;				/* game: 1 it moves its hands and what it draws in them by room_hand_push */
	/* A played cabinet's own controls (his test291, 3 Dec 2026: "it also keeps the straight joystick too, so there are
	 * two joysticks when I move").  A game that draws the played cabinet's stick and spinner itself, in its hands,
	 * gives each cabinet up to two boxes in its model's own frame (metres: low x y z, then high x y z; high not above
	 * low: none) and writes arcade_ctl_own 1.  While that cabinet is played (arcade_play) the layer leaves out of its
	 * picture every triangle of the cabinet's model with all three corners inside one of its boxes; the whole model is
	 * back the frame its controls are let go. */
	float arcade_ctl_box[GOF_ARCADE_CABS][2][6];			/* game */
	volatile gof_s32 arcade_ctl_own;				/* game: 1 it draws the played cabinet's controls in those boxes */
	/* The disc lesson (Tron 2.0 VR's ask for his words, 4 Dec 2026: a little tutorial at the firing range "teaching
	 * people how to throw and catch physically before it unlocks the other firing range activities").  With range_disc
	 * and range_lesson 1, while range_lesson_done is not 1 the range's tiles (round[]) and its free play wait: a sign by
	 * the lane says START HERE / Learn to throw and catch, and each tile says FINISH THE DISC LESSON FIRST and starts
	 * nothing.  In the lane the lesson runs a step at a time on a board with a check for each: THROW (2 throws that
	 * leave the hand, one close cutout), CATCH (3 catches), HIT (3 cutouts hit, three standing).  Nothing comes alive or
	 * shoots while it runs.  At the end "LESSON DONE: THE RANGE IS OPEN", the tiles flash and open, and the layer writes
	 * range_lesson_done 1.  range_lesson_step is the step on (0 not begun, 1 throw, 2 catch, 3 hit, 4 done) and
	 * range_lesson_seq is counted up after it is written: as the lesson begins and as each step is checked off, the
	 * last with step 4 and range_lesson_done already 1 (save it then, and play the chime).  The game writes
	 * range_lesson_done from its save at each room open; progress short of the end is not kept past the room.  byte_cue
	 * 4 as the lesson begins, 5 as it is done. */
	volatile gof_s32 range_lesson;		/* game: 1 this disc range opens only after the lesson */
	volatile gof_s32 range_lesson_done;	/* game from its save at room open; the layer writes 1 as the lesson ends */
	volatile gof_s32 range_lesson_step;	/* layer: 0 not begun, 1 throw, 2 catch, 3 hit, 4 done */
	volatile gof_s32 range_lesson_seq;	/* layer: counted up after range_lesson_step is written */
	/* Seated play in the room (Tron 2.0 VR's player, 8 Dec 2026: the console's Seated lever changed nothing in the
	 * Holodeck).  room_seated 1: the layer lifts the room's view, hands and all, so a seated head stands at a standing
	 * eye height (GOF_SEATED_EYE), measured when it is set and as the room opens; 0: the real height.  Written by the
	 * game every frame, from its own Seated setting. */
	volatile gof_s32 room_seated;	/* game: 1 seated play */
} gof_signal;

#define GOF_ROOM_NAME	"Holodeck"	/* the house's name for the room, everywhere a player reads it */

#endif
