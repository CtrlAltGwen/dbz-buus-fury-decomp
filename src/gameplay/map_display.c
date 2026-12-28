// Map display: layers, free boxes, animated tiles.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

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
typedef struct {
    int16_t image;
    int16_t delay;
    const TileImages *images;
} TileAnimation;

typedef struct {
    uint16_t used;        // +0: fixed tiles of the map
    uint16_t free;        // +2: tiles remaining before the first animated tile
    int32_t count;        // +4
    TileAnimation list[]; // +8
} AnimatedTiles;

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

// Action zone. Method 0: Destroy.
typedef struct ZoneSpec {
    void *(*create)(const struct ZoneSpec *spec);
} ZoneSpec;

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

// Map display and camera. 1/1024 pixel positions, 1/1024 pitch angles (256 steps per turn).
typedef struct {
    int32_t x, y, height; // +0
    int32_t angle, pitch; // +12: heading, inclination
    int32_t unknown20;
    int32_t left, top, right, bottom; // +24: screen in pixels
    int32_t draw_x, draw_y;           // +40: offset screen
    int32_t dx, dy;                   // +48: shaking
    int32_t last_left, last_top;      // +56
    int32_t frames;                   // +64
    int32_t matrix[6];                // +68: plan
    int32_t matrix3[12];              // +92: space
    const MapSpec *map;               // +140
    int32_t flight;                   // +144
    int32_t width, map_height;        // +148
    uint16_t max_x, max_y;            // +156
    uint8_t alpha_b, alpha_a;         // +160
    uint16_t control;                 // +162: DISPCNT
    uint16_t blend, pad166;           // +164
    uint32_t *grids[3];               // +168: 256 × 256 bits, one per 8 pixels box, raised if free
    int32_t layer_control[4];         // +180
} Display;

struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown17[399];
    Point at; // +416: in 1/256 of pixel
};

#define REG8(a) (*(volatile uint8_t *)(a))
#define REG16(a) (*(volatile uint16_t *)(a))
#define LAYERS ((Layer **)RAM_layers)
#define SAVED_DISPLAY (*(Display **)RAM_saved_display)
#define TILES ((AnimatedTiles *)RAM_tiles)
#define ACTORS ((void *)RAM_actors)
#define CAMERA ((void *)RAM_camera)
#define LAYER_BASE ((const uint16_t(*)[4])DATA_layer_base) // BGxCNT by type of card

// Functions of other tranches.
#define FN(type, address) ((type)((address) | 1))

#define DEFAULT_LAYER FN(Layer *(*)(int, const void *), ROM_make_blank_layer)
#define CREATE_SCALED_PART                                                                         \
    FN(Actor *(*)(void *, const Part *, Actor *, int), ROM_create_scaled_piece)
#define CREATE_SCALED_GROUP FN(Actor *(*)(void *, const MapSpec *), ROM_create_scaled_group)
#define CREATE_PART FN(Actor *(*)(void *, const Part *, Actor *, int), ROM_create_flat_piece)
#define CREATE_PART_GROUP FN(Actor *(*)(void *, const MapSpec *), ROM_create_flat_group)
#define ADD_ACTOR(a) FN(void (*)(void *, Actor *), ROM_append_actor)(ACTORS, a)
#define CLEAR_ACTORS FN(void (*)(void *), ROM_clear_actors)
#define CAMERA_RESET FN(void (*)(void *), ROM_camera_stop)
#define FLIGHT_VIEW FN(void (*)(Display *), ROM_compute_flight)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define FREE FN(void (*)(void *), ROM_free_block)
#define UNPACK FN(void (*)(const void *, void *), ROM_unpack_03d940)
#define SQUARE_ROOT FN(int (*)(unsigned), ROM_square_root)
#define COPY_BYTES FN(void (*)(void *, const void *, uint32_t), ROM_copy_block)

// Relay to fast memory.
#define UNPACK_IMAGE FN(void (*)(void *, const void *), ROM_unpack)

#define FILL FN(void (*)(uint32_t, uint32_t, uint32_t), ROM_fill_words)
#define COPY FN(void (*)(void *, const void *, uint32_t), ROM_copy_words)

// Slice functions already worn in src/gameplay.
#define UPDATE_LAYERS FN(void (*)(Layer **, const Display *), ROM_map_update_layers)

#define CREATE_LAYERS FN(void (*)(Layer **, const MapSpec *), ROM_map_create_layers)
#define TILES_CLEAR FN(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)

// The methods are arranged in offsets relative to the beginning of their table.
static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

#define DESTROY(o) ((void (*)(void *, int))method(o, 0))(o, 1)
void load_map_tiles(AnimatedTiles *t, const MapSpec *map);
void init_animated_tiles(AnimatedTiles *t, const MapSpec *map);

// Are all the boxes affected by a ground right-of-way free?
static int box_clear(const uint32_t *grid, int x, int y, const uint8_t *size) {
    Rect box = {x, y, x + size[0], y + size[1]};
    return TILES_CLEAR(&box, grid);
}

// 08009220
void reset_layers(Layer **layers) {
    for (int i = 0; i < 4; i++) {
        if (layers[i])
            DESTROY(layers[i]);
        layers[i] = DEFAULT_LAYER(i, 0);
    }
}

// 0800927E
void replace_layer(Layer **layers, int i, Layer *layer) {
    if (layers[i])
        DESTROY(layers[i]);
    layers[i] = layer;
}

// 080092BC
void map_finish_layers(Layer **layers, Display *d) {
    for (int i = 0; i < 4; i++)
        ((void (*)(Layer *, Display *))method(layers[i], 8))(layers[i], d);
    d->last_left = d->left;
    d->last_top = d->top;
    d->frames++;
}

// 080092EA
int find_layer_hit(Layer **layers, const Point *at, int least, const int32_t *control) {
    int level = 0;
    for (int i = 0; i < 4; i++)
        if (control[i] >= least &&
            ((int (*)(Layer *, const Point *, int *))method(layers[i], 16))(layers[i], at, &level))
            break;
    return level;
}

// 0800938C
void show_map_layers(Display *d, int clear) {
    if (clear) {
        FILL(MEM_PALETTE, 0, 512);
        FILL((MEM_PALETTE + 0x200), 0, 512);
    }
    const MapSpec *map = d->map;
    init_animated_tiles(TILES, map);
    CREATE_LAYERS(LAYERS, map);
    load_map_tiles(TILES, map);
    UPDATE_LAYERS(LAYERS, d);
    const uint16_t *base = LAYER_BASE[map->flight];
    for (int i = 0; i < 4; i++)
        REG16(IO_BG0CNT + 2 * i) = base[i] + d->layer_control[i];
    REG16(IO_BLDCNT) = d->blend;
    REG8(IO_BLDALPHA) = d->alpha_a;
    REG8(0x04000053) = d->alpha_b;
    REG16(IO_DISPCNT) = d->control;
}

// 08009420
void load_map_parts(Display *d, const MapSpec *map) {
    (void)d;
    CLEAR_ACTORS(ACTORS);
    if (!map->part_count)
        return;
    if (map->flight) {
        Actor *group = CREATE_SCALED_GROUP(0, map);
        ADD_ACTOR(group);
        for (int i = 1; i < map->part_count; i++)
            ADD_ACTOR(CREATE_SCALED_PART(0, &map->parts[i], group, i));
    } else {
        Actor *group = CREATE_PART_GROUP(0, map);
        ADD_ACTOR(group);
        for (int i = 1; i < map->part_count; i++)
            ADD_ACTOR(CREATE_PART(0, &map->parts[i], group, i));
    }
}

// 080094B8
void map_camera(Display *d, const Point *at) {
    d->x = at->x;
    d->y = at->y;
    d->left = at->x >> 10;
    d->top = at->y >> 10;
    d->right = d->left + 240;
    d->bottom = d->top + 160;
    d->draw_x = (d->x + d->dx) >> 10;
    d->draw_y = (d->y + d->dy) >> 10;
}

// 080094F0
int map_clamp(Display *d, const Point *to) {
    int x = to->x < 0 ? 0 : to->x, y = to->y < 0 ? 0 : to->y;
    if (x > d->max_x)
        x = d->max_x;
    if (y > d->max_y)
        y = d->max_y;
    Point at = {x << 10, y << 10};
    map_camera(d, &at);
    return x == to->x && y == to->y;
}

// 0800953E
void init_map_display(Display *d, const MapSpec *map, const Point *at, int clear) {
    d->angle = 0;
    d->frames = 0;
    d->map = map;
    d->dx = d->dy = 0;
    d->flight = map->flight;
    for (int i = 0; i < 3; i++)
        if (!d->grids[i])
            d->grids[i] = ALLOCATE(8192);
    d->max_x = map->max_x - 1;
    d->max_y = map->max_y - 1;
    d->width = map->max_x + 239;
    d->map_height = map->max_y + 159;
    load_map_parts(d, map);
    UNPACK(map->grids[0], d->grids[0]);
    UNPACK(map->grids[1], d->grids[1]);
    COPY(d->grids[2], d->grids[0], 8192);
    CAMERA_RESET(CAMERA);
    if (map->flight) {
        d->pitch = 31 << 10;
        d->height = 60 << 10;
        d->x = (at->x + 112) << 10;
        d->y = (at->y + 76) << 10;
        FLIGHT_VIEW(d);
        d->control = 0x1741;
    } else {
        map_clamp(d, at);
        d->last_left = d->left;
        d->last_top = d->top;
        d->control = 0x1f40;
    }
    for (int i = 0; i < 4; i++)
        d->layer_control[i] = map->layer_control[i];
    d->blend = map->blend;
    d->alpha_a = map->alpha_a;
    d->alpha_b = map->alpha_b;
    show_map_layers(d, clear);
}

// 08009680
void display_reset(Display *d) {
    d->flight = 0;
    reset_layers(LAYERS);
}

// 08009692
void display_hide_layer(Display *d, int layer) {
    unsigned control = d->control & ~(256u << layer);
    d->control = control;
    REG16(IO_DISPCNT) = control;
}

void display_show_layer(Display *d, int layer) {
    unsigned control = d->control | 256u << layer;
    d->control = control;
    REG16(IO_DISPCNT) = control;
}

// 080096C4
void display_set_layer(Display *d, int layer, int value) {
    d->layer_control[layer] = value;
    REG16(IO_BG0CNT + 2 * layer) = LAYER_BASE[d->map->flight][layer] + value;
}

// 080096EA
void display_blend_layer(Display *d, int layer, int roles) {
    if (roles & 1)
        d->blend |= 1 << layer;
    else
        d->blend &= ~(1 << layer);
    if (roles & 2)
        d->blend |= 256 << layer;
    else
        d->blend &= ~(256 << layer);
    REG16(IO_BLDCNT) = d->blend;
}

// 08009728
void display_set_alpha(Display *d, int top, int under) {
    d->alpha_a = top * 656 >> 12;
    d->alpha_b = under * 656 >> 12;
    REG8(IO_BLDALPHA) = d->alpha_a;
    REG8(0x04000053) = d->alpha_b;
}

// 08009744
int display_move(Display *d, const Point *to) {
    Point p = *to;
    if (p.x < 0)
        p.x = 0;
    if (p.y < 0)
        p.y = 0;
    if (p.x >> 10 > d->max_x)
        p.x = d->max_x << 10;
    if (p.y >> 10 > d->max_y)
        p.y = d->max_y << 10;
    map_camera(d, &p);
    return p.x == to->x && p.y == to->y;
}

// 080097A6
void display_shift(Display *d, const Point *by) {
    d->dx = by->x;
    d->dy = by->y;
    d->draw_x = (d->x + d->dx) >> 10;
    d->draw_y = (d->y + d->dy) >> 10;
}

// 080097C2
int can_stand(const Display *d, const Point *at, const uint8_t *size) {
    return box_clear(d->grids[0], at->x, at->y, size);
}

// 080097EA
int box_clear_first(const Display *d, const Point *at, const uint8_t *size) {
    return box_clear(d->grids[0], at->x >> 8, at->y >> 8, size);
}

// 08009816
void find_free_place(Rect *out, const Display *d, const Point *from, const Point *size) {
    Rect box = {from->x, from->y, from->x + size->x, from->y + size->y};
    if (TILES_CLEAR(&box, d->grids[0])) {
        *out = box;
        return;
    }
    int base_x = from->x & ~7, base_y = from->y & ~7;
    for (int n = 0;; n++) {
        // The spiral round: two sides from the r × r corner, in a direction according to the r parity.
        int r = SQUARE_ROOT(n), step = n - r * r, x, y;
        if (r & 1) {
            int half = (r + 1) >> 1;
            if (step <= r)
                x = half, y = step - half + 1;
            else
                x = half - step + r, y = half;
        } else {
            int half = -r >> 1;
            if (step <= r)
                x = half, y = half - step + r;
            else
                x = step - r + half, y = half;
        }
        box.left = base_x + 8 * x;
        box.top = base_y + 8 * y;
        box.right = box.left + size->x;
        box.bottom = box.top + size->y;
        if (TILES_CLEAR(&box, d->grids[0]))
            break;
    }
    *out = box;
}

// 08009904
int box_clear_third(const Display *d, const Point *at, const uint8_t *size) {
    return box_clear(d->grids[2], at->x >> 8, at->y >> 8, size);
}

// 080099A4
int display_level_at(const Display *d, const Point *at, int depth) {
    return find_layer_hit(LAYERS, at, depth >> 4, d->layer_control);
}

// 080099B6
void display_save(Display *d) {
    Display *copy = ALLOCATE(sizeof(Display));
    if (copy)
        COPY_BYTES(copy, d, sizeof(Display));
    SAVED_DISPLAY = copy;
    for (int i = 0; i < 3; i++)
        d->grids[i] = ALLOCATE(8192);
    d->flight = 0;
}

// 08009A2A
void display_restore(Display *d) {
    for (int i = 0; i < 3; i++)
        FREE(d->grids[i]);
    COPY_BYTES(d, SAVED_DISPLAY, sizeof(Display));
    FREE(SAVED_DISPLAY);
    SAVED_DISPLAY = 0;
    show_map_layers(d, 0);
}

// 08009B08
void init_tile_animation(TileAnimation *a, const TileImages *images, int delay) {
    a->image = 0;
    a->delay = delay;
    a->images = images;
}

// 08009B12
void draw_tile_animation(const TileAnimation *a) {
    uint8_t buffer[4096] __attribute__((aligned(4)));
    UNPACK_IMAGE(buffer, a->images->images[a->image]->data);
    COPY((void *)(MEM_VRAM + a->images->first * 64), buffer, a->images->tiles * 64);
}

// 08009B4C
void tick_tile_animation(TileAnimation *a) {
    if (--a->delay)
        return;
    if (++a->image >= a->images->count)
        a->image = 0;
    a->delay = a->images->images[a->image]->delay;
    draw_tile_animation(a);
}

// 08009B80
void init_animated_tiles(AnimatedTiles *t, const MapSpec *map) {
    int first = 896;
    t->used = (int)map->tile_index[1] / 2;
    t->count = 0;
    for (int i = 0; i < map->animation_count; i++) {
        const TileImages *images = map->animations[i];
        TileAnimation *a = &t->list[t->count++];
        a->image = 0;
        a->delay = i + 1;
        a->images = images;
        if (images->first < first)
            first = images->first;
    }
    t->free = first - t->used;
}

// 08009BD4
void load_map_tiles(AnimatedTiles *t, const MapSpec *map) {
    uint16_t list[896];
    int count = (int)map->tile_index[1] / 2;
    UNPACK(map->tile_index, list);
    for (int i = 1; i < count; i++)
        list[i] += list[i - 1] + 1;
    uint8_t *block = ALLOCATE(16384);
    uint8_t *target = (uint8_t *)MEM_VRAM;
    for (int i = 0, end = 0; i < count;) {
        int bank = list[i] >> 8;
        while (end < count && list[end] >> 8 == bank)
            end++;
        UNPACK(map->tile_blocks[bank], block);
        for (; i < end; i++, target += 64)
            COPY(target, block + (list[i] & 255) * 64, 64);
    }
    FREE(block);
    for (int i = 0; i < t->count; i++)
        draw_tile_animation(&t->list[i]);
}

// 08009CC2
void tick_animated_tiles(AnimatedTiles *t) {
    for (int i = 0; i < t->count; i++)
        tick_tile_animation(&t->list[i]);
}
