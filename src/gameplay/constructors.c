// Constructors and copy constructors.
#include "../addresses.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int32_t x, y;
} Pair;
typedef struct {
    int32_t a, b, c;
} Triple;
typedef struct {
    uint8_t level, copy;
} AttackLevel;

typedef struct {
    uint8_t unknown0[0x2E];
    AttackLevel levels[6]; // +2E
    uint8_t unknown3a[2];
    int32_t equipment[4]; // +3C
    uint8_t unknown4c[10];
    uint8_t unknown56[2];  // +56
    uint16_t unknown58[8]; // +58
} Member;                  // the rest: src/attacks/target_choice.c

typedef struct {
    uint8_t unknown0[0x4F8];
    Member members[9]; // +4F8
    uint32_t place[2]; // +8A0: map, then position
} GameData;            // the rest: src/gameplay/saves.c

typedef struct {
    uint8_t unknown0[12];
    int32_t count;
    uint8_t unknown10[112];
} Slot; // +C: characters (004000)

// Canal (022000).
typedef struct {
    uintptr_t methods;
    uint8_t out[128];            // +4
    uint8_t in[128];             // +84
    uint8_t seen[16];            // +104: one bit per byte received
    uint8_t protocol, pad115[3]; // +114
    uint32_t number;             // +118: next package
    uint32_t sent, size;         // +11C
    uint32_t packets;            // +124: expected, UNKNOWN_COUNT before the last
    uint32_t unknown128;
} Channel;

typedef struct {
    Channel base;
    int32_t count;
} CountedChannel; // +12C

typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    uint32_t regeneration, recovery; // +8: remains (00e000)
} Form;

typedef struct {
    uintptr_t methods;
    int32_t level, step;
} Fade;

typedef struct {
    int8_t dx, dy;
    uint8_t width, height; // +2
    uint32_t attributes;
    const void *pixels; // +8
} Frame;

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +C
} TiledSprite;

typedef struct {
    TiledSprite sprite;
    uint8_t unknown10[16];
    Pair screen;        // +20
    const Frame *frame; // +28
} Picture;

typedef struct {
    Picture picture;
    Pair place;
} MapPicture; // +2C
typedef struct Command {
    uintptr_t methods;
    struct Command *next;
} Command;

typedef struct {
    Command base;
    int32_t speed;         // +8: 100ths of pixel per image
    Pair velocity, target; // +C, +14
    int32_t steps, done;   // +1C
    uint8_t state;         // +24
} MoveCommand;

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[44];
} MenuLabel;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define TILED_SPRITE_TABLE TABLE_TiledSprite
#define GLIDE_TABLE TABLE_GlideCommand
#define UNKNOWN_COUNT 0xffff
enum { PROTOCOL_SAVES = 3, PROTOCOL_DOJO, PROTOCOL_DECIDING, PROTOCOL_FIGHTERS };
#define PEER_LEFT (*(int32_t *)RAM_peer_left)         // The other console left the screen
#define PEER_MESSAGE (*(int32_t *)RAM_offer_received) // His message has arrived
#define ACTORS ((void *)RAM_actors)
#define allocate_block(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define copy_block(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_block)(to, from, bytes)
#define fill_words(to, value, bytes)                                                               \
    CALL(void (*)(void *, int, unsigned), ROM_fill_words)(to, value, bytes)
#define copy_words(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)

#define construct_array(first, end, stride, init)                                                  \
    CALL(void (*)(void *, void *, unsigned, uintptr_t), ROM_construct_array)                       \
    (first, end, stride, init)

#define copy_construct_array(to, first, end, stride, init)                                         \
    CALL(void (*)(void *, const void *, const void *, unsigned, uintptr_t),                        \
         ROM_copy_construct_array)                                                                 \
    (to, first, end, stride, init)

#define take_tiles(bytes) CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes)
#define make_tile_room(bytes) CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)

#define create_menu_label                                                                          \
    CALL(void *(*)(void *, void *, int, int, int, int, int, int, int, int, int, int),              \
         ROM_create_menu_label)

ALWAYS void init_channel(Channel *c, int protocol) {
    c->methods = TABLE_Channel;
    c->protocol = protocol;
    c->number = 0;
    c->sent = 0;
    c->size = 0;
    fill_words(c->in, -1, sizeof c->in);
    fill_words(c->seen, 0, sizeof c->seen);
    c->packets = UNKNOWN_COUNT;
    PEER_LEFT = 0;
    PEER_MESSAGE = 0;
}

ALWAYS void take_picture_tiles(Picture *p, int bytes) {
    TiledSprite *s = &p->sprite;
    s->methods = TILED_SPRITE_TABLE;
    s->tile_bytes = bytes;
    int tile = take_tiles(bytes);
    if (tile == -1) {
        make_tile_room(bytes);
        tile = take_tiles(bytes);
    }
    s->tile = tile;
    s->methods = TABLE_Picture;
}

ALWAYS void draw_tiles(const Picture *p) {
    copy_words((MEM_VRAM + 0x10000) + p->sprite.tile * 32, p->frame->pixels,
               p->frame->width * p->frame->height);
}

// 0805023C
Member *copy_member(Member *to, const Member *from) {
    copy_block(to, from, 86);
    for (int i = 0; i < 2; i++)
        to->unknown56[i] = from->unknown56[i];
    for (int i = 0; i < 8; i++)
        to->unknown58[i] = from->unknown58[i];
    return to;
}

// 080502A0
void copy_pair(Pair *to, const Pair *from) { *to = *from; }

// 080502AC
void copy_triple(Triple *to, const Triple *from) {
    to->a = from->a;
    to->b = from->b;
    to->c = from->c;
}

// 080502BC
GameData *copy_game(GameData *to, const GameData *from) {
    copy_block(to, from, offsetof(GameData, members));
    copy_construct_array(to->members, from->members, from->members + 9, sizeof(Member),
                         ROM_copy_member | 1);
    to->place[0] = from->place[0];
    to->place[1] = from->place[1];
    return to;
}

// 080502FC
Channel *create_channel(Channel *c, int protocol) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(c, protocol);
    return c;
}

// 08050364
Member *construct_member(Member *m) {
    if (!m && !(m = allocate_block(sizeof *m)))
        return 0;
    construct_array(m->levels, m->levels + 6, sizeof *m->levels, ROM_construct_attack_level | 1);
    construct_array(m->equipment, m->equipment + 4, sizeof *m->equipment,
                    ROM_construct_equipment | 1);
    return m;
}

// 080503A4
Channel *create_dojo_channel(Channel *c) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(c, PROTOCOL_DOJO);
    c->methods = TABLE_DojoChannel;
    return c;
}

// 08050414
CountedChannel *create_choosing_channel(CountedChannel *c) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(&c->base, PROTOCOL_SAVES);
    c->base.methods = TABLE_ChoosingChannel;
    c->count = 0;
    return c;
}

// 08050484
int32_t *construct_shifted(int32_t *o, int value) {
    if (!o && !(o = allocate_block(sizeof *o)))
        return 0;
    *o = value << 8;
    return o;
}

// 0805049C
Slot *construct_slot(Slot *s) {
    if (!s && !(s = allocate_block(sizeof *s)))
        return 0;
    s->count = 0;
    return s;
}

// 080504B4
CountedChannel *create_peer_channel(CountedChannel *c) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(&c->base, PROTOCOL_SAVES);
    c->base.methods = TABLE_PeerChannel;
    c->count = 0;
    return c;
}

// 08050524
void *construct_affine_word(int32_t *o) { return o ? o : allocate_block(sizeof *o); }

// 08050534
void *construct_equipment(int32_t *o) { return o ? o : allocate_block(sizeof *o); }

// 08050544
Form *create_plain_form(Form *f, uint32_t unknown) {
    if (!f && !(f = allocate_block(sizeof *f)))
        return 0;
    f->methods = TABLE_PlainForm;
    f->unknown4 = unknown;
    f->regeneration = 0;
    f->recovery = 0;
    return f;
}

// 08050568
Fade *create_menu_fade_in(Fade *f) {
    if (!f && !(f = allocate_block(sizeof *f)))
        return 0;
    f->methods = TABLE_MenuFadeIn;
    f->level = 0;
    f->step = 16;
    return f;
}

// 0805058C
Fade *create_menu_fade_out(Fade *f) {
    if (!f && !(f = allocate_block(sizeof *f)))
        return 0;
    f->methods = TABLE_MenuFadeOut;
    f->level = 256;
    f->step = 16;
    return f;
}

// 080505B0
CountedChannel *create_deciding_channel(CountedChannel *c) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(&c->base, PROTOCOL_DECIDING);
    c->base.methods = TABLE_DecidingChannel;
    c->count = 0;
    return c;
}

// 08050620
Channel *create_fighter_channel(Channel *c) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    init_channel(c, PROTOCOL_FIGHTERS);
    c->methods = TABLE_FighterChannel;
    return c;
}

// 08050690
Picture *create_picture(Picture *p, const Frame *frame, const Pair *at, int flags) {
    if (!p && !(p = allocate_block(sizeof *p)))
        return 0;
    take_picture_tiles(p, frame->width * frame->height);
    p->frame = frame;
    p->screen = *at;
    p->sprite.flags = flags;
    draw_tiles(p);
    return p;
}

// 08050750
void *construct_point(Pair *o) { return o ? o : allocate_block(sizeof *o); }

// 08050760
void *construct_pair(Pair *o) { return o ? o : allocate_block(sizeof *o); }

// 08050770
Triple *construct_triple_copy(Triple *o, const Triple *from) {
    if (!o && !(o = allocate_block(sizeof *o)))
        return 0;
    o->a = from->a;
    o->b = from->b;
    o->c = from->c;
    return o;
}

// 08050790
void *construct_triple(Triple *o) { return o ? o : allocate_block(sizeof *o); }

// 080507A0
MapPicture *create_map_picture(MapPicture *p, const Frame *frame, const Pair *place, int bytes,
                               int flags) {
    if (!p && !(p = allocate_block(sizeof *p)))
        return 0;
    take_picture_tiles(&p->picture, bytes);
    p->picture.frame = frame;
    p->picture.sprite.flags = flags;
    draw_tiles(&p->picture);
    p->picture.sprite.methods = TABLE_MapPicture;
    p->place = *place;
    return p;
}

// 0805082C
MoveCommand *create_walk_command(MoveCommand *c, const Pair *target, int state, int speed) {
    if (!c && !(c = allocate_block(sizeof *c)))
        return 0;
    c->base.methods = GLIDE_TABLE; // the march inherits the slide
    c->base.next = 0;
    c->target = *target;
    c->base.methods = TABLE_WalkCommand;
    c->speed = speed;
    c->done = 0;
    c->state = state;
    return c;
}

// 08050868
void *construct_attack_level(AttackLevel *o) { return o ? o : allocate_block(sizeof *o); }

// 08050878
MenuLabel *create_centred_label(MenuLabel *l, void *menu, int index, int up, int down, int left,
                                int right, int text, int x, int y, int value, int align) {
    if (!l && !(l = allocate_block(sizeof *l)))
        return 0;
    create_menu_label(l, menu, index, up, down, left, right, text, x, y, value, align);
    l->methods = TABLE_CentredLabel;
    return l;
}
