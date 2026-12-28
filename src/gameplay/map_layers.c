// Layers of tiles on the map.
#include "../addresses.h"
#include <stdint.h>

typedef struct AffineLayer AffineLayer;
typedef struct Display Display;
typedef struct StillSpec StillSpec;
typedef struct TileLayer TileLayer;
typedef struct ZoneSpec ZoneSpec;

// Animated tiles. An image begins with its duration; the rest is compressed.
typedef struct {
    uint32_t delay;
    uint8_t data[];
} TileImage;

typedef struct {
    uint8_t count, tiles;
    uint16_t first;
    const TileImage *images[];
} TileImages;

// Layer: methods 0 destroy, 4 display, 8 follow the camera, 16 look for a tile under a point.
typedef struct {
    uintptr_t methods;
} Layer;

typedef struct LayerSpec {
    Layer *(*create)(int index, const struct LayerSpec *spec);
} LayerSpec;

// Set of decor on the map, 24 bytes.
typedef struct {
    uint8_t bytes[24];
} Part;

// Action area: common basis for manufacturers of map_screen.c.
struct ZoneSpec {
    union {
        uintptr_t create;                               // +0
        void *(*create_voidzonespec)(const ZoneSpec *); // +0
    };
    uintptr_t (*source)(void); // +4
    uint32_t box[2];           // +8
};
_Static_assert(sizeof(ZoneSpec) == 16, "ZoneSpec");

// Map chart (one per variant).
typedef struct {
    uint16_t blend;                      // +0
    uint8_t alpha_a, alpha_b;            // +2
    uint8_t layer_control[4];            // +4
    uint16_t max_x, max_y;               // +8: camera terminals plus one
    int32_t animation_count;             // +12
    const TileImages *const *animations; // +16
    const LayerSpec *layers[4];          // +20
    int32_t part_count;                  // +36
    const Part *parts;                   // +40
    int32_t unknown44[2];
    const void *grids[2];           // +52: compressed collision grids
    int32_t flight;                 // +60: 1 for overflight maps
    int32_t zone_count;             // +64
    const ZoneSpec *const *zones;   // +68
    const uint32_t *tile_index;     // +72: compressed list of tiles; its size in bytes is in +4
    const void *const *tile_blocks; // +76: compressed blocks of 256 tiles
} MapSpec;

// Display object 03000F30 (LoG2). The first 96 bytes are the camera of map.c; positions in 1/1024
// pixel.
struct Display {
    int32_t x;         // +0: in 1/1024 steps, 256 steps per turn
    int32_t y;         // +4
    int32_t height;    // +8
    int32_t angle;     // +12: 256 × 1024 per tower
    int32_t pitch;     // +16: heading, inclination
    int32_t right;     // +20: screen in pixels
    int32_t left;      // +24: corner of screen, in pixels
    int32_t top;       // +28: corner of the screen, in pixels
    int32_t draw_y;    // +32: screen in pixels
    int32_t dx;        // +36: screen in pixels
    int32_t dy;        // +40: offset screen
    int32_t last_left; // +44: offset screen
    int32_t last_top;  // +48: tremor shift
    int32_t frames;    // +52: tremor shift
    union {
        struct {
            int32_t matrix[6];   // +56
            const uint8_t *map;  // +80: card card, kind in +60
            int32_t width;       // +84
            int32_t height_word; // +88
        };
        struct {
            int32_t last_left_word;  // +56
            int32_t last_top_word;   // +60
            int32_t frames_word;     // +64
            int32_t matrix_word6[6]; // +68: plan
        };
    };
    union {
        int32_t matrix3[12]; // +92: space
        struct {
            uint16_t max_x;   // +92
            uint16_t max_y;   // +94
            uint8_t alpha_b;  // +96
            uint8_t alpha_a;  // +97
            uint16_t control; // +98: DISPCNT
            uint16_t blend;   // +100
            uint8_t skip102_37[2];
            int32_t suspended;        // +104: registers are no longer written
            uint32_t *grids[3];       // +108: 256 × 256 bits, one per 8 pixels box, raised if free
            int32_t layer_control[4]; // +120
        };
    };
    const MapSpec *map_mapspec; // +140
    int32_t flight;             // +144: not zero on the world map overflew
    int32_t width_word;         // +148
    int32_t map_height;         // +152
    uint16_t max_x_uhalf;       // +156
    uint16_t max_y_uhalf;       // +158
    uint8_t alpha_b_bytes;      // +160
    uint8_t alpha_a_bytes;      // +161
    uint16_t control_uhalf;     // +162: DISPCNT
    uint16_t blend_uhalf;       // +164
    uint8_t unknown166[2];
    uint32_t *grids_uword3[3];      // +168: 256 × 256 bits, one per 8 pixels box, raised if free
    int32_t layer_control_word4[4]; // +180
};
_Static_assert(sizeof(Display) == 196, "Display");

typedef struct {
    int32_t x, y;
} Point;

// Layer in tiles: w × h grid compressed blocks of 32 × 32 boxes.
typedef struct {
    uintptr_t create;
    int32_t scale_x, scale_y; // +04: not per camera pixel
    int32_t x, y;             // +0C
    uint8_t w, h;             // +14
    int16_t unknown16;
    const void *blocks[]; // +18
} TileSpec;

// Layer in tiles: 2 × 2 blocks of 32 × 32 boxes around the camera.
struct TileLayer {
    uintptr_t methods; // +0
    uint8_t index;     // +4
    uint8_t unknown5[3];
    const TileSpec *spec; // +8
    int32_t level;        // +12: value rendered by the tile search
    union {
        const uint8_t *shown[4];         // +16: 2 × 2 blocks visible
        const uint16_t *shown_uhalf4[4]; // +16
    };
    uint8_t loaded[4];      // +32: block of each memory box, 255 if empty
    Point cell;             // +36: first block visible
    Point cell_pixels;      // +44: its corner, in pixels
    Point camera_shift;     // +52: less camera layer position, from this corner
    int32_t scale_x;        // +60: copy of the form; 08007FE8 moves x and y
    int32_t scale_y;        // +64: copy of the form; 08007FE8 moves x and y
    int32_t x;              // +68: copy of the form; 08007FE8 moves x and y
    int32_t y;              // +72: copy of the form; 08007FE8 moves x and y
    uint8_t cache[4][2048]; // +76
};
_Static_assert(sizeof(TileLayer) == 8268, "TileLayer");

// Sloping layer: 32 × 32-box blocks of one byte, world repeated.
typedef struct {
    uintptr_t create;
    uint8_t w, h, pad6[2];
    const void *blocks[]; // +8
} AffineSpec;

struct AffineLayer {
    uintptr_t methods;       // +0
    const AffineSpec *spec;  // +4
    const uint8_t *shown[9]; // +8: the 3 × 3 blocks around the camera
    int32_t loaded[9];       // +44: block number of each memory box
    Point cell;              // +80
    union {
        uint8_t cache[9][1024]; // +88
        struct {
            int32_t pitch;                     // +88: values for which both tables are fair
            int32_t height;                    // +92: values for which the two tables are correct
            int32_t distance[104];             // +96: distance to the ground, lines 56 to 159
            int32_t width[104];                // +512: line scale
            uint8_t cache_bytes91024[9][1024]; // +928
        };
    };
};
_Static_assert(sizeof(AffineLayer) == 10144, "AffineLayer");

// Layer of one block, which can scroll alone.
struct StillSpec {
    uintptr_t create; // +0
    int32_t scale;    // +4: not even on both axes
    uint8_t unknown8[4];
    int32_t x;             // +12
    int32_t y;             // +16
    int32_t speed_x;       // +20: per image
    int32_t speed_y;       // +24: per image
    const uint32_t *block; // +28
};
_Static_assert(sizeof(StillSpec) == 32, "StillSpec");

typedef struct {
    int32_t ac, bd, x, y;
} Line; // registers 04000020 to 0400002F

typedef struct {
    uintptr_t methods;
    uint8_t index, pad5[3];
    const StillSpec *spec; // +8
} StillLayer;

typedef struct {
    uint32_t source, target;
    uint16_t count, control;
} Dma;

typedef struct {
    uintptr_t methods;
    uint8_t index; // +04
} BlankLayer;

// Horizon: two screens side by side, which rotate with the angle of view.
typedef struct {
    uintptr_t create;
    const void *blocks[2]; // +04
} HorizonSpec;

typedef struct {
    uintptr_t methods;
    uint8_t index, pad5[3];
    uint8_t cells[2][2048]; // +08
} HorizonLayer;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef void (*Void1)(void *);

// Sloping layer: 32 × 32-box blocks of one byte, world repeated.
typedef struct {
    uintptr_t create;
    uint8_t w, h, pad6[2];
    const uint32_t *blocks[]; // +8
} AffineSpecB;

typedef struct {
    uintptr_t methods;
    uint32_t box[2];
    uintptr_t source;
} Zone;
#define REG8(a) (*(volatile uint8_t *)(a))
#define REG16(a) (*(volatile uint16_t *)(a))

// Engine objects. The cartridge passes through the pointer tables 08071018, 080716A0 and
// 080716C4.
#define IRQ_HANDLERS ((uintptr_t *)RAM_interrupts)

#define DISPLAY ((Display *)RAM_display)

// Data.
#define NO_CELLS ((const uint8_t *)DATA_no_cells) // empty block

#define TILT ((const int16_t *)DATA_tilt)              // by line: angle added to inclination
#define LINE_WIDTH ((const uint16_t *)DATA_line_width) // per line
#define SINE ((const int32_t *)DATA_sine)
#define COSECANT ((const int32_t *)DATA_cosecant)

// Functions of other tranches.
#define FN(type, address) ((type)((address) | 1))

#define CREATE_TILE_LAYER FN(Layer *(*)(void *, int, const void *), ROM_create_tile_layer)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define UNPACK FN(void (*)(const void *, void *), ROM_unpack_03d940)
#define COPY FN(void (*)(void *, const void *, uint32_t), ROM_copy_words)
#define DMA3 (*(volatile Dma *)IO_DMA3SAD)
#define AFFINE_SCREEN (MEM_VRAM + 0xf000) // 64 × 64 byte cells
#define FILL FN(void (*)(void *, uint32_t, uint32_t), ROM_fill_words)
#define COPY_CELLS FN(void (*)(void *, const void *, uint32_t), ROM_copy_halves)
#define SCREEN (MEM_VRAM + 0xe000) // tiles cards, 2 Kio per layer
#define SCROLL ((volatile uint16_t(*)[2])IO_BG0HOFS)
#define NO_TILES ((const uint8_t *)DATA_no_tiles)   // empty block
#define SHOWN_FROM ((const Point *)DATA_shown_from) // left and upper margin: 8, 48
#define CALL(type, address) ((type)(address))
#define FREE (ROM_free_block | 1)
#define ALLOC (ROM_allocate_block | 1)

// Empty barriers: the value passes through a register; memory is reread. As in the ROM.
#define KEEP(v) __asm__("" : "+r"(v))

void load_tile_blocks(TileLayer *l, const Point *cell);
void copy_tile_layer(const TileLayer *l, const Point *at);

// The methods are arranged in offsets relative to the beginning of their table.
static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

// Copy "rows" lines of double "count" boxes, 32 bytes per block line, 64 per screen line.
static void send_affine_rows(uint32_t source, uint32_t target, unsigned count, int rows) {
    for (; rows > 0; rows--, source += 32, target += 64) {
        DMA3.source = source;
        DMA3.target = target;
        DMA3.count = count;
        DMA3.control = 0x8000;
    }
}

// Value of a 256 input table between two steps, reduced from 16 to 10 bits of fraction.
static int interpolate(const int32_t *table, int at) {
    int i = at >> 10, part = at & 1023;
    return (table[i & 255] * (1024 - part) + table[(i + 1) & 255] * part) >> 16;
}

static int distance(int v) { return v < 0 ? -v : v; }
static uint8_t *layer_screen(int index) { return (uint8_t *)SCREEN + index * 2048; }

static void draw_tile_layer(TileLayer *l, const Display *d, int always) {
    int x = (d->left * l->scale_x + l->x + d->last_top) >> 10,
        y = (d->top * l->scale_y + l->y + d->frames) >> 10;
    Point at = {x - SHOWN_FROM->x, y - SHOWN_FROM->y};
    Point cell = {at.x >> 8, at.y >> 8};
    if (always || cell.x != l->cell.x || cell.y != l->cell.y)
        load_tile_blocks(l, &cell);
    copy_tile_layer(l, &at);
    SCROLL[l->index][0] = x;
    SCROLL[l->index][1] = y;
    l->camera_shift.x = x - d->left - l->cell_pixels.x;
    l->camera_shift.y = y - d->top - l->cell_pixels.y;
}

// 08007A28
void start_blank_layer(const BlankLayer *l) { FILL(layer_screen(l->index), 0, 2048); }

// 08007A3E.
void tick_blank_layer(void) {}

// 08007A40.
BlankLayer *make_blank_layer(int index) {
    BlankLayer *l = ALLOCATE(sizeof *l);
    if (l) {
        l->index = index;
        l->methods = TABLE_BlankLayer;
    }
    return l;
}

// 08007A60.
HorizonLayer *create_horizon_layer(HorizonLayer *l, int index, const HorizonSpec *spec) {
    if (!l && !(l = ALLOCATE(sizeof *l)))
        return 0;
    l->index = index;
    l->methods = TABLE_HorizonLayer;
    for (int i = 0; i < 2; i++) {
        if (spec->blocks[i])
            UNPACK(spec->blocks[i], l->cells[i]);
        else
            FILL(l->cells[i], 0, 2048);
    }
    return l;
}

// 08007B62
HorizonLayer *make_horizon_layer(int index, const HorizonSpec *spec) {
    return create_horizon_layer(0, index, spec);
}

// 08007AB4
void copy_horizon_layer(const HorizonLayer *l, int scroll) {
    int page = scroll >> 8 & 1;
    int column = scroll >> 3 & 30; // squares, in pairs
    uint8_t *screen = layer_screen(l->index);
    for (int row = 0; row < 32; row++)
        COPY(screen + 64 * row + 2 * column, l->cells[page] + 64 * row + 2 * column,
             2 * (32 - column));
    if (!column)
        return;
    for (int row = 0; row < 32; row++)
        COPY(screen + 64 * row, l->cells[page ^ 1] + 64 * row, 2 * column);
}

// 08007B26
void tick_horizon_layer(const HorizonLayer *l, const Display *d) {
    int scroll = d->angle * 8 >> 10;
    SCROLL[l->index][0] = scroll;
    SCROLL[l->index][1] = 0;
    copy_horizon_layer(l, scroll);
}

// 08007B78
TileLayer *create_tile_layer(TileLayer *l, int index, const TileSpec *spec) {
    if (!l && !(l = ALLOCATE(sizeof *l)))
        return 0;
    l->index = index;
    l->methods = TABLE_TileLayer;
    l->spec = spec;
    for (int i = 0; i < 4; i++) {
        l->loaded[i] = 255;
        l->shown[i] = NO_TILES;
    }
    l->level = spec->unknown16;
    l->scale_x = spec->scale_x;
    l->scale_y = spec->scale_y;
    l->x = l->spec->x;
    l->y = l->spec->y;
    int count = l->spec->w * l->spec->h;
    if (count > 4)
        return l;
    for (int i = 0; i < count; i++) {
        const void *block = l->spec->blocks[i];
        if (!block)
            continue;
        l->loaded[i] = i;
        UNPACK(block, l->cache[i]);
    }
    return l;
}

// 08007C12
void load_tile_blocks(TileLayer *l, const Point *cell) {
    uint32_t buffer[512];
    int wanted[4] = {255, 255, 255, 255};
    unsigned done = 0, used = 0; // one bit per block, one bit per memory box
    for (int y = 0; y < 2; y++) {
        int row = cell->y + y;
        if (row < 0 || row >= l->spec->h) {
            done |= 3 << 2 * y;
            continue;
        }
        for (int x = 0; x < 2; x++) {
            int column = cell->x + x;
            if (column < 0 || column >= l->spec->w)
                done |= 1 << (2 * y + x);
            else
                wanted[2 * y + x] = row * l->spec->w + column;
        }
    }
    for (int i = 0; i < 4; i++) {
        if (wanted[i] == 255) {
            l->shown[i] = NO_TILES;
        } else if (!l->spec->blocks[wanted[i]]) {
            l->shown[i] = NO_TILES;
            done |= 1 << i;
        } else {
            for (int k = 0; k < 4; k++)
                if (l->loaded[k] == wanted[i]) {
                    used |= 1 << k;
                    done |= 1 << i;
                    l->shown[i] = l->cache[k];
                    break;
                }
        }
    }
    for (int i = 0; i < 4; i++) {
        if (done & 1 << i)
            continue;
        for (int k = 0; k < 4; k++) {
            if (used & 1 << k)
                continue;
            used |= 1 << k;
            l->loaded[k] = wanted[i];
            l->shown[i] = l->cache[k];
            UNPACK(l->spec->blocks[wanted[i]], buffer);
            COPY(l->cache[k], buffer, 2048);
            break;
        }
    }
    l->cell = *cell;
    l->cell_pixels.x = cell->x << 8;
    l->cell_pixels.y = cell->y << 8;
}

// 08007D98
void copy_tile_layer(const TileLayer *l, const Point *at) {
    int x = at->x >> 3 & 31, y = at->y >> 3 & 31;
    uint8_t *screen = layer_screen(l->index);
    for (int row = y; row < 32; row++)
        COPY_CELLS(screen + 64 * row + 2 * x, l->shown[0] + 64 * row + 2 * x, 2 * (32 - x));
    if (x)
        for (int row = y; row < 32; row++)
            COPY_CELLS(screen + 64 * row, l->shown[1] + 64 * row, 2 * x);
    for (int row = 0; row < y; row++)
        COPY_CELLS(screen + 64 * row + 2 * x, l->shown[2] + 64 * row + 2 * x, 2 * (32 - x));
    if (x)
        for (int row = 0; row < y; row++)
            COPY_CELLS(screen + 64 * row, l->shown[3] + 64 * row, 2 * x);
}

// 08007E84
void start_tile_layer(TileLayer *l, const Display *d) { draw_tile_layer(l, d, 1); }

void tick_tile_layer(TileLayer *l, const Display *d) { draw_tile_layer(l, d, 0); }

// 08007FE8
void offset_tile_layer(TileLayer *l, const Point *by) {
    l->x = l->spec->x + by->x * 1024;
    l->y = l->spec->y + by->y * 1024;
}

// 0800800A
int tile_layer_hit(const TileLayer *l, const Point *at, int *level) {
    int x = at->x + l->camera_shift.x, y = at->y + l->camera_shift.y;
    int column = x >> 8, row = y >> 8;
    if (column < 0 || row < 0 || column >= 2 || row >= 2)
        return 0;
    if (!l->shown_uhalf4[row * 2 + column][(y >> 3 & 31) * 32 + (x >> 3 & 31)])
        return 0;
    *level = l->level;
    return 1;
}

// 08008086
Layer *make_tile_layer(int index, const void *spec) { return CREATE_TILE_LAYER(0, index, spec); }

// 08008098
void load_affine_line(void) {
    int line = REG8(IO_VCOUNT);
    if (line < 55 || line >= 160)
        return;
    *(Line *)IO_BG2PA = ((const Line *)DISPLAY->grids_uword3[0])[line + 1];
}

// 080080C0
AffineLayer *create_affine_layer(AffineLayer *l, const AffineSpec *spec) {
    if (!l && !(l = ALLOCATE(sizeof(AffineLayer))))
        return l;
    l->methods = TABLE_AffineLayer;
    l->spec = spec;
    l->height = 0;
    for (int i = 0; i < 9; i++) {
        l->loaded[i] = 255;
        l->shown[i] = NO_CELLS;
    }
    int count = l->spec->w * l->spec->h;
    if (count <= 9)
        for (int i = 0; i < count; i++)
            if (l->spec->blocks[i]) {
                l->loaded[i] = i;
                UNPACK(l->spec->blocks[i], l->cache_bytes91024[i]);
            }
    IRQ_HANDLERS[1] = (ROM_load_affine_line | 1);
    REG16(IO_IE) |= 2;
    REG16(IO_BG2PB) = 0;
    REG16(IO_BG2PD) = 0;
    return l;
}

// 08008192
void copy_affine_layer(const AffineLayer *l, const Display *d) {
    int base_x = d->x >> 10 & ~255, base_y = d->y >> 10 & ~255;
    int left = (d->left - base_x) >> 4, top = (d->top - base_y) >> 3; // pairs of boxes, lines
    int right = (d->draw_y - base_x + 15) >> 4, bottom = (d->dx - base_y + 7) >> 3;
    uint32_t across = base_x >> 3 & 32, down = base_y << 3 & 2048;
    int first = left > 0 ? left : 0, last = right < 16 ? right : 16;
    int edge = left & 15;

    for (int band = 0; band < 3; band++) {
        int start = top > 0 ? top : 0, end = bottom < 32 ? bottom : 32;
        if (band == 0) {
            if (top >= 0)
                continue;
            start = top & 31;
            end = 32;
        } else if (band == 2) {
            if (bottom <= 32)
                break;
            start = 0;
            end = bottom & 31;
        }
        int rows = end - start;
        uint32_t target = AFFINE_SCREEN + (band == 1 ? down : down ^ 2048) + 64 * start;
        uint32_t from[3];
        for (int i = 0; i < 3; i++)
            from[i] = (uintptr_t)l->shown[3 * band + i] + 32 * start;
        if (left < 0)
            send_affine_rows(from[0] + 2 * edge, target + (across ^ 32) + 2 * edge, 16 - edge,
                             rows);
        if (first != last)
            send_affine_rows(from[1] + 2 * first, target + across + 2 * first, last - first, rows);
        if (right > 16)
            send_affine_rows(from[2], target + (across ^ 32), right - 16, rows);
    }
}

// 08008598
void load_affine_blocks(AffineLayer *l, const Point *cell) {
    uint8_t buffer[1024] __attribute__((aligned(4)));
    int wanted[9], *next = wanted;
    unsigned done = 0, used = 0; // one bit per block, one bit per memory box
    for (int dy = -1; dy <= 1; dy++) {
        int y = cell->y + dy, h = l->spec->h;
        if (y < 0)
            y += h;
        else if (y >= h)
            y -= h;
        for (int dx = -1; dx <= 1; dx++) {
            int x = cell->x + dx, w = l->spec->w;
            if (x < 0)
                x += w;
            else if (x >= w)
                x -= w;
            *next++ = y * w + x;
        }
    }
    for (int i = 0; i < 9; i++) {
        if (!l->spec->blocks[wanted[i]]) {
            l->shown[i] = NO_CELLS;
            done |= 1 << i;
            continue;
        }
        for (int k = 0; k < 9; k++)
            if (l->loaded[k] == wanted[i]) {
                used |= 1 << k;
                done |= 1 << i;
                l->shown[i] = l->cache_bytes91024[k];
                break;
            }
    }
    for (int i = 0; i < 9; i++) {
        if (done & 1 << i)
            continue;
        for (int k = 0; k < 9; k++) {
            if (used & 1 << k)
                continue;
            used |= 1 << k;
            l->loaded[k] = wanted[i];
            l->shown[i] = l->cache_bytes91024[k];
            UNPACK(l->spec->blocks[wanted[i]], buffer);
            COPY(l->cache_bytes91024[k], buffer, sizeof buffer);
            break;
        }
    }
    l->cell = *cell;
}

// 080086D8
void compute_affine_lines(AffineLayer *l, const Display *d) {
    if (l->pitch != d->pitch || l->height != d->height) {
        l->pitch = d->pitch;
        l->height = d->height;
        for (int n = 56; n < 160; n++) {
            int angle = d->pitch + TILT[n];
            int away = d->height * interpolate(COSECANT, angle) >> 10; // Eye to the ground
            l->distance[n - 56] = away * interpolate(SINE, angle + (64 << 10)) >> 10;
            l->width[n - 56] = LINE_WIDTH[n] * away >> 10;
        }
    }
    for (int n = 56; n < 160; n++) {
        int distance = l->distance[n - 56], width = l->width[n - 56];
        int x = (d->x - (d->matrix_word6[1] * distance >> 10)) >> 2;
        int y = (d->y - (d->matrix_word6[3] * distance >> 10)) >> 2;
        int a = d->matrix_word6[0] * width * 10 >> 23, c = d->matrix_word6[2] * width * 10 >> 23;
        Line *line = (Line *)DISPLAY->grids_uword3[0] + n;
        line->x = x - 120 * a; // from column 120 to left edge
        line->ac = a;
        line->bd = c;
        line->y = y - 120 * c;
    }
}

// 0800884C
void start_affine_layer(AffineLayer *l, const Display *d) {
    Point cell = {d->x >> 18, d->y >> 18};
    load_affine_blocks(l, &cell);
    copy_affine_layer(l, d);
    compute_affine_lines(l, d);
}

// 0800887C
void tick_affine_layer(AffineLayer *l, const Display *d) {
    Point cell = {d->x >> 18, d->y >> 18};
    if (cell.x != l->cell.x || cell.y != l->cell.y)
        load_affine_blocks(l, &cell);
    copy_affine_layer(l, d);
    compute_affine_lines(l, d);
}

// 080088BC
AffineLayer *make_affine_layer(int index, const AffineSpec *spec) {
    (void)index;
    return create_affine_layer(0, spec);
}

// 080088E6
void start_still_layer(StillLayer *l, const Display *d) {
    uint8_t buffer[2048] __attribute__((aligned(4)));
    UNPACK(l->spec->block, buffer);
    COPY((void *)((MEM_VRAM + 0xe000) + 2048 * l->index), buffer, sizeof buffer);
    ((void (*)(StillLayer *, const Display *))method(l, 8))(l, d);
}

// 08008924
void scroll_still_layer(StillLayer *l, const Display *d) {
    const StillSpec *s = l->spec;
    int x = s->scale * d->left + s->x + d->last_top + s->speed_x * d->frames_word;
    int y = s->scale * d->top + s->y + d->frames + s->speed_y * d->frames_word;
    REG16(IO_BG0HOFS + 4 * l->index) = x >> 10;
    REG16(IO_BG0VOFS + 4 * l->index) = y >> 10;
}

// 0800965C
void display_end_frame(Display *d) {
    const uintptr_t *objects = (const uintptr_t *)DATA_in_display_end_frame;
    KEEP(objects);
    ((void (*)(uintptr_t, Display *))(ROM_map_finish_layers | 1))(objects[0], d);
    ((void (*)(uintptr_t))(ROM_tick_animated_tiles | 1))(objects[1]);
}

// 08009930
__attribute__((optimize("O2"))) void fill_cells(const Rect *box, uint32_t *grid, int free) {
    int left = box->left < 0 ? 0 : box->left >> 3;
    int top = box->top < 0 ? 0 : box->top >> 3;
    int right = box->right >= 2048 ? 256 : (box->right + 7) >> 3;
    int bottom = box->bottom >= 2048 ? 256 : (box->bottom + 7) >> 3;
    if (left >= right)
        return;
    // By 32-box words rather than by box like the ROM.
    int word = left >> 5, words = ((right - 1) >> 5) - word;
    uint32_t first = ~0u << (left & 31), last = ~0u >> (-right & 31);
    if (!words)
        first &= last;
    for (int y = top; y < bottom; y++) {
        uint32_t *cell = grid + 8 * y + word, mask = first;
        for (int n = words;; mask = --n ? ~0u : last, cell++) {
            if (free)
                *cell |= mask;
            else
                *cell &= ~mask;
            if (!n)
                break;
        }
    }
}

// 08008174
void destroy_affine_layer(AffineLayer *l, int release) {
    REG16(IO_IE) &= ~2;
    l->methods = TABLE_Layer;
    if (release)
        CALL(Void1, FREE)(l);
}

// 080088C8
StillLayer *create_still_layer(StillLayer *l, int index, const StillSpec *spec) {
    if (!l && !(l = ALLOCATE(sizeof(StillLayer))))
        return l;
    l->index = index;
    l->methods = TABLE_StillLayer;
    l->spec = spec;
    return l;
}

StillLayer *make_still_layer(int index, const StillSpec *spec) {
    return create_still_layer(0, index, spec);
}

// 08009AEC
Zone *create_zone(Zone *z, const ZoneSpec *spec) {
    z->methods = TABLE_Zone;
    z->box[0] = spec->box[0];
    z->box[1] = spec->box[1];
    z->source = spec->source();
    return z;
}
