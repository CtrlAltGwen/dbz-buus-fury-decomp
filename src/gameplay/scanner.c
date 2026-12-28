// Analyzer: character files, database, maps of the region and the world.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Arrow Arrow;
typedef struct Blinker Blinker;
typedef struct Cursor Cursor;
typedef struct Packed Packed;

// Compressed image: size once developed in +4.
struct Packed {
    uint32_t kind;  // +0: header of a compressed block; +4: decompressed size
    uint32_t bytes; // +4: header of a compressed block; +4: decompressed size
};
_Static_assert(sizeof(Packed) == 8, "Packed");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    uint32_t unknown0;
    void *actor;
} Commands; // command sequence and its actor

// Image of an actor: only the fields read here are named.
typedef struct {
    uint32_t pieces;
    int8_t dx, dy;         // +4: from the actor point to the corner of the picture
    uint8_t width, height; // +6
} ActorFrame;

typedef struct {
    int32_t count;
    const ActorFrame *frames[][4]; // +4: per image, then by direction
} Animation;

typedef struct {
    uint8_t animations; // +00
    uint8_t unknown1[0x57];
    const Animation *second; // +58: second animation, none if missing
} Sheet;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18
    const void *state;   // +20
    uint8_t unknown24[32];
    const void *remap; // +56: color conversion table in place
    uint8_t unknown60[20];
    const Animation *animation; // +80
    const ActorFrame *current;  // +84
    const Sheet *sheet;         // +88
    uint8_t unknown92[16];
    Point screen; // +108
    uint8_t unknown116[280];
    Commands commands; // +396
    uint8_t unknown404[12];
    Point place;    // +416: in 1/256 of pixel
    int32_t height; // +424
    uint8_t unknown428[32];
    int32_t vulnerable; // +460
};
_Static_assert(sizeof(Actor) == 464, "Actor");

struct Arrow {
    uint8_t unknown0[32];
    int32_t visible; // +32
};
_Static_assert(sizeof(Arrow) == 36, "Arrow");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

// Simplest object displayed: tiles to it.
typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +C
} Sprite;

// Where to draw: objects and matrices from OAM, number of the next matrix.
typedef struct {
    uint32_t *oam;
    uint16_t *affine;
    uint32_t index;
} DrawList;

typedef struct {
    uint8_t unknown0[24];
    Rect camera; // +18
    uint8_t unknown28[0x1C];
    int32_t matrix[4]; // +44: out of 1024
    uint8_t unknown54[0x40];
    int32_t width, height; // +94: map, in pixels
    uint8_t unknown9c[0x10];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct Manager {
    uint32_t unknown0;
    struct {
        int32_t count;
        void *items[128];
    } active; // +004
    uint8_t unknown208[0x9F0];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

typedef struct {
    uint8_t align, line_height;  // +00: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    uintptr_t font;              // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    uintptr_t methods;
    uint8_t opened, fade, turn, pad7; // +4 ; turn: 1 page of L, 2 page of R
    int32_t closing;                  // +8
} Page;

// Sheet of a character in the analyser (232 sheets).
typedef struct {
    uint16_t name, description; // +0: numbers in TEXTS
    int32_t sheet;              // +4: graphic number
    int32_t portrait;           // +8: 0 if none
    int32_t definition;         // +C: DEFINITIONS line; negative for who is not an enemy
} Card;

// Character present on screen at time of scan: response to message 22.
typedef struct {
    int32_t kind, health; // +00: CARDS line, life in points
    int32_t direction;    // +08
    Point screen;         // +0C
    Rect box;             // +14: image on screen
    Actor *icon;          // +24
} Entry;

// Analyzer cutter, moved with a little bit of momentum; he tightens as long as A is held.
struct Cursor {
    Sprite sprite;
    uint8_t pixels[0xC00]; // +010: three images of 32 of 32
    Point place;           // +C10: on screen, in 1/256 pixel
    Point speed;           // +C18
    int32_t step;          // +C20: 0 to 4, two per image
    int32_t pressed;       // +C24
};

typedef struct {
    Page page;
    struct {
        int32_t count;
        Entry entries[32];
    } list;                  // +00C
    int32_t leaving;         // +510: a sheet has been requested
    Actor *chosen, *hovered; // +514
    Cursor *cursor;          // +51C
} Scanner;

// Small arrow that beats, placed at a fixed spot of the screen.
struct Blinker {
    Sprite sprite;
    const uint8_t *images;   // +10: 64 bytes per image
    int32_t clock;           // +14
    int32_t shown;           // +18: image in place
    uint8_t place, pad29[3]; // +1C: BLINKER_PLACES line
    int32_t active;          // +20
};

typedef struct {
    Page page;
    uint8_t back, scrolled, pad14[2]; // +0C: back: B, go back to the choice
    int32_t scroll, scroll_end;       // +10: description, in pixels
    int32_t health;                   // +18
    Canvas *text;                     // +1C
    const Card *card;                 // +20
    Blinker *up, *down;               // +24: scroll arrows
} CardPage;

// An animated portrait of the sheet, in the middle of a 112 pixels frame.
typedef struct {
    uint8_t actor[0x194];
    uint32_t clock; // +194
} Portrait;

typedef struct {
    uint8_t unknown0[0x801C];
    Rect limits; // +801C: scrolling
    Rect view;   // +802C: visible part of the plane
    uint8_t unknown803c[8];
} MapPage;

typedef struct {
    uint32_t attributes;
    const uint8_t *pixels;
} ArrowKind;

// Arrow that beats as long as the plane can scroll on its side (table 0804C048).
typedef struct {
    Sprite sprite;
    uint8_t side, phase, clock, pad19; // +10
    const ArrowKind *kind;             // +14
    const MapPage *map;                // +18
} ArrowA;

// Piece of image placed on the plane, shown or hidden by its number.
typedef struct {
    Rect box;             // +00: in the plan
    uint32_t attributes;  // +10
    uint16_t tile;        // +14: from the common tiles
    uint8_t shown, pad23; // +16
} PatchKind;

typedef struct {
    uintptr_t methods; // 0804DA60
    int32_t bottom;    // +04
    uint8_t flags, pad9[3];
    uint16_t number, pad14; // +0C
    const MapPage *map;     // +10
    uint16_t tile, pad22;   // +14
    int32_t shown;          // +18
    const PatchKind *kind;  // +1C
} Patch;

// 8 pixels on the screen, which beats or not, on the side (table 0804D634).
typedef struct {
    Sprite sprite;
    int32_t animated;     // +10
    int32_t clock, phase; // +14
    Point screen;         // +1C
} Marker;

// The same, attached to a point in the plane (table 0804D594).
typedef struct {
    Marker marker;
    Point corner;       // +24: in the plan
    const MapPage *map; // +2C
} MapMarker;

// Stable copy of a character of the scene (table 0804CEB8).
typedef struct {
    uint8_t actor[0x18C];
    Entry *entry; // +18C
} ScannerIcon;

typedef struct {
    uintptr_t methods;
    uint8_t clock, pad5[3];
} RemapCycle; // Table 0804AE38

typedef struct {
    Sprite sprite;
    Point corner;             // +10
    int32_t scale_x, scale_y; // +18: pixels d-screen per card pixel, 22 bits
} Spot;

typedef void (*Void2)(void *, int);
typedef int (*Int1)(void *);
typedef uint16_t Letter; // 16 bit text
typedef struct {
    uint8_t unknown0[0x24];
} Writer; // writing state, without drawing
typedef struct {
    const Letter *start, *end;
    int32_t width, last;
} Line; // result of cutting a line

// Program of expressions (src/gameplay/saves.c).
typedef struct {
    int32_t count, values[16];
    int32_t loops, counters[4]; // +68
    int32_t *context;           // +88
    int32_t locals[4];
} Program;

typedef struct {
    uintptr_t methods;
    uint8_t ready;   // +4: set to 1 at the opening
    uint8_t fade;    // +5: 0 black, 16 visible
    uint8_t choice;  // +6
    int32_t closing; // +8
} ButtonScene;

typedef struct {
    uint16_t name, text; // numbers in TEXTS
    int32_t sheet;       // +4: graphic sheet
    int32_t portrait;    // +8: 0 none
    int32_t stats;       // +12: ENEMIES line; -1 unknown; -2 - n: team member n
} Record;

typedef struct {
    uint32_t unknown0;
    int32_t hp;
    uint8_t unknown8[5];
    uint8_t strength, power, endurance;
    uint8_t unknown16[12];
} Enemy;

typedef struct {
    uint8_t unknown0[0x16];
    int16_t hp; // +16
    uint8_t unknown18[0x34];
    uint16_t strength, power, endurance, speed; // +4C: with equipment
    uint8_t unknown54[0x14];
} Member;

typedef struct {
    uint8_t character;
    uint8_t flags; // +1: bit 6, the map of the region is known
    uint8_t unknown2[0x8b];
    uint8_t visited[56]; // +8D: places seen, one bit each
    uint8_t scanned[29]; // +C5: sheets, one bit each; only the end of the table is known
    uint8_t unknowne2[0x416];
    Member party[9]; // +4F8
} GameData;

#define RECORD_COUNT 232 // the names are arranged in alphabetical order

typedef struct {
    ButtonScene scene;
    uint8_t scrolling; // +0C: text scrolls
    uint8_t confirmed; // +0D: A was pressed in the list
    uint8_t detail;    // +0E: 1 text of the form, 0 list
    int32_t found;     // +10: fact sheets
    int32_t records[RECORD_COUNT];
    int32_t group_count; // +3B4: same name sheets on a line
    struct {
        int32_t first, last;
    } groups[RECORD_COUNT];
    void *actor;                     // +AF8: the character, left
    Arrow *up, *down, *left, *right; // +AFC
    Canvas *text;                    // +B0C
    int32_t group;                   // +B10: line selected
    int32_t record;                  // +B14: row in records, -1 if base is empty
    int32_t scroll, scroll_end;      // +B18
} Database;

// A room: his drawing "known", then his drawing "view", in boxes of the map.
typedef struct {
    uint8_t zone, room;
    uint16_t place;   // +2: bit of GameData.visited
    Rect known, seen; // +4, +14
    uint16_t cells[]; // +24
} Room;

typedef struct {
    uint8_t unknown0[24];
} MapMark; // image on the map

typedef struct {
    const Packed *tiles;
    const uint8_t *program;   // +4: expression evaluated at opening, or 0
    int32_t mark_count;       // +8
    const MapMark *marks;     // +C
    const Packed *mark_tiles; // +10
    int32_t room_count;       // +14
    const Room *rooms[];      // +18
} AreaMap;

#define MAP_CELLS 128 // four blocks of 32

typedef struct {
    ButtonScene scene;
    uint16_t cells[MAP_CELLS][MAP_CELLS]; // +C
    Rect limits;                          // +800C: sight terminals, in pixels
    Rect arrows;                          // +801C: beyond, a sswing arrow will appear (08026BBC)
    Rect view;                            // +802C: part shown, 240 × 160
    int32_t scrolling;                    // +803C: direction is held
    const AreaMap *area;                  // +8040
} MapScreen;

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[0x1c];
} MapMarkActor;

typedef struct {
    ButtonScene scene;
    uint8_t back;               // +0C: B pressed, return to screen 0804E3C8
    uint8_t scrolling;          // +0D
    int32_t scroll, scroll_end; // +10
    int32_t hp;                 // +18: current PV, or -1
    Canvas *text;               // +1C
    const Record *record;       // +20
    Arrow *up, *down;           // +24
} RecordScreen;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { KEY_A = 1, KEY_B = 2, KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128 };
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define KEYS ((const volatile Keys *)RAM_input)
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((Manager *)RAM_actors)
#define PLAYER (*(Actor **)RAM_player)
#define IDLE ((void *)RAM_idle_001b0c)
#define PORTRAIT_SECOND ((void *)RAM_portrait_second)
#define REG16(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define SCREEN_MAP (MEM_VRAM + 0xf000)
#define SCREEN_MAP_ABOVE (MEM_VRAM + 0xf800)
#define PICTURE_TILES (MEM_VRAM + 0x40)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)((uintptr_t)(to), from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define EVALUATE_COMMAND(program, code, context)                                                   \
    CALL(void (*)(void *, const void *, void *), ROM_evaluate_command)(program, code, context)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define CLEAR_ACTORS() CALL(Void1, ROM_clear_actors)(ACTORS)
#define BROADCAST(manager, kind, m)                                                                \
    CALL(int (*)(void *, int, void *), ROM_broadcast_event)(manager, kind, m)
#define TAKE_TILES(bytes) CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define CREATE_ACTOR(a, sheet)                                                                     \
    CALL(void *(*)(void *, const Sheet *, void *), ROM_create_actor)(a, sheet, IDLE)
#define TICK_BASE(a) CALL(void (*)(Actor *), ROM_tick_base_actor)(a)
#define PLACE_FIXED(a) CALL(int (*)(Actor *), ROM_place_fixed)(a)
#define SET_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define SET_MOVEMENT(a, m) CALL(void (*)(Actor *, void *), ROM_set_movement)(a, m)
#define RESET_MOVEMENT(a) CALL(void (*)(Actor *), ROM_reset_motion)(a)
#define REMAP_ACTOR(a, table) CALL(void (*)(Actor *, const void *), ROM_remap_actor)(a, table)
#define CHANGE_SCENE(s) CALL(Void1, ROM_change_scene)(s)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define CANVAS_TILES(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles_03f9b8)(c, to)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define INIT_PAGE(p) CALL(void (*)(void *), ROM_init_button_scene)(p)
#define OPEN_PAGE(p, shaded) CALL(void (*)(void *, int), ROM_open_button_scene)(p, shaded)
#define CLOSE_PAGE(p) CALL(void (*)(void *), ROM_begin_scene_close)(p)
#define FINISH_PAGE(p) CALL(int (*)(void *), ROM_finish_button_scene)(p)
#define CREATE_MAP_PAGE() CALL(void *(*)(void *), ROM_create_map_screen)(0)

// (page 0, number in CARDS, life)
#define CREATE_CARD_PAGE(kind, health)                                                             \
    CALL(void *(*)(void *, int, int), ROM_create_record_screen)(0, kind, health)

#define CARDS ((const Card *)DATA_records)
#define DRAW_CARD(card, c, health)                                                                 \
    CALL(void (*)(const Card *, Canvas *, int), ROM_draw_record)(card, c, health)
#define WRITE_DESCRIPTION(p) CALL(void (*)(CardPage *), ROM_write_record_text)(p)
#define SHOW_DESCRIPTION(p) CALL(void (*)(CardPage *), ROM_scroll_record_screen)(p)
#define FIND_PORTRAIT(n) CALL(const void *(*)(int), ROM_portrait)(n)
#define ARROWS ((const ArrowKind *)DATA_arrows) // low, top, left, right
#define MARKER_PIXELS                                                                              \
    ((const uint8_t *)                                                                             \
         DATA_marker_pixels_74cf2c) // four 64 bytes images; the third is used for the fixed marker
#define CURSOR_PUSH 128
#define CURSOR_LEFT (16 << 8)
#define CURSOR_RIGHT (224 << 8)
#define CURSOR_TOP (16 << 8)
#define CURSOR_BOTTOM (144 << 8)
#define BLINKER_PLACES                                                                             \
    ((const uint32_t *)DATA_blinker_places) // attributes: bottom, top, left, right
#define ENTRY_OF(a) (((const ScannerIcon *)(a))->entry)
#define SPOT_PIXELS ((const void *)DATA_spot_pixels)
enum { KEY_SELECT = 4, KEY_R = 256, KEY_L = 512 };
#define IO16(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define IO8(offset) (*(volatile uint8_t *)(IO_DISPCNT + (offset)))

enum {
    DISPCNT = 0,
    BG0CNT = 8,
    BG2CNT = 12,
    BG3CNT = 14,
    BG0HOFS = 16,
    BG0VOFS = 18,
    BG2HOFS = 24,
    BG2VOFS = 26,
    BG3HOFS = 28,
    BG3VOFS = 30,
    BLDCNT = 0x50,
    BLEND_A = 0x52,
    BLEND_B = 0x53,
};

#define SPRITE_TILES (MEM_VRAM + 0x10000)               // sprite tiles, 32 bytes each
#define VIEW_SIZE ((const Point *)(RAM_display + 0x94)) // map size displayed, in pixels
#define PLACE ((const uint8_t *)RAM_map_state)          // current map: area, room
#define SAVED_ACTORS (*(void **)(RAM_actors + 0xbf8))   // actors of the suspended scene
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define SOUND_MOVE ((const void *)(DATA_sound + 12 * 39))
#define TEXTS ((const Letter *const *)DATA_texts)
#define TITLE_FONT DATA_button_font
#define TEXT_FONT DATA_dialogue_font
#define PALETTE ((const void *)DATA_palette)
#define FREE(p) CALL(Void1, ROM_free_block)(p)
#define UNPACK_B(from, to)                                                                         \
    CALL(void (*)(const void *, void *), ROM_unpack_03d940)((const void *)(from), to)
#define FILL_WORDS_B(to, value, bytes)                                                             \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
#define COPY_BYTES_B(to, from, bytes)                                                              \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)                              \
    ((uintptr_t)(to), (const void *)(from), bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)((uintptr_t)(to), from, bytes)
#define FILL_HALVES(to, value, bytes)                                                              \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_halves)((uintptr_t)(to), value, bytes)
#define SET_BYTES(to, value, bytes)                                                                \
    CALL(void (*)(void *, int, unsigned), ROM_fill_bytes)(to, value, bytes)
#define PLAY_MOVE()                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUND_MOVE, 64, 0)
#define CREATE_CANVAS_B(c, width, height)                                                          \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS_B(c, self) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, self)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define DRAW_IMAGE(c, pixels, area)                                                                \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PRINT(c, format, value)                                                                    \
    CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, format, value)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define INIT_WRITER(w, font, area)                                                                 \
    CALL(void (*)(Writer *, uintptr_t, const Rect *), ROM_init_text)(w, font, area)
#define CUT_LINE(w, text, width, line)                                                             \
    CALL(void (*)(Writer *, const Letter *, int, Line *), ROM_cut_line)(w, text, width, line)
#define APPEND_ACTOR(a) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define TICK_ACTORS() CALL(Void1, ROM_tick_actors)(ACTORS)
#define FIRST_RESPONSE(actors, message, data)                                                      \
    CALL(void *(*)(void *, int, void *), ROM_first_response)(actors, message, data)
#define EVALUATE(p, code)                                                                          \
    CALL(void (*)(Program *, const uint8_t *, int32_t *), ROM_evaluate)(p, code, 0)
enum { CHOICE_L = 1, CHOICE_R };
#define BUTTON_SCENE_METHODS TABLE_ButtonScene
#define SCENE_METHODS TABLE_Scene
#define OVERLAY (MEM_VRAM + 0xe800) // decor plan
#define L_IMAGES DATA_l_images      // two 256 bytes images: released, pressed
#define R_IMAGES DATA_r_images
#define L_TILES (MEM_VRAM + 0xdcc0)
#define R_TILES (MEM_VRAM + 0xdbc0)
enum { FADE_ALL = 0x3f5f, FADE_KEEP_BACKDROP = 0x3e5e, FADE_LIST = 0x3e41 }; // BLDCNT
#define RECORDS ((const Record *)DATA_records)
#define ENEMIES ((const Enemy *)DATA_definitions)
#define GAME ((GameData *)RAM_game)
#define MAP_KNOWN 0x40
enum { ARROW_DOWN, ARROW_UP, ARROW_LEFT, ARROW_RIGHT };
#define CREATE_ARROW(direction) CALL(Arrow *(*)(void *, int), ROM_create_scroll_arrow)(0, direction)
#define CREATE_RECORD_ACTOR(r)                                                                     \
    CALL(void *(*)(void *, const Record *), ROM_create_card_portrait)(0, r)
#define PORTRAIT(n) CALL(const void *(*)(int), ROM_portrait)(n)
#define DATABASE_METHODS TABLE_Database
#define DATABASE_IMAGE DATA_database_image
#define PORTRAIT_AREA (*(const Rect *)DATA_portrait_area_732350)
enum { TEXT_HP = 190, TEXT_STR, TEXT_POW, TEXT_END, TEXT_NO_PORTRAIT, TEXT_EMPTY };
enum { UNKNOWN = -1 };
enum { LIST_WIDTH = 104, LIST_HEIGHT = 56, LIST_ROWS = 7, LINE_HEIGHT = 16 };
#define LIST_TILES (MEM_VRAM + 0x9800) // tiles 0x260 and further
#define MAP_PLANE 0x0600f000u          // Plan 2
#define MAP_METHODS TABLE_MapScreen
#define FIRST_MARK_METHODS TABLE_FirstPatch
#define CURRENT_AREA() CALL(const AreaMap *(*)(GameData *), ROM_current_area)(GAME)
#define CREATE_PLACE_MARK(s, at)                                                                   \
    CALL(void *(*)(void *, MapScreen *, const Rect *), ROM_create_map_marker)(0, s, at)
#define CREATE_MAP_MARK                                                                            \
    CALL(MapMarkActor *(*)(void *, MapScreen *, const MapMark *, int, int), ROM_create_map_patch)
#define CREATE_EDGE_ARROW(s, side)                                                                 \
    CALL(void *(*)(void *, MapScreen *, int), ROM_create_map_arrow)(0, s, side)
#define MESSAGE_FIND_PLAYER 9
#define RECORD_SCREEN_METHODS TABLE_RecordScreen
void begin_scene_close(ButtonScene *s);
void draw_database(Database *d);
Scanner *create_scanner(Scanner *s);
Portrait *create_card_portrait(Portrait *p, const Card *card);
Blinker *create_scroll_arrow(Blinker *b, int place);
Cursor *create_scanner_cursor(Cursor *c);
Actor *create_scanner_icon(Actor *a, Entry *entry);
void select_icon(Actor *a);
void release_scanner_icon(Actor *a);
int scanner_icon_kind(const Actor *a);
int scanner_icon_health(const Actor *a);

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS int inside(const Rect *r, const Point *p) {
    return p->x >= r->left && p->x < r->right && p->y >= r->top && p->y < r->bottom;
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point to_pixels(Point p) { return (Point){p.x >> 8, p.y >> 8}; }
ALWAYS uintptr_t tile_address(unsigned tile) { return (MEM_VRAM + 0x10000) + tile * 32; }

// Take the tiles of an object, even if it makes room.
ALWAYS void init_sprite(Sprite *s, int bytes) {
    s->methods = TABLE_TiledSprite;
    s->tile_bytes = bytes;
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    s->tile = tile;
}

ALWAYS uint32_t *next_object(DrawList *list) {
    uint32_t *o = list->oam;
    list->oam = o + 2;
    return o;
}

// Tile and priority of an object of OAM, without touching the bits that follow them.
ALWAYS void set_tile(uint32_t *o, unsigned tile, unsigned priority) {
    o[1] = (o[1] & ~0xFFFu) | (tile & 0x3FF) | priority << 10;
}

ALWAYS uint32_t at_point(uint32_t attributes, int x, int y) {
    return (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
}

// Images 0 to 3 and then 3 to 0.
ALWAYS int pulse(unsigned step) {
    step &= 7;
    return step < 4 ? step : 7 - step;
}

// Image of the cursor, one step in two.
ALWAYS void upload_cursor(const Cursor *c) {
    if (c->step & 1)
        return;
    COPY_BYTES(tile_address(c->sprite.tile), c->pixels + (c->step >> 1) * 1024, 1024);
}

ALWAYS const ActorFrame *current_frame(Actor *a) {
    return a->current = a->animation->frames[a->frame][a->direction];
}

ALWAYS void destroy(void *object) {
    if (object)
        METHOD(Void2, object, 0)(object, 1);
}

ALWAYS void load_palettes(void) {
    COPY_HALVES(MEM_PALETTE, PALETTE, 512);
    COPY_HALVES((MEM_PALETTE + 0x200), PALETTE, 512);
}

ALWAYS int invoke(void *s, int slot) { return METHOD(Int1, s, slot)(s); }

ALWAYS void place_button(uintptr_t images, uint16_t *buffer, uintptr_t tiles, const Rect *cells,
                         int first) {
    UNPACK_B(images, buffer);
    COPY_BYTES_B(tiles, buffer, 256);
    NUMBER_CELLS(cells, OVERLAY, first);
}

ALWAYS void press_button(ButtonScene *s, int choice, uintptr_t images, uintptr_t tiles) {
    uint8_t buffer[512] __attribute__((aligned(4)));
    s->choice = choice;
    begin_scene_close(s);
    UNPACK_B(images, buffer);
    COPY_BYTES_B(tiles, buffer + 256, 256);
}

ALWAYS void move_to(Canvas *c, int x, int y) {
    c->x = x;
    c->y = y;
}

ALWAYS void write_at(Canvas *c, int x, int y, int text) {
    move_to(c, x, y);
    DRAW_TEXT(c, TEXTS[text]);
}

ALWAYS void write_value(Canvas *c, int y, int value) {
    move_to(c, 160, y);
    PRINT(c, value == UNKNOWN ? u"??" : u"%d", value);
}

ALWAYS void scroll_text(Canvas *text, int scroll, int end, Arrow *up, Arrow *down) {
    Rect area = {0, scroll, LIST_WIDTH, scroll + LIST_HEIGHT};
    CANVAS_PART(text, LIST_TILES, &area);
    up->visible = scroll > 0;
    down->visible = scroll < end;
}

ALWAYS Canvas *create_text(int text, int scroll_end) {
    Canvas *c = CREATE_CANVAS_B(0, LIST_WIDTH, scroll_end + LIST_HEIGHT);
    c->font = TEXT_FONT;
    c->colour = 2;
    move_to(c, 0, 14);
    c->line_height = LINE_HEIGHT;
    SET_BYTES(c->pixels, 0, c->size);
    DRAW_WRAPPED(c, LIST_WIDTH, TEXTS[text]);
    return c;
}

// Measure a text to the width of the list; makes how much it can scroll.
ALWAYS int text_overflow(int text) {
    Rect area = {0, 0, LIST_WIDTH, LIST_HEIGHT};
    Writer writer;
    INIT_WRITER(&writer, TEXT_FONT, &area);
    Line line;
    line.end = TEXTS[text];
    int lines = 0;
    do {
        CUT_LINE(&writer, line.end, LIST_WIDTH, &line);
        lines++;
    } while (!line.last);
    int overflow = lines * LINE_HEIGHT - LIST_HEIGHT;
    return overflow < 0 ? 0 : overflow;
}

// Seven lines, the line chosen in the middle when possible.
ALWAYS void draw_record_list(Database *d, Canvas *c) {
    c->width = LIST_WIDTH; // the same area serves, reduced
    c->height = LIST_HEIGHT;
    c->size = LIST_WIDTH * LIST_HEIGHT;
    c->clip.right = LIST_WIDTH;
    c->clip.bottom = LIST_HEIGHT;
    SET_BYTES(c->pixels, 0, LIST_WIDTH * LIST_HEIGHT);
    c->align = 1;
    if (d->group_count) {
        int start = d->group - 3;
        if (d->group_count <= d->group + 4)
            start = d->group_count - LIST_ROWS;
        if (start < 0)
            start = 0;
        for (int i = 0; i < LIST_ROWS && i + start < d->group_count; i++) {
            c->colour = d->group == i + start ? 2 : 0x75;
            write_at(c, 52, 8 * i + 7, RECORDS[d->records[d->groups[i + start].first]].name);
        }
    } else {
        c->colour = 3;
        write_at(c, 52, 32, TEXT_EMPTY);
        d->left->visible = 0;
        d->right->visible = 0;
    }
    d->up->visible = d->group > 2;
    d->down->visible = d->group_count - 4 > d->group;
    CANVAS_TILES(c, LIST_TILES);
}

ALWAYS void select_group(Database *d, int n) {
    d->group = n;
    d->record = d->groups[n].first;
    draw_database(d);
    PLAY_MOVE();
}

ALWAYS Arrow *add_arrow(int direction) {
    Arrow *arrow = CREATE_ARROW(direction);
    APPEND_ACTOR(arrow);
    return arrow;
}

ALWAYS void clear_area(Rect *r) { r->left = r->top = r->right = r->bottom = 0; }

ALWAYS int no_area(const Rect *r) { return r->left == r->right && r->top == r->bottom; }

ALWAYS void join_area(Rect *all, const Rect *r) {
    if (no_area(r))
        return;
    if (no_area(all)) {
        *all = *r;
        return;
    }
    if (r->left < all->left)
        all->left = r->left;
    if (r->top < all->top)
        all->top = r->top;
    if (r->right > all->right)
        all->right = r->right;
    if (r->bottom > all->bottom)
        all->bottom = r->bottom;
}

ALWAYS void follow_view(MapScreen *s) {
    s->view.right = s->view.left + 240;
    s->view.bottom = s->view.top + 160;
}

// Assemble the rooms to show; returns the one where the player is, or 0.
ALWAYS const Room *assemble_rooms(MapScreen *s) {
    const Room *here = 0;
    for (int i = 0; i < s->area->room_count; i++) {
        const Room *room = s->area->rooms[i];
        const Rect *r;
        const uint16_t *cell;
        if (GAME->visited[room->place >> 3] >> (room->place & 7) & 1) {
            r = &room->seen;
            cell = room->cells +
                   (room->known.right - room->known.left) * (room->known.bottom - room->known.top);
        } else if (GAME->flags & MAP_KNOWN) {
            r = &room->known;
            cell = room->cells;
        } else {
            continue;
        }
        join_area(&s->arrows, r);
        if (PLACE[0] == room->zone && PLACE[1] == room->room)
            here = room;
        for (int y = r->top; y < r->bottom; y++)
            for (int x = r->left; x < r->right; x++, cell++)
                if (*cell)
                    s->cells[y][x] = *cell;
    }
    return here;
}

// Player's place in the drawing of his room, in pixels.
ALWAYS void find_place(MapScreen *s, const Room *here) {
    const Actor *player = FIRST_RESPONSE(SAVED_ACTORS, MESSAGE_FIND_PLAYER, 0);
    int x = player->place.x >> 8, y = player->place.y >> 8;
    const Rect *r = &here->known;
    s->view.left = DIVIDE(VIEW_SIZE->x, (r->right - r->left) * 8 * x + (VIEW_SIZE->x >> 1)) +
                   here->known.left * 8;
    s->view.top = DIVIDE(VIEW_SIZE->y, (r->bottom - r->top) * 8 * y + (VIEW_SIZE->y >> 1)) +
                  here->known.top * 8;
}

ALWAYS void load_packed(uintptr_t to, const Packed *packed) {
    void *buffer = ALLOCATE(packed->bytes);
    UNPACK_B(packed, buffer);
    COPY_BYTES_B(to, buffer, packed->bytes);
    FREE(buffer);
}

ALWAYS void add_marks(MapScreen *s) {
    int tile = TAKE_TILES(s->area->mark_tiles->bytes);
    load_packed(SPRITE_TILES + tile * 32, s->area->mark_tiles);
    const MapMark *first = s->area->marks;
    MapMarkActor *mark = ALLOCATE(sizeof *mark); // the first has its own table
    if (mark) {
        CREATE_MAP_MARK(mark, s, first, 0, tile);
        mark->methods = FIRST_MARK_METHODS;
    }
    APPEND_ACTOR(mark);
    for (int i = 1; i < s->area->mark_count; i++)
        APPEND_ACTOR(CREATE_MAP_MARK(0, s, &s->area->marks[i], i, tile));
}

// First lines to last - 1 of plan 2: columns "column" to 31 from the "page" block, then 0 to
// column - 1 from the block to the right. A block out of the map is deleted.
ALWAYS void copy_map_rows(const uint16_t *block, int first, int last, int page, int column) {
    const uintptr_t left = MAP_PLANE, right = left + column * 2;
    for (int i = first; i < last; i++) {
        if (page < 0)
            FILL_HALVES(right + i * 64, 0, (32 - column) * 2);
        else
            COPY_HALVES(right + i * 64, block + i * MAP_CELLS + column, (32 - column) * 2);
    }
    if (!column)
        return;
    for (int i = first; i < last; i++) {
        if (page >= 3)
            FILL_HALVES(left + i * 64, 0, column * 2);
        else
            COPY_HALVES(left + i * 64, block + i * MAP_CELLS + 32, column * 2);
    }
}

ALWAYS void clear_map_rows(int first) {
    for (int i = first; i < 32; i++)
        FILL_WORDS_B(MAP_PLANE + i * 64, 0, 64);
}

// ---------------------------------------------------------------------------
// Base of the two-buttoned screens (table 08049370). Methods: +4 enter, +8 exit, +12 prepare
// image, +16 scroll, +20 after image, +28 cancel, +40 melt finished, +44 and +48 button L or R
// present, +52 and +56 screen
// Opened by L or R, +60 screen-specific drawing, +64 keys.

// 08024A7C.
ButtonScene *init_button_scene(ButtonScene *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    s->methods = BUTTON_SCENE_METHODS;
    s->fade = 0;
    s->choice = 0;
    s->closing = 0;
    s->ready = 0;
    return s;
}

// 08024A9C
void open_button_scene(ButtonScene *s, int filled) {
    CLEAR_ACTORS();
    FILL_WORDS_B(MEM_VRAM, 0, 64);
    COPY_BYTES_B((MEM_VRAM + 0xddc0), DATA_scene_coin, 64);
    FILL_WORDS_B((MEM_VRAM + 0xf800), filled ? 0x03770377 : 0, 0x800);
    s->ready = 1;
    uint16_t *buffer = ALLOCATE(0x1000);
    const Packed *tiles = (const Packed *)DATA_scene_tuiles;
    UNPACK_B(tiles, buffer);
    COPY_BYTES_B((MEM_VRAM + 0xde00), buffer, tiles->bytes);
    UNPACK_B(DATA_scene_cases, buffer);
    for (int i = 0; i < 1024; i++)
        buffer[i] += 0x378;
    COPY_BYTES_B(OVERLAY, buffer, 0x800);
    if (invoke(s, 44)) {
        Rect cells = {0, 0, 2, 2};
        place_button(L_IMAGES, buffer, L_TILES, &cells, 0x373);
    }
    if (invoke(s, 48)) {
        Rect cells = {28, 0, 30, 2};
        place_button(R_IMAGES, buffer, R_TILES, &cells, 0x36f);
    }
    FREE(buffer);
    IO16(BG0CNT) = 0x1d80;
    IO16(BG3CNT) = 0x1f83;
    IO16(BG0HOFS) = 0;
    IO16(BG0VOFS) = 0;
    IO16(BG3HOFS) = 0;
    IO16(BG3VOFS) = 0;
    DRAW_ACTORS();
    SHOW_ACTORS();
    load_palettes();
}

// 08024BE6
void begin_scene_close(ButtonScene *s) {
    IO16(BLDCNT) = FADE_KEEP_BACKDROP;
    s->closing = 1;
}

// 08024BF2
void cancel_button_scene(ButtonScene *s) {
    if (!s->fade)
        return;
    IO16(BLDCNT) = FADE_ALL;
    s->closing = 1;
}

// 08024C04
int finish_button_scene(ButtonScene *s) {
    switch (s->choice) {
    case CHOICE_L:
        CHANGE_SCENE((void *)invoke(s, 52));
        return 0;
    case CHOICE_R:
        CHANGE_SCENE((void *)invoke(s, 56));
        return 0;
    }
    return 1;
}

// 08024C38
void prepare_button_scene(ButtonScene *s) {
    invoke(s, 60);
    TICK_ACTORS();
    DRAW_ACTORS();
}

// 08024C54
int tick_button_scene(ButtonScene *s) {
    SHOW_ACTORS();
    invoke(s, 64);
    if (s->closing) {
        IO8(BLEND_A) = --s->fade;
        return s->fade ? 0 : invoke(s, 40);
    }
    if (KEYS->pressed & KEY_L && invoke(s, 44))
        press_button(s, CHOICE_L, L_IMAGES, L_TILES);
    if (KEYS->pressed & KEY_R && invoke(s, 48))
        press_button(s, CHOICE_R, R_IMAGES, R_TILES);
    if (KEYS->pressed & (KEY_B | KEY_SELECT))
        invoke(s, 28);
    if (s->fade < 16)
        IO8(BLEND_A) = ++s->fade;
    return 0;
}

// 08024D94
void draw_record(const Record *r, Canvas *c, int hp) {
    c->font = TITLE_FONT;
    c->colour = 2;
    c->shadow = 1;
    c->plot = (ROM_draw_letter_shadow | 1);
    move_to(c, 56, 144);
    c->line_height = 8;
    c->align = 1;
    if (r)
        DRAW_TEXT(c, TEXTS[r->name]);
    c->colour = 2;
    c->align = 0;
    write_at(c, 112, 22, TEXT_HP);
    write_at(c, 112, 32, TEXT_STR);
    write_at(c, 112, 42, TEXT_POW);
    write_at(c, 112, 52, TEXT_END);
    c->align = 2;
    c->colour = 2;
    int strength = UNKNOWN, power = UNKNOWN, endurance = UNKNOWN;
    if (r && r->stats != UNKNOWN) {
        if (r->stats < 0) {
            const Member *m = &GAME->party[-(r->stats + 2)];
            if (hp == UNKNOWN)
                hp = m->hp;
            strength = m->strength;
            power = m->power;
            endurance = m->endurance;
        } else {
            const Enemy *e = &ENEMIES[r->stats];
            if (hp == UNKNOWN)
                hp = e->hp;
            strength = e->strength;
            power = e->power;
            endurance = e->endurance;
        }
    }
    write_value(c, 22, hp);
    write_value(c, 32, strength);
    write_value(c, 42, power);
    write_value(c, 52, endurance);
    if (r && r->portrait)
        return;
    move_to(c, 200, 34);
    c->align = 1;
    DRAW_WRAPPED(c, 56, TEXTS[TEXT_NO_PORTRAIT]);
}

// 08024F3C
Database *create_database(Database *d) {
    if (!d && !(d = ALLOCATE(sizeof *d)))
        return d;
    init_button_scene(&d->scene);
    d->scene.methods = DATABASE_METHODS;
    d->found = 0;
    d->group_count = 0;
    for (int i = 0; i < RECORD_COUNT; i++)
        if (GAME->scanned[i >> 3] >> (i & 7) & 1)
            d->records[d->found++] = i;
    int last = 0;
    for (int i = 0; i < d->found; i++) {
        int name = RECORDS[d->records[i]].name;
        if (name != last) {
            last = name;
            int n = d->group_count++;
            d->groups[n].first = i;
            d->groups[n].last = i;
        } else {
            d->groups[d->group_count - 1].last = i;
        }
    }
    d->actor = 0;
    d->text = 0;
    d->detail = 0;
    d->group = 0;
    d->confirmed = 0;
    d->record = d->group_count ? d->groups[0].first : -1;
    return d;
}

// 08025004
void scroll_record_text(Database *d) {
    scroll_text(d->text, d->scroll, d->scroll_end, d->up, d->down);
}

// 08025056
void draw_database(Database *d) {
    const Record *r = d->record == -1 ? 0 : &RECORDS[d->records[d->record]];
    if (d->text) {
        DESTROY_CANVAS_B(d->text, 1);
        d->text = 0;
    }
    Canvas c;
    CREATE_CANVAS_B(&c, 240, 160);
    UNPACK_B(DATABASE_IMAGE, c.pixels);
    draw_record(r, &c, UNKNOWN);
    if (r && r->portrait) {
        uint8_t pixels[64 * 64] __attribute__((aligned(4)));
        UNPACK_B(PORTRAIT(r->portrait), pixels);
        Rect area = PORTRAIT_AREA;
        DRAW_IMAGE(&c, pixels, &area);
    }
    CANVAS_TILES(&c, (MEM_VRAM + 0x40));
    if (!d->detail)
        draw_record_list(d, &c);
    if (d->actor)
        REMOVE_ACTOR(d->actor);
    if (r) {
        d->actor = CREATE_RECORD_ACTOR(r);
        if (d->detail)
            METHOD(Void2, d->actor, 40)(d->actor, 2);
        APPEND_ACTOR(d->actor);
    } else {
        d->actor = 0;
    }
    DESTROY_CANVAS_B(&c, 0);
    if (d->detail == 1) {
        d->text = create_text(r->text, d->scroll_end);
        scroll_record_text(d);
        return;
    }
    int several = d->group_count && d->groups[d->group].first != d->groups[d->group].last;
    d->left->visible = several;
    d->right->visible = several;
}

// 08025354
int database_faded(Database *d) {
    if (!d->confirmed)
        return finish_button_scene(&d->scene);
    if (d->detail) {
        d->detail = 0;
        d->confirmed = 0;
    } else {
        d->scroll_end = text_overflow(RECORDS[d->records[d->record]].text);
        d->scroll = 0;
        d->scrolling = 0;
        d->detail = 1;
    }
    draw_database(d);
    d->scene.fade = 0;
    d->scene.choice = 0;
    d->scene.closing = 0;
    return 0;
}

// 080253EA
void cancel_database(Database *d) {
    if (d->detail == 1) {
        begin_scene_close(&d->scene);
        IO16(BLDCNT) = FADE_LIST;
    } else {
        cancel_button_scene(&d->scene);
    }
}

// 08025404
void database_list_keys(Database *d) {
    if (KEYS->pressed & KEY_UP && d->group)
        select_group(d, d->group - 1);
    if (KEYS->pressed & KEY_DOWN && d->group_count - 1 > d->group)
        select_group(d, d->group + 1);
    if (d->group_count && KEYS->pressed & KEY_A) {
        begin_scene_close(&d->scene);
        IO16(BLDCNT) = FADE_LIST;
        d->confirmed = 1;
    }
}

// 080254A8
void database_text_keys(Database *d) {
    int moved = 0;
    if (KEYS->held & KEY_UP && d->scroll) {
        d->scroll--;
        scroll_record_text(d);
        moved = 1;
    }
    if (KEYS->held & KEY_DOWN && d->scroll < d->scroll_end) {
        d->scroll++;
        scroll_record_text(d);
        moved = 1;
    }
    d->scrolling = moved;
    if (KEYS->pressed & KEY_A)
        invoke(d, 28);
}

// 08025510
void database_keys(Database *d) {
    if (d->group_count && d->groups[d->group].first != d->groups[d->group].last) {
        if (KEYS->pressed & KEY_LEFT) {
            if (--d->record < d->groups[d->group].first)
                d->record = d->groups[d->group].last;
            draw_database(d);
            PLAY_MOVE();
        }
        if (KEYS->pressed & KEY_RIGHT) {
            if (++d->record > d->groups[d->group].last)
                d->record = d->groups[d->group].first;
            draw_database(d);
            PLAY_MOVE();
        }
    }
    if (d->detail)
        database_text_keys(d);
    else
        database_list_keys(d);
}

// 080255C4
void open_database(Database *d) {
    FILL_WORDS_B(MEM_VRAM, 0, 64);
    Rect screen = {0, 0, 30, 20}, list = {15, 11, 28, 18};
    NUMBER_CELLS(&screen, (MEM_VRAM + 0xf800), 1);
    FILL_WORDS_B((MEM_VRAM + 0xf000), 0, 0x800);
    NUMBER_CELLS(&list, (MEM_VRAM + 0xf000), 0x260);
    d->down = add_arrow(ARROW_DOWN);
    d->up = add_arrow(ARROW_UP);
    d->left = add_arrow(ARROW_LEFT);
    d->right = add_arrow(ARROW_RIGHT);
    draw_database(d);
    IO16(BG2CNT) = 0x1e83;
    IO16(BG3CNT) = 0x1f83;
    IO16(BG2HOFS) = 0;
    IO16(BG2VOFS) = 0;
    IO16(BG3HOFS) = 0;
    IO16(BG3VOFS) = 0;
    IO8(BLEND_A) = 0;
    IO8(BLEND_B) = 0;
    IO16(BLDCNT) = FADE_ALL;
    IO16(DISPCNT) = 0x1c40;
    load_palettes();
}

// 080256F0.
MapScreen *create_map_screen(MapScreen *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    init_button_scene(&s->scene);
    s->scene.methods = MAP_METHODS;
    s->scrolling = 0;
    s->view.left = 0;
    s->view.top = 0;
    follow_view(s);
    s->area = CURRENT_AREA();
    return s;
}

// 0802573C
void destroy_map_screen(MapScreen *s, int self) {
    s->scene.methods = SCENE_METHODS;
    if (self)
        FREE(s);
}

// 0802574C
void open_map_screen(MapScreen *s) {
    open_button_scene(&s->scene, 0);
    FILL_WORDS_B(s->cells, 0, sizeof s->cells);
    clear_area(&s->arrows);
    clear_area(&s->limits);
    if (s->area) {
        const Room *here = assemble_rooms(s);
        Rect all = {s->arrows.left * 8, s->arrows.top * 8, s->arrows.right * 8,
                    s->arrows.bottom * 8};
        s->limits = (Rect){all.left - 223, all.top - 143, all.right - 17, all.bottom - 17};
        s->arrows = (Rect){all.left - 16, all.top - 16, all.right - 224, all.bottom - 144};
        find_place(s, here);
        APPEND_ACTOR(CREATE_PLACE_MARK(s, &s->view));
        s->view.left -= 120;
        s->view.top -= 80;
        follow_view(s);
        load_packed(MEM_VRAM, s->area->tiles);
        if (s->area->mark_count)
            add_marks(s);
        if (s->area->program) {
            Program p;
            p.count = 0;
            p.loops = 0;
            EVALUATE(&p, s->area->program);
        }
    }
    for (int side = 0; side < 4; side++)
        APPEND_ACTOR(CREATE_EDGE_ARROW(s, side));
    IO16(BG2CNT) = 0x1e83;
    IO16(DISPCNT) = 0x1d40;
}

// 08025B20
void close_map_screen(MapScreen *s) { destroy(s); }

// 08025B34
void draw_map(MapScreen *s) {
    int x = s->view.left - 8, y = s->view.top - 48;
    int column = x >> 3 & 31, row = y >> 3 & 31, page_x = x >> 8, page_y = y >> 8;
    const uint16_t *block = &s->cells[0][0] + page_y * 32 * MAP_CELLS + page_x * 32;
    if (page_y < 0)
        clear_map_rows(row);
    else
        copy_map_rows(block, row, 32, page_x, column);
    if (page_y >= 3)
        clear_map_rows(row);
    else
        copy_map_rows(block + 32 * MAP_CELLS, 0, row, page_x, column);
}

// 08025D2E
void scroll_map(const MapScreen *s) {
    IO16(BG2HOFS) = s->view.left;
    IO16(BG2VOFS) = s->view.top;
    IO16(BG3HOFS) = s->view.left;
    IO16(BG3VOFS) = s->view.top;
}

// 08025D48
void map_keys(MapScreen *s) {
    if (KEYS->held & KEY_LEFT && s->view.left > s->limits.left)
        s->view.left--;
    if (KEYS->held & KEY_RIGHT && s->view.left < s->limits.right)
        s->view.left++;
    if (KEYS->held & KEY_UP && s->view.top > s->limits.top)
        s->view.top--;
    if (KEYS->held & KEY_DOWN && s->view.top < s->limits.bottom)
        s->view.top++;
    follow_view(s);
    s->scrolling = (KEYS->held & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) != 0;
    if (KEYS->pressed & KEY_A)
        invoke(s, 28);
}

// 08025E0C
int map_half_x(const MapScreen *s) { return s->view.left >> 1; }

int map_half_y(const MapScreen *s) { return s->view.top >> 1; }

// 08025E24
void *map_left_scene(void) { return CALL(void *(*)(void *), ROM_create_scanner)(0); }

// 08025E2E
ButtonScene *map_right_scene(void) {
    ButtonScene *s = ALLOCATE(sizeof *s);
    if (!s)
        return s;
    init_button_scene(s);
    s->methods = TABLE_WorldPage;
    return s;
}

// ---------------------------------------------------------------------------
// Sheet of a character that has just been analyzed (table 0804A52C).

// 08025E50
RecordScreen *create_record_screen(RecordScreen *s, int record, int hp) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    init_button_scene(&s->scene);
    s->scene.methods = RECORD_SCREEN_METHODS;
    s->hp = hp;
    GAME->scanned[record >> 3] |= 1 << (record & 7);
    s->record = &RECORDS[record];
    s->scroll = 0;
    s->text = 0;
    s->back = 0;
    s->scrolling = 0;
    s->scroll_end = text_overflow(s->record->text);
    return s;
}

// 08025EF0
void destroy_record_screen(RecordScreen *s, int self) {
    s->scene.methods = RECORD_SCREEN_METHODS;
    if (s->text)
        DESTROY_CANVAS_B(s->text, 1);
    s->scene.methods = SCENE_METHODS;
    if (self)
        FREE(s);
}

// 08025F16
void write_record_text(RecordScreen *s) { s->text = create_text(s->record->text, s->scroll_end); }

// 08025F64
void draw_record_screen(RecordScreen *s) { (void)s; }

// 08025F66.
void scroll_record_screen(RecordScreen *s) {
    scroll_text(s->text, s->scroll, s->scroll_end, s->up, s->down);
}

// 08025FAC
void record_screen_keys(RecordScreen *s) {
    int moved = 0;
    if (KEYS->held & KEY_UP && s->scroll) {
        s->scroll--;
        scroll_record_screen(s);
        moved = 1;
    }
    if (KEYS->held & KEY_DOWN && s->scroll < s->scroll_end) {
        s->scroll++;
        scroll_record_screen(s);
        moved = 1;
    }
    s->scrolling = moved;
    if (KEYS->pressed & KEY_B)
        s->back = 1;
    if (KEYS->pressed & KEY_A)
        invoke(s, 28);
}

// 0802601A
int finish_card_page(CardPage *p) {
    if (!p->back)
        return FINISH_PAGE(p);
    Scanner *s = ALLOCATE(sizeof *s);
    if (s) {
        create_scanner(s);
        s->page.methods = TABLE_ScannerChoice;
    }
    CHANGE_SCENE(s);
    return 0;
}

// 08026048
void open_card_page(CardPage *p) {
    uint8_t portrait[4096];
    Canvas canvas;
    CLEAR_ACTORS();
    const void *packed = FIND_PORTRAIT(p->card->portrait);
    CREATE_CANVAS(&canvas, 240, 160);
    UNPACK((const void *)DATA_ecran_carte_personnage, canvas.pixels);
    DRAW_CARD(p->card, &canvas, p->health);
    if (packed) {
        UNPACK(packed, portrait);
        Rect frame = *(const Rect *)DATA_in_open_card_page;
        DRAW_ICON(&canvas, portrait, &frame);
    }
    CANVAS_TILES(&canvas, PICTURE_TILES);
    DESTROY_CANVAS(&canvas);
    Portrait *figure = create_card_portrait(0, p->card);
    ADD_ACTOR(figure);
    CHANGE_STATE(figure, 2);
    Rect all = {0, 0, 30, 20}, text = {15, 11, 28, 18};
    NUMBER_CELLS(&all, SCREEN_MAP_ABOVE, 1);
    FILL_WORDS(SCREEN_MAP, 0, 2048);
    NUMBER_CELLS(&text, SCREEN_MAP, 608);
    REG16(0x0C) = 0x1E83;
    REG16(0x0E) = 0x1F83;
    REG16(0x18) = 0;
    REG16(0x1A) = 0;
    REG16(0x1C) = 0;
    REG16(0x1E) = 0;
    REG16(0) = 0x1C40;
    p->up = create_scroll_arrow(0, 1);
    p->down = create_scroll_arrow(0, 0);
    ADD_ACTOR(p->up);
    ADD_ACTOR(p->down);
    WRITE_DESCRIPTION(p);
    SHOW_DESCRIPTION(p);
}

// 080261C0
void delete_card_page(CardPage *p) {
    if (p)
        METHOD(SetNumber, p, 0)(p, 1);
}

// 080261D4
Scanner *create_scanner(Scanner *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_PAGE(s);
    s->page.methods = TABLE_Scanner;
    s->list.count = 0;
    BROADCAST(ACTORS->paused, 22, &s->list);
    return s;
}

// 08026212
void open_scanner(Scanner *s) {
    OPEN_PAGE(s, 1);
    s->hovered = 0;
    s->leaving = 0;
    for (int i = 0; i < s->list.count; ++i)
        ADD_ACTOR(create_scanner_icon(0, &s->list.entries[i]));
    s->cursor = create_scanner_cursor(0);
    ADD_ACTOR(s->cursor);
    REG16(0) = 0x1940;
}

// 08026274
void *scanner_right_page(void) { return CREATE_MAP_PAGE(); }

// 0802627E
void hover_scanner(Scanner *s, const Point *p) {
    const int32_t nearest = 0x7FFFFFFF;
    Actor *found = 0;
    for (int i = 0; i < s->list.count; ++i) {
        const Entry *e = &s->list.entries[i];
        if (!inside(&e->box, p))
            continue;
        Point middle = centre(&e->box);
        int32_t dx = p->x - middle.x, dy = p->y - middle.y;
        if (dx * dx + dy * dy < nearest)
            found = e->icon;
    }
    if (s->hovered == found)
        return;
    if (s->hovered)
        release_scanner_icon(s->hovered);
    s->hovered = found;
    if (found)
        select_icon(found);
}

// 0802632E
void update_scanner(Scanner *s) {
    Point p = to_pixels(s->cursor->place);
    hover_scanner(s, &p);
}

// 08026360
void scanner_keys(Scanner *s) {
    if (!(KEYS->released & KEY_A) || !s->hovered)
        return;
    s->chosen = s->hovered;
    s->leaving = 1;
    CLOSE_PAGE(s);
    REG16(0x50) = 0x3F5F;
}

// 0802638A
int finish_scanner(Scanner *s) {
    if (!s->leaving)
        return FINISH_PAGE(s);
    int health = scanner_icon_health(s->chosen), kind = scanner_icon_kind(s->chosen);
    CHANGE_SCENE(CREATE_CARD_PAGE(kind, health));
    return 0;
}

// 080263BE
int scanner_backdrop_x(const Scanner *s) { return s->cursor->place.x >> 8 >> 2; }

int scanner_backdrop_y(const Scanner *s) { return s->cursor->place.y >> 8 >> 2; }

// 0802641C
void open_world_page(Page *p) {
    const Packed *picture = (const Packed *)DATA_ecran_carte_du_monde;
    uint8_t program[108];
    OPEN_PAGE(p, 1);
    void *pixels = ALLOCATE(picture->bytes);
    UNPACK(picture, pixels);
    COPY_BYTES(PICTURE_TILES, pixels, picture->bytes);
    RELEASE(pixels);
    FILL_WORDS(SCREEN_MAP, 0, 2048);
    Rect all = {0, 0, 30, 20};
    NUMBER_CELLS(&all, SCREEN_MAP, 1);
    REG16(0x0C) = 0x1E83;
    REG16(0) = 0x1D40;
    EVALUATE_COMMAND(program, (const void *)DATA_scripts_15_tableau, 0);
    REG16(0x18) = 0;
    REG16(0x1A) = 0;
}

// 0802648E
void *world_left_page(void) { return CREATE_MAP_PAGE(); }

// 08026498
void world_page_keys(Page *p) {
    if (KEYS->pressed & KEY_A)
        METHOD(Void1, p, 28)(p);
}

// ---------------------------------------------------------------------------
// Regional map (page of 0x8044 bytes created by 080256F0): arrows, added pieces, markers.

// 08026B4C
ArrowA *create_map_arrow(ArrowA *a, const MapPage *map, int side) {
    if (!a && !(a = ALLOCATE(sizeof *a)))
        return 0;
    init_sprite(&a->sprite, 128);
    a->sprite.methods = TABLE_Arrow;
    a->map = map;
    a->phase = 0;
    a->clock = 0;
    a->side = side;
    a->kind = &ARROWS[side];
    COPY_BYTES(tile_address(a->sprite.tile), a->kind->pixels, 128);
    return a;
}

// 08026BBC
void tick_map_arrow(ArrowA *a) {
    const MapPage *m = a->map;
    int active = 1, phase = 3;
    switch (a->side) {
    case 0:
        active = m->view.top < m->limits.bottom;
        break;
    case 1:
        active = m->view.top > m->limits.top;
        break;
    case 2:
        active = m->view.left > m->limits.left;
        break;
    case 3:
        active = m->view.left < m->limits.right;
        break;
    }
    if (active)
        phase = pulse(++a->clock >> 2);
    else
        a->clock = 16;
    if (a->phase == phase)
        return;
    a->phase = phase;
    COPY_BYTES(tile_address(a->sprite.tile), a->kind->pixels + phase * 128, 128);
}

// 08026C62
int draw_arrow(const ArrowA *a, DrawList *list) {
    uint32_t *o = next_object(list);
    o[0] = a->kind->attributes;
    set_tile(o, a->sprite.tile, 0);
    return 0;
}

// 08026C9C
Patch *create_map_patch(Patch *p, const MapPage *map, const PatchKind *kind, int number, int tile) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return 0;
    p->methods = TABLE_Patch;
    p->kind = kind;
    p->map = map;
    p->number = number;
    p->tile = kind->tile + tile;
    p->shown = kind->shown != 0;
    p->flags = 56;
    p->bottom = kind->box.bottom;
    return p;
}

// 08026CDA
int map_patch_visible(const Patch *p) { return p->shown && overlap(&p->kind->box, &p->map->view); }

// 08026D14
int draw_map_patch(const Patch *p, DrawList *list) {
    uint32_t *o = next_object(list);
    const PatchKind *k = p->kind;
    o[0] = at_point(k->attributes, k->box.left - p->map->view.left, k->box.top - p->map->view.top);
    set_tile(o, p->tile, 3);
    return 0;
}

// 08026D7C
uintptr_t map_patch_message(Patch *p, int kind, int32_t value) {
    if (kind == 4) {
        if (value >> 1 != p->number)
            return 0;
        p->shown = value & 1;
        return 1;
    }
    return kind == 8 && value == p->number ? (uintptr_t)p : 0;
}

// 08026DA8
void destroy_first_patch(Patch *p, int self) {
    p->methods = TABLE_FirstPatch;
    FREE_TILES(p->tile);
    p->methods = TABLE_Sprite;
    if (self)
        RELEASE(p);
}

// 08026DE4
Marker *create_world_marker(Marker *m, const Point *screen, int animated) {
    if (!m && !(m = ALLOCATE(sizeof *m)))
        return 0;
    init_sprite(&m->sprite, 64);
    m->sprite.methods = TABLE_Marker;
    m->screen = *screen;
    m->animated = animated;
    m->clock = 0;
    m->phase = 0;
    m->sprite.flags = 55;
    m->sprite.depth = screen->y;
    COPY_BYTES(tile_address(m->sprite.tile), MARKER_PIXELS + (animated ? 0 : 128), 64);
    return m;
}

// 08026E6A
void tick_marker(Marker *m) {
    if (!m->animated)
        return;
    int phase = pulse((uint32_t)++m->clock >> 3);
    if (m->phase == phase)
        return;
    m->phase = phase;
    COPY_BYTES(tile_address(m->sprite.tile), MARKER_PIXELS + phase * 64, 64);
}

// 08026EA4
int draw_marker(const Marker *m, DrawList *list) {
    uint32_t *o = next_object(list);
    o[0] = at_point(0x2000, m->screen.x, m->screen.y);
    set_tile(o, m->sprite.tile, 3);
    return 0;
}

// 08026EE6
MapMarker *create_map_marker(MapMarker *m, const MapPage *map, const Point *place) {
    if (!m && !(m = ALLOCATE(sizeof *m)))
        return 0;
    Point none = {0, 0};
    create_world_marker(&m->marker, &none, 1);
    m->marker.sprite.methods = TABLE_MapMarker;
    m->map = map;
    m->corner.x = place->x - 4;
    m->corner.y = place->y - 4;
    return m;
}

// 08026F2A
int map_marker_visible(MapMarker *m) {
    m->marker.screen = (Point){m->corner.x - m->map->view.left, m->corner.y - m->map->view.top};
    return inside((const Rect *)DATA_in_map_marker_visible, &m->marker.screen); // -7, -7, 240, 160
}

// 08026F94
Cursor *create_scanner_cursor(Cursor *c) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return 0;
    init_sprite(&c->sprite, 1024);
    c->sprite.methods = TABLE_MapCursor;
    c->place = (Point){120 << 8, 80 << 8};
    c->speed = (Point){0, 0};
    UNPACK((const void *)DATA_plan_viseur, c->pixels);
    COPY_BYTES(tile_address(c->sprite.tile), c->pixels, 1024);
    c->sprite.flags = 16;
    c->pressed = 0;
    c->step = 0;
    return c;
}

// 08027020
void tick_scanner_cursor(Cursor *c) {
    if (KEYS->pressed & KEY_A) {
        c->pressed = 1;
        c->step = 0;
    }
    if (KEYS->released & KEY_A)
        c->pressed = 0;
    if (c->pressed) {
        if (c->step < 4) {
            ++c->step;
            upload_cursor(c);
        }
    } else if (c->step) {
        --c->step;
        upload_cursor(c);
    }
    if (KEYS->held & KEY_LEFT)
        c->speed.x -= CURSOR_PUSH;
    if (KEYS->held & KEY_RIGHT)
        c->speed.x += CURSOR_PUSH;
    if (KEYS->held & KEY_UP)
        c->speed.y -= CURSOR_PUSH;
    if (KEYS->held & KEY_DOWN)
        c->speed.y += CURSOR_PUSH;
    c->place.x += c->speed.x;
    c->place.y += c->speed.y;
    c->speed.x = c->speed.x * 3 / 4;
    c->speed.y = c->speed.y * 3 / 4;
    if (c->place.x < CURSOR_LEFT) {
        c->place.x = CURSOR_LEFT;
        c->speed.x = 0;
    }
    if (c->place.x > CURSOR_RIGHT) {
        c->place.x = CURSOR_RIGHT;
        c->speed.x = 0;
    }
    if (c->place.y < CURSOR_TOP) {
        c->place.y = CURSOR_TOP;
        c->speed.y = 0;
    }
    if (c->place.y > CURSOR_BOTTOM) {
        c->place.y = CURSOR_BOTTOM;
        c->speed.y = 0;
    }
}

// 08027154
int draw_scanner_cursor(const Cursor *c, DrawList *list) {
    uint32_t *o = next_object(list);
    o[0] = at_point(0x80002000, (c->place.x >> 8) - 16, (c->place.y >> 8) - 16);
    set_tile(o, c->sprite.tile, 1);
    return 0;
}

// 080271D0
Blinker *create_scroll_arrow(Blinker *b, int place) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    init_sprite(&b->sprite, 64);
    b->sprite.methods = TABLE_Blinker;
    b->clock = 0;
    b->place = place;
    b->active = 1;
    b->images = (const uint8_t *)(place < 2 ? DATA_fleches_verticales : DATA_fleches_horizontales);
    b->shown = -1;
    return b;
}

// 08027234
void tick_scroll_arrow(Blinker *b) {
    int image = 0;
    if (b->active)
        image = ++b->clock >> 4 & 1;
    else
        b->clock = 0;
    if (b->shown == image)
        return;
    b->shown = image;
    COPY_BYTES(tile_address(b->sprite.tile), b->images + image * 64, 64);
}

// 0802726C
int draw_blinker(const Blinker *b, DrawList *list) {
    uint32_t *o = next_object(list);
    o[0] = BLINKER_PLACES[b->place];
    set_tile(o, b->sprite.tile, 0);
    return 0;
}

// 080272AC
void centre_portrait(Portrait *p) {
    Actor *a = (Actor *)p;
    const ActorFrame *f = current_frame(a);
    a->screen.x = 56 - (f->width >> 1) - f->dx;
    a->screen.y = f->height > 32 ? 56 - (f->height >> 1) - f->dy : 64;
}

// 080272EC
Portrait *create_card_portrait(Portrait *p, const Card *card) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return 0;
    CREATE_ACTOR(p, FIND_SHEET(card->sheet));
    ((Actor *)p)->methods = TABLE_Portrait;
    p->clock = 0;
    centre_portrait(p);
    return p;
}

// 0802732C
int portrait_visible(Portrait *p) {
    PLACE_FIXED((Actor *)p);
    return 1;
}

// 08027336
void tick_portrait(Portrait *p) {
    Actor *a = (Actor *)p;
    TICK_BASE(a);
    a->direction = ((const uint8_t *)DATA_in_tick_portrait)[++p->clock >> 7 & 3];
    centre_portrait(p);
}

// 0802735C
void change_portrait_state(Actor *a, int n) {
    if (!n)
        SET_STATE(a, IDLE);
    else if (a->sheet->animations > 1 && a->sheet->second)
        SET_STATE(a, PORTRAIT_SECOND);
}

// 08027390
Actor *create_scanner_icon(Actor *a, Entry *entry) {
    if (!a && !(a = ALLOCATE(sizeof(ScannerIcon))))
        return 0;
    CREATE_ACTOR(a, FIND_SHEET(CARDS[entry->kind].sheet));
    a->methods = TABLE_PortraitIcon;
    ((ScannerIcon *)a)->entry = entry;
    a->direction = entry->direction;
    const ActorFrame *f = current_frame(a);
    a->screen = entry->screen;
    entry->box.left = entry->screen.x + f->dx;
    entry->box.top = entry->screen.y + f->dy;
    entry->box.right = entry->box.left + f->width;
    entry->box.bottom = entry->box.top + f->height;
    entry->icon = a;
    return a;
}

// 08027424
void select_icon(Actor *a) {
    RemapCycle *cycle = ALLOCATE(sizeof *cycle);
    if (cycle) {
        cycle->methods = TABLE_RemapCycleState;
        cycle->clock = 0;
    }
    SET_MOVEMENT(a, cycle);
    a->flags = 40;
}

// 08027448
void release_scanner_icon(Actor *a) {
    a->flags = 56;
    RESET_MOVEMENT(a);
}

// 08027454
int scanner_icon_kind(const Actor *a) { return ENTRY_OF(a)->kind; }

int scanner_icon_health(const Actor *a) { return ENTRY_OF(a)->health; }

// 08027468
void change_icon_state(Actor *a) { SET_STATE(a, IDLE); }

// 08027484
void tick_remap_cycle(RemapCycle *cycle, Actor *a) {
    const void *table = ((const void *const *)DATA_teintes_cycle)[++cycle->clock >> 2 & 7];
    if (a->remap != table)
        REMAP_ACTOR(a, table);
}

// 080274A6
void leave_remap_cycle(RemapCycle *cycle) { RELEASE(cycle); }

// ---------------------------------------------------------------------------
// Player's mark in a screen rectangle that shows the entire card; it spins with it (table
// 0804D8A0).

// 080279E0
Spot *create_spot(Spot *s, const Rect *area) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    init_sprite(&s->sprite, 64);
    s->sprite.methods = TABLE_Spot;
    s->corner.x = area->left - 8;
    s->corner.y = area->top - 8;
    s->scale_x = DIVIDE(DISPLAY->width, (area->right - area->left) << 22);
    s->scale_y = DIVIDE(DISPLAY->height, (area->bottom - area->top) << 22);
    s->sprite.depth = 0;
    s->sprite.flags = 0;
    COPY_BYTES(tile_address(s->sprite.tile), SPOT_PIXELS, 64);
    return s;
}

// 08027A74
int draw_spot(const Spot *s, DrawList *list) {
    const Actor *player = PLAYER;
    if (!player)
        return 0;
    uint32_t *o = next_object(list);
    uint16_t *m = list->affine;
    uint32_t index = list->index;
    list->affine = m + 16;
    list->index = index + 1;
    Point p = to_pixels(player->place);
    int x = (p.x * s->scale_x >> 22) + s->corner.x, y = (p.y * s->scale_y >> 22) + s->corner.y;
    o[0] = (at_point(0x2300, x, y) & ~(31u << 25)) | index << 27 >> 2;
    o[1] = (o[1] & ~0x3FFu) | (s->sprite.tile & 0x3FF);
    m[3] = DISPLAY->matrix[0] >> 2;
    m[11] = DISPLAY->matrix[1] >> 2;
    m[7] = DISPLAY->matrix[2] >> 2;
    m[15] = DISPLAY->matrix[3] >> 2;
    return 0;
}

// 08027B18
int spot_message(const Spot *s, int kind) {
    if (kind == 11)
        COPY_BYTES(tile_address(s->sprite.tile), SPOT_PIXELS, 64);
    return 0;
}
