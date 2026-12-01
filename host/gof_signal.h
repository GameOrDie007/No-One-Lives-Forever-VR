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
	long kind;			/* GOF_CARD_* */
	long hits;			/* hits that burst it */
	long points;			/* for the burst; an innocent: what a shot at it loses */
	long move;			/* GOF_MOVE_*: stands, darts side to side, rushes the player, slides from side to side
					 * and waits there, or stands a moment and then walks to the player */
	long weight;			/* how often it comes up, against the others; 0 = never of itself */
	float w, h;			/* its width and height, metres */
	float speed;			/* metres a second */
	char label[24];			/* a name to show over it, "" none */
	char taunt[48];			/* and a line under that */
} gof_card_row;

/* A hit at the range, told to the game so it can throw a hat or play a sound. */
#define GOF_RANGE_HITS		8
enum { GOF_ZONE_BODY = 0, GOF_ZONE_HEAD = 1 };

typedef struct gof_range_hit {
	long card;			/* the place, 0 .. GOF_CUTS - 1 */
	long zone;			/* GOF_ZONE_* */
	long burst;			/* 1 = this hit burst it */
	long points;			/* what it did to the score, less than 0 for an innocent */
	float x, y;			/* where on the card: metres from its bottom middle */
} gof_range_hit;

/* The Firing Range's rounds: folders on the bench.  The game names them and gives each its cards. */
#define GOF_ROUNDS		6
#define GOF_RANKS		4
enum { GOF_ROUND_IDLE = 0, GOF_ROUND_COUNT = 1, GOF_ROUND_RUN = 2, GOF_ROUND_BOSS = 3, GOF_ROUND_DONE = 4 };

typedef struct gof_round_row {
	char name[24];			/* on the folder and the card */
	float seconds;			/* on the clock */
	long boss;			/* the row of card[] that ends it, counted from 1; 0 none */
	long rows;			/* which rows of card[] come up, one bit each from bit 0; 0 = as in the free range */
	long rank_at[GOF_RANKS];	/* the score for each rank, lowest first */
} gof_round_row;

/* One line of the scoreboard from the game's server. */
#define GOF_BOARD_ROWS		18
#define GOF_BOARD_PLACES	3
typedef struct gof_board_row {
	long round;		/* index into round[] */
	long place;		/* 1 first */
	long score;
	long rank;		/* index into rank_name[], -1 none */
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
	long kind;			/* GOF_ITEM_*, 0 none */
	long state;			/* GOF_ITEM_HELD, _FLYING, _STUCK */
	float p[3];			/* room space, with the walk in it */
} gof_gear_out;

/* The Holodeck's settings as switches: one of the game's VR Options rows, as a lever on the console. */
#define GOF_SWITCHES		8
#define GOF_SWITCH_CHOICES	4
typedef struct gof_switch_row {
	char name[24];			/* game: the row's name as VR Options says it ("Turning"); "" no lever */
	char choice[GOF_SWITCH_CHOICES][16];	/* game: its choices ("Smooth", "Snap") */
	volatile long n;		/* game: how many choices, 2 to 4 */
	volatile long value;		/* game: the one in use now, 0 to n-1 (after a change too) */
} gof_switch_row;

typedef struct gof_blast_out {
	long kind;			/* GOF_BLAST_* */
	float p[3];
} gof_blast_out;

typedef struct gof_gun {
	char name[32];			/* the game: as the card shows it; also its key in the player's file */
	float muzzle[3];		/* the game: where shots leave (see above) */
	float shot[3];			/* the game: the way they go, unit length (see above) */
} gof_gun;

typedef struct gof_signal {
	unsigned magic;			/* the layer: GOF_SIGNAL_MAGIC */
	unsigned size;			/* the layer: sizeof(gof_signal) */
	volatile long ready;		/* the layer: 1 once the room can open in this session */
	volatile long seq;		/* the layer: odd while it writes the fits below, even when done */

	/* the game, once at start */
	char game[32];			/* short name, safe in a file name: the file is <save_dir>\<game>-calibration.txt */
	char save_dir[260];		/* beside the game's own settings; empty = beside the game's exe */
	long ngun;
	gof_gun gun[GOF_GUNS];

	/* the game, each frame */
	volatile long gun_in_hand;	/* index into gun[], -1 = none */
	volatile long left_handed;	/* the Leftorium: the gun is in the left hand */

	/* the game, from its Calibration page */
	volatile long open;		/* GOF_ROOM_HANDS (the Grip station) or GOF_ROOM_GUN (the range); the layer sets 0 when it takes it */
	volatile long reset;		/* 1 = Reset calibration; the layer sets 0 when done */

	/* the layer, each frame */
	volatile long room;		/* GOF_ROOM_CLOSED, or the step showing: it changes as the player walks */
	volatile long room_gun;		/* while room == GOF_ROOM_GUN: the gun the game puts in the hand */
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
	volatile long menu_sc[GOF_MENU_PANELS][2];	/* game: XrSwapchain lo, hi; 0, 0: none */
	volatile long ptr_on;		/* layer: the ray shows */
	volatile long ptr_panel;	/* layer: the menu_sc it lands on, -1: none */
	float ptr_px[2];		/* layer: where, in pixels of the panel's image rect, from its top left as shown */
	volatile long ptr_down;		/* layer: a press is held */
	volatile long clicks;		/* layer: counts the clicks (click_* written first) */
	volatile long click_panel;	/* layer: the last click's menu_sc */
	float click_px[2];		/* layer: and where: where it was pressed, not where it was let go */
	volatile long panel_reset;	/* game: 1 at a recenter: menus the player moved go back; layer: clears it */

	/* Holsters and the hand reload (features 23.1, 23.2).  The game says what its guns are and what
	 * the player has; the layer watches the body and the hands (the hip and the top of the shoulder on
	 * the gun side, the magazine pouch at the other hip), buzzes, shows a label by the hand, and asks
	 * the game to draw, put away or reload through the game's own calls.  The game draws the guns in
	 * the holsters and the fresh magazine in the hand, where the layer says.  With hol_on 0 the layer
	 * does none of it.  An ask is counted: the game acts when the count moves, then answers. */
	volatile long hol_on;		/* game, each frame: holsters on and in play (not paused, dead, in a menu) */
	volatile long reload_mode;	/* game: 0 the button only (no pouch), 1 full by hand, 2 one grab at the pouch */
	volatile long seated_lift_mm;	/* game: the Seated reach row, millimetres up */
	volatile long two_handed;	/* game: the gun hand holds the gun with both hands (its grip is not a draw) */
	volatile long held_pair;	/* game: gun_in_hand is a pair, one in each hand */
	volatile long gun_kind[GOF_GUNS];	/* game, once: 0 on no holster, 1 the hip (one-handed), 2 the shoulder (two-handed) */
	volatile long gun_have[GOF_GUNS];	/* game, each frame: bits 1 owned, 2 has ammo, 4 the pair owned too */
	float gun_well[GOF_GUNS][3];	/* game, once: the magazine well, as gun[].muzzle (0, 0, 0: none) */
	volatile long pouch_kind;	/* game, each frame: what the pouch gives for gun_in_hand: 0 nothing (it keeps the
					 * game's reload), 1 a magazine, 2 a speedloader, 3 a shell */
	volatile long pouch_reserve;	/* game: rounds left to load */
	volatile long mag_out;		/* game: the gun's magazine is out or it is dry (a pull clicks) */
	volatile long hol_latch[2];	/* layer, by controller (0 left, 1 right): this grip press is the holsters': ignore it */
	volatile long hol_ask;		/* layer: counts the asks (what, gun and pair written first) */
	volatile long hol_ask_what;	/* layer: 1 draw, 2 put away (bare hands) */
	volatile long hol_ask_gun;	/* layer: the gun to draw (index into gun[]) */
	volatile long hol_ask_pair;	/* layer: draw it as a pair */
	volatile long hol_answered;	/* game: hol_ask once acted on */
	volatile long hol_answer;	/* game: 1 done, 0 refused (it would not switch now) */
	volatile long reload_ask;	/* layer: counts "the fresh magazine went in: run your reload" */
	volatile long reload_answered;	/* game: reload_ask once done */
	volatile long reload_answer;	/* game: 1 reloaded, 0 nothing to load, -1 no ammo */
	volatile long hol_gun[2];	/* layer: what the hip and the shoulder hold now, -1 empty: draw them on the body */
	volatile long hol_gun_pair;	/* layer: the hip holds a pair */
	volatile long hol_glow;		/* layer: bits 1 the hip, 2 the shoulder, 4 the pouch: a hand is in reach (glow it) */
	volatile long mag_held;		/* layer: the off hand holds a fresh 1 magazine, 2 speedloader, 3 shell; 0 nothing */
	volatile long hol_place_ok;	/* layer: 1 once hol_place holds the body's places */
	gof_pose hol_place[3];		/* layer: the hip, the shoulder, the pouch, turned with the body (x its right, y up,
					 * -z ahead), in the space of the game's projection layer */

	/* The wrist HUD (features 23.8).  A display on the cut end of each hand, drawn by the layer on
	 * top: the off hand's shows health and armor, the gun hand's ammo and the rest (the Leftorium
	 * swaps them with the gun).  It shows when the wrist is turned to the eyes, like a watch, and
	 * fades as it turns away; the numbers turn to stay upright.  The game says where its hand's
	 * end is and fills in its numbers.  With wrist_on 0 the layer draws nothing. */
	volatile long wrist_on;		/* game, each frame: show it (on by default with our hands; off in menus, the room) */
	gof_pose wrist_end[2];		/* game, by controller: the end's face, as the game's own hand placement (the
					 * hand is drawn at grip * hand[] * that): +z out of the end, away from the
					 * fingers; +y toward the back of the hand.  A zero quaternion: no display */
	float wrist_size[2][2];		/* game, by controller: the face's width (along x) and height, metres */
	volatile long wrist_shape[2];	/* game, by controller: 0 round (a ring), 1 a plate (a blocky wrist: the bar
					 * along its bottom edge) */
	volatile long wrist_bar[2];	/* game, by role (0 the off hand, 1 the gun hand): the ring, per mille; -1 none */
	volatile long wrist_big[2];	/* game, by role: the big number; -1 none */
	volatile long wrist_small[2];	/* game, by role: the small number under it; -1 none */
	volatile long wrist_big_mark[2];	/* game, by role: the mark beside each: 0 none, 1 cross (health), */
	volatile long wrist_small_mark[2];	/* 2 shield (armor), 3 bullet, 4 grenade, 5 key, 6 fuel */
	volatile long wrist_sc[2][2];	/* game, by role: its own picture (lo, hi XrSwapchain) shown in place of ours,
					 * for a game whose own HUD art is iconic; 0, 0: ours.  It shows while the
					 * wrist is turned well to the eyes (it cannot fade: the picture is the game's) */
	volatile long wrist_sc_px[2][2];	/* game, by role: that picture's width and height, pixels */
	volatile long wrist_look[2];	/* layer, by role: how far the wrist is turned to the eyes, per mille */

	/* Climbing by hand (features 23.10), only where the game already climbs.  The game says when a
	 * hand is within 12 cm of something it climbs (its own ladder, ledge or rope: never a surface we
	 * pick).  A fresh grip press there holds on (a pulse); while held the player moves opposite to
	 * the hand, 1:1, the newest grab leading.  The game runs that movement through its own climb or
	 * ladder state (its speed limits, scripts, falls, top-out and the bounded room-scale carry), and
	 * its own fall or ladder hold when the last hand lets go.  The button and stick climb stay. */
	volatile long climb_on;		/* game, each frame: climbing by hand now (in play, not dead, not in a menu) */
	volatile long climb_near[2];	/* game, by controller: this hand is within 12 cm of something the game climbs */
	volatile long climb_held;	/* layer: bits 1 the left hand holds on, 2 the right (their grips are the climb's) */
	volatile long climb_lead;	/* layer: the controller whose pull moves the player, -1 none */
	volatile long climb_grabs;	/* layer: counts the catches (a game may play its own grab sound) */
	volatile long climb_seq;	/* layer: odd while it writes climb_total, even when done */
	float climb_total[3];		/* layer: the player's climb movement so far, metres, in the space of the game's
					 * projection layer: apply the change since you last read it */

	/* Controller vibration (features 11).  The game says what happened, read from the result (ammo
	 * spent, health lost, a hit landed), never from weapon code; the layer plays the house pattern
	 * for it, stacked by taking the strongest (never the sum), at the player's strength, on the
	 * right hand for the Leftorium.  The layer's own buzzes (holsters, climbing) go the same way. */
	volatile long haptic_strength;	/* game: the VR Options row: 0 Normal (also when never set), 1 Off, 2 Low, 3 High */
	volatile long haptic_log;	/* game: 1 = log every pulse with its reason (the port's debug row): the desk proof */
	volatile long haptic_n;		/* game: counts the cues: write haptic_q[n % GOF_HAP_QUEUE] first, then count */
	volatile long haptic_q[GOF_HAP_QUEUE][3];	/* game: each cue: kind (GOF_HAP_*), hand (GOF_HAP_OFF_HAND ..), size per mille */
	volatile long haptic_hum[2];	/* game, by role, every frame it wants one: a steady hum, per mille (a beam weapon
					 * held, an engine); kept low by the layer */
	volatile long haptic_hum_tick;	/* game: counts the frames it wrote haptic_hum: a hum stops by itself when this stops */

	/* The Armory: the calibration room's gun racks.  In the gun step, racks build themselves up out of
	 * the floor at the Firing Range and hold the game's guns side-on; a grip press at one takes it (it is
	 * room_gun from then on, as A's next gun is).  The layer draws the racks and each gun's name; the
	 * game draws its own guns on them: gun[i] (all but room_gun) at rack[i], as a right hand holding it
	 * there would, while rack_show[i] > 0.  They wait until the player comes near (rack_show 0 until then), then each
	 * flies in: rack[i] moves, so drawing it where it says is all a game does.  A game that draws none still has racks of
	 * names to take. */
	volatile long rack_on;		/* layer: the gun step: the game may draw its guns on the racks */
	volatile long rack_n;		/* layer: guns on them: gun[0 .. rack_n - 1] */
	volatile long rack_hot;		/* layer: the gun a hand can take now, -1 none (the layer lights its name; a game may glow it) */
	volatile long rack_drawn;	/* game: 1 = it draws its guns on the racks (the names then sit small under them) */
	volatile long rack_show[GOF_GUNS];	/* layer, per mille: how far each is built; draw it when over 0 (grow it in by this if you can) */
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
	volatile long cut_n;		/* layer: places: cut[0 .. cut_n - 1], 0 = no range now (it is there on every step) */
	volatile long cut_drawn;	/* game: 1 = it draws its figure on the cards (the layer's plain one then stays off them) */
	volatile long cut_show[GOF_CUTS];	/* layer, per mille: how much of its height is up; draw it when over 0, its height
					 * cut by this; 0 = down, or burst */
	gof_pose cut[GOF_CUTS];		/* layer: the middle of the card's bottom edge, on the floor (x its right, y up it, +z out of
					 * its face toward the player), in the space of the game's projection layer.  It tips and rocks: a
					 * rising one starts flat on its back */
	float cut_size[2];		/* layer: a card's width and height, metres */
	volatile long range_shots;	/* layer: shots fired at the range, counting up */
	volatile long range_score;	/* layer: the score since the room opened */

	/* The observer view (features 19): the room is the layer's, so a game's desktop window never has it.  While the room
	 * shows, its left eye, the room alone with nothing of the game's in it, is copied into a plain GL_TEXTURE_2D the layer
	 * owns, in the game's share group (briefs/sim-room-observer-hookup.md).  OpenGL games only: obs_tex stays 0 for
	 * Direct3D 11 and Vulkan.  Read obs_tex fresh each frame and bind it each time: it alternates between two textures. */
	volatile long obs_tex;		/* layer: the GL texture name, 0 = nothing to show */
	volatile long obs_w;		/* layer: its size in pixels */
	volatile long obs_h;
	volatile long obs_seq;		/* layer: counts each new picture */
	volatile long obs_over;		/* layer: 0 = it goes UNDER the game's eye (the room), 1 = OVER it */

	/* The Firing Range: how each gun fires (briefs/sim-room-range-wow-hookup.md).  Filled with gun[], before the room opens. */
	float gun_rate[GOF_GUNS];	/* game: shots a second while the trigger is held in the lane; 0 = one per pull (at most 30) */
	float gun_kick[GOF_GUNS][2];	/* game: each shot's buzz in the hand: its size 0 .. 1 and seconds; 0, 0 = the room's plain one */

	/* The Firing Range's kinds of card.  The game fills the table and can rewrite a row at any time: a card reads its row as
	 * it comes up, its label while it stands.  0 rows = the plain card, as before.  Each place says what stands on it. */
	volatile long card_n;		/* game: rows in card[] */
	gof_card_row card[GOF_CARD_ROWS];	/* game */
	volatile long cut_row[GOF_CUTS];	/* layer: its row, -1 the plain card */
	volatile long cut_kind[GOF_CUTS];	/* layer: GOF_CARD_* */
	volatile long cut_alive[GOF_CUTS];	/* layer: 1 = it has come alive and walks: a game with cut_drawn draws a real guard at cut[i], and the
					 * layer stops drawing the card.  cut[i] turns to face the player */
	float cut_wh[GOF_CUTS][2];	/* layer: its width and height, metres */

	/* Where each shot landed.  hit_seq counts every hit since the room opened; the last GOF_RANGE_HITS are in hit[], the n-th
	 * at hit[n % GOF_RANGE_HITS].  Read from your last count up to hit_seq each frame. */
	volatile long hit_seq;		/* layer */
	gof_range_hit hit[GOF_RANGE_HITS];	/* layer */

	/* The streak: hits in a row.  Each five lifts the multiplier.  A game can build its music on these. */
	volatile long range_streak;	/* layer: hits in a row now */
	volatile long range_mult;	/* layer: what a hit is multiplied by now, 1 .. 4 */

	/* Rounds.  The game fills round[] and rank_name[] any time; no rounds, no folders. */
	volatile long round_n;		/* game: rows in round[] */
	gof_round_row round[GOF_ROUNDS];	/* game */
	char rank_name[GOF_RANKS][16];	/* game: the ranks, lowest first */
	volatile long round_on;		/* layer: the round running, counted from 1; 0 none */
	volatile long round_state;	/* layer: GOF_ROUND_* */
	volatile long round_left_ms;	/* layer: on the clock */
	volatile long round_rank;	/* layer: the last result's rank, -1 none earned */
	volatile long round_best;	/* layer: this round's best score */
	volatile long round_ends;	/* layer: counts up as each round ends: its result is in range_score, round_rank, round_best */

	/* Ranks and medals, kept per gun and round in the player's file. */
	long gun_need[GOF_GUNS];	/* game: 0 free; else the rank a gun waits for, counted from 1 */
	long gun_power[GOF_GUNS];	/* game: 1: one shot from this gun bursts anything at the range */
	volatile long rank_top;		/* layer: the highest rank earned with any gun, counted from 1; 0 none */
	volatile long best_gun;		/* layer: the last new best: which gun */
	volatile long best_round;	/* layer: which row of round[] */
	volatile long best_score;
	volatile long best_rank;	/* layer: -1 none earned */
	volatile long best_rank_new;	/* layer: 1: the first time this gun has earned this rank in this round */
	volatile long best_seq;		/* layer: last: counts up with each new best.  The diary's cue. */

	/* Cards that shoot back: slow red shots at the head, for the player to dodge. */
	float card_shoot[GOF_CARD_ROWS];	/* game: per row of card[], seconds between shots; 0 never */
	volatile long bolt_fired;	/* layer: counts up as a card fires */
	volatile long bolt_hits;	/* layer: counts up as one reaches the head */

	/* Slow motion on a big streak. */
	volatile long range_rate;	/* layer: the range's clock, per thousand: 1000 normal, 500 slowed.  Pitch your music by it. */

	/* The table of things. */
	volatile long gear_on;		/* game: GOF_GEAR_* bits; 0 no table, no barrels */
	volatile long gear_drawn;	/* game: 1: you draw the things and the barrels yourself */
	gof_gear_out gear[GOF_GEAR_THINGS];	/* layer */
	float barrel_p[GOF_BARRELS][3];	/* layer: each barrel's foot */
	long barrel_up[GOF_BARRELS];	/* layer */
	gof_blast_out blast[GOF_BLASTS];	/* layer: the n-th at blast[n % 4] */
	volatile long blast_seq;	/* layer: last: counts up with each blast */

	/* Two guns: the off hand takes a gun from a rack and fires it on its own trigger in the lane. */
	volatile long two_guns;		/* game: 1: you draw a gun in the off hand, so the racks offer it */
	volatile long off_gun;		/* layer: the gun in the off hand, counted from 1; 0 none */
	gof_pose off_fit;		/* layer: drawn at grip(off hand) * off_fit * <the game's own gun placement> */
	float off_turn[4];		/* layer: x, y, z, w, as shot_turn */
	volatile long off_shots;	/* layer: counts up with each shot from the off hand */

	/* The replay of a round's best burst, on the hall's far wall and in the observer's corner. */
	volatile long replay_on;	/* layer: 1 while it plays */

	/* The game's own level, seen through a doorway in the hall's far wall.  The format is in gof_level.h. */
	char level_path[260];		/* game: the file; empty: no doorway */
	volatile long level_state;	/* layer: 1 showing, 0 none, -1 the file would not do (the log says why) */
	volatile long level_tris;	/* layer: triangles kept after the cut, at most 40000 */

	/* A way into the room: the moment before the lines draw in is the game's. */
	volatile long room_hold;	/* game: 1 before `open` to keep the room dark, 0 to say go */
	volatile long room_wait;	/* layer: 1 while it waits */

	/* The scoreboard from the game's server, on the wall over the player's bests. */
	volatile long board_n;		/* game: rows filled; 0: no server answered, and nothing is drawn */
	gof_board_row board[GOF_BOARD_ROWS];	/* game */
	volatile long board_seq;	/* game: last: count it up when the rows change */

	/* Magazines at the range: in a running round a gun runs dry and B reloads it. */
	long gun_mag[GOF_GUNS];		/* game: rounds in a clip, 0 endless */
	volatile long range_dry;	/* layer: counts up on each pull with nothing in the clip */
	volatile long range_reload;	/* layer: counts up as a reload starts */
	volatile long range_mag;	/* layer: rounds left in the gun in the hand, -1 endless just now */

	/* Turning in the room: the right stick turns the player about their head, as the left walks them (not on the Guns
	 * station, where its flick moves the test shots).  The game says how its player turns; the layer turns the room.
	 * rack[] and cut[] already have the turn in them.  For what the game itself stands in the room: a thing it would
	 * draw at P with the walk and the turn at zero, it draws at room_turn * P + room_walk (room_walk then includes the
	 * turn's swing; with no turn room_turn is 0, 0, 0, 1 and this is P + room_walk, as before). */
	volatile long room_turn_mode;	/* game: 0 smooth (the house default), else degrees a snap: 30, 45, 90 */
	float room_turn_speed;		/* game: smooth, degrees a second at full stick; 0 = 120 (GoldenEye's own) */
	float room_turn[4];		/* layer: x, y, z, w, in the space of the game's projection layer */

	/* Free play's stages at the range: one card at a time and nothing shooting back at stage 1, more and faster as each
	 * is cleared, the red shots from stage 4; three red shots taken end the run.  A game can cue music and a voice on these. */
	volatile long range_stage;	/* layer: 1 .. 5 now; 0 in a round of the game's */
	volatile long range_stage_seq;	/* layer: counts up as a stage is cleared */
	volatile long range_run_ends;	/* layer: counts up as a run ends; its stage and score below */
	volatile long range_run_stage;
	volatile long range_run_score;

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
	volatile long melee_on;		/* game: 1 the game has melee by swinging (features 23.3): the dummy stands */
	volatile long train_done;	/* layer: the drills done since the room opened, bits: 1 hip, 2 shoulder, 4 reload, 8 dummy */
	volatile long train_seq;	/* layer: counts up as a drill is done the first time (play a sound) */
	volatile long train_hits;	/* layer: counts up with each hit on the dummy */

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
	volatile long sw_ask_seq;	/* layer: counts up with each flip */
	volatile long sw_ask_row;	/* layer: which row of sw[] */
	volatile long sw_ask_value;	/* layer: the choice asked for */
	volatile long sw_seen;		/* game: the last sw_ask_seq it has applied */

	/* The walk-through door (his idea and go, 15 Nov 2026): the level's window in the far wall opens into a doorway once
	 * a mission is picked, and stepping through starts it.  The game picks (GoldenEye: its dossier), puts that mission's
	 * level in level_path, names it here and counts door_pick_seq up.  When door_through changes, the game starts
	 * door_mission and closes the room, as its own menu would.  Emptying door_mission makes it a window again. */
	char door_mission[48];		/* game: the mission's name for the sign over the doorway, 0-terminated; "" none */
	volatile long door_pick_seq;	/* game: count it up as the pick changes */
	volatile long door_open;	/* layer: 1 while the window is a doorway */
	volatile long door_through;	/* layer: counts up as the player steps through */

	/* The mirror shows the game's own hands (his ask, 15 Nov 2026: "real bond hands, not the VR controllers").  While
	 * mirror_on, the game draws its hands (and the gun in them) a second time reflected in the plane mirror_o/mirror_n,
	 * clipped to the glass mirror_glass[], and sets mirror_hands = 1; the layer then leaves the controllers out of the
	 * reflection.  All in the game's projection layer's space, the walk and turn undone as rack[] is.  The reflection
	 * of point P: P - 2 dot(P - mirror_o, mirror_n) mirror_n.  It flips handedness: swap the cull face while drawing it. */
	volatile long mirror_on;	/* layer: 1 while the mirror is drawn (the head near it and facing it) */
	float mirror_o[3];		/* layer: a point on the glass's plane */
	float mirror_n[3];		/* layer: the plane's normal, unit, facing into the room */
	float mirror_glass[4][3];	/* layer: the glass's corners: bottom, bottom, top, top, going round */
	volatile long mirror_hands;	/* game: 1 it draws its hands in the mirror itself; 0 the layer's controllers show */

	/* The mission board beside the walk-through door (GoldenEye's ask, 15 Nov 2026): the game lists its missions, the
	 * layer draws them on a board by the far wall's window and takes the player's pick.  Fill the list before or as the
	 * room opens (refill when it changes).  When dossier_pick_seq changes, the game reads dossier_pick and
	 * dossier_pick_diff (-1 = taken back) and does what the door's fields above ask: door_mission, level_path,
	 * door_pick_seq.  An empty level_path is fine: the doorway opens with no view behind it. */
	volatile long dossier_n;	/* game: missions listed, 0 .. 24; 0 = no board */
	char dossier_name[24][24];	/* game: each mission's name, 0-terminated */
	char dossier_open[24];		/* game: 1 this save has the mission; the rest show locked */
	volatile long dossier_diff_n;	/* game: difficulties, 0 .. 4 */
	char dossier_diff_name[4][16];	/* game: "Agent", "Secret Agent", "00 Agent", "007" */
	char dossier_diff_open[24];	/* game: for each mission, the highest difficulty open (0 .. diff_n - 1) */
	volatile long dossier_pick;	/* layer: the mission picked, -1 none */
	volatile long dossier_pick_diff;	/* layer: at this difficulty, -1 none */
	volatile long dossier_pick_seq;	/* layer: counts up with every pick, change of difficulty or take-back */
	/* Magazines are real things (features 23.20, his yes 17 Nov 2026).  A magazine out of the gun falls, bounces and
	 * settles in the game's world; it can be picked up, thrown (no damage) or put back in; a slap of the off hand at
	 * the well knocks an empty one out.  Dropped ones fade after 30 s and only 8 stay.  The layer keeps them in the
	 * GAME'S WORLD and the game draws each one where mag_pose[] says, in its own world, at mag_alpha[].  Fill mag_world
	 * each frame so they stay put while the player walks and turns; with a zero quaternion the room is the world. */
	volatile long mag_on;		/* game, each frame: on and in play (with the hand reload: pouch_kind, gun_well[]) */
	volatile long mag_dry;		/* game: the magazine in gun_in_hand is empty (a slap knocks only an empty one out) */
	gof_pose mag_world;		/* game, each frame: the game's projection layer's space in its world (metres, y up) */
	float mag_throw;		/* game: the throw strength row (23.4), 0 = 1.3 */
	volatile long mag_eject_seq;	/* game: count it up each time the held gun lets its magazine go (its eject, its
					 * reload, an answer to mag_knock_ask): the layer drops one from the well */
	volatile long mag_knock_ask;	/* layer: counts "eject the magazine", as the game's own button would */
	volatile long mag_clear;	/* game: 1 at a level change or a load: they all go; layer: clears it */
	float mag_floor[GOF_MAGS];	/* game, optional: the floor's height in the world under mag_pose[i] (its own trace) */
	volatile long mag_floor_ok[GOF_MAGS];	/* game: 1 mag_floor[i] holds; else the room's floor */
	volatile long mag_state[GOF_MAGS];	/* layer: 0 none, 1 flying, 2 resting, 3 held in a hand */
	volatile long mag_kind[GOF_MAGS];	/* layer: 1 a magazine, 2 a speedloader, 3 a shell (as pouch_kind) */
	gof_pose mag_pose[GOF_MAGS];	/* layer: the game's world; +y along it, out of the well as it left the gun */
	float mag_alpha[GOF_MAGS];	/* layer: 0..1, it fades over its last second */
} gof_signal;

#define GOF_ROOM_NAME	"Holodeck"	/* the house's name for the room, everywhere a player reads it */

#endif
