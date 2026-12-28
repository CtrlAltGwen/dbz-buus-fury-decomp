// Majin Vegeta: Walk and Final Flash.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    void *first, *owner;
} Commands;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} Sheet;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[304];
    Commands commands; // +396
    uint8_t unknown404[12];
    Point place; // +416: 1/256 of pixel
    uint8_t unknown424[36];
    int32_t vulnerable; // +460
    uint8_t unknown464[32];
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: leader, follower next
    Actor *next;      // +504: leader, next follower
    uint8_t unknown508[4];
    const Sheet *own_sheet; // +512: here, sheet to be taken back at the end of the treat
    uint8_t unknown516[16];
    int32_t spot; // +532: here, row of the designated place (0-4)
    uint8_t unknown536[120];
    uint8_t hit_direction; // +656: enemy only; direction of last shot received
    uint8_t unknown657[3];
};
_Static_assert(sizeof(Actor) == 660, "Actor");

typedef void (*SetNumber)(void *, int);

typedef struct {
    uintptr_t methods;
    int32_t speed;          // +04: 1/256 of pixel per image
    int32_t range;          // +08: number of pixels examined
    Point step;             // +0C: place to reach first
    int32_t found;          // +14: the place +0C is valid
    uint8_t turn, pad19[3]; // +18: images before recalculating
    Point goal;             // +1C
} GoAction;

typedef struct {
    uintptr_t methods;
    void *next;
    const Actor *target;
} FaceCommand;
typedef struct {
    uintptr_t methods;
    int32_t started;
} StartAction; // action that prepares for its first image
typedef struct {
    uintptr_t methods;
    void *flash;
} FinalFlashState;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define ACTORS ((void *)RAM_actors)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_STAND 0
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define FLASH_MUZZLES ((const Point *)DATA_flash_muzzles) // by direction

#define CREATE_FINAL_FLASH(place, a, level)                                                        \
    CALL(void *(*)(void *, const Point *, Actor *, int), ROM_create_final_flash)(0, place, a, level)

int tick_going(GoAction *k, Actor *a);
ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

// Pixel actor's square, offset.
ALWAYS Point pixels_from(const Actor *a, const Point *offset) {
    return (Point){(a->place.x >> 8) + offset->x, (a->place.y >> 8) + offset->y};
}

ALWAYS void begin_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// Creates a state or action of `bytes` bytes; only its table is filled, as in the original.
ALWAYS void *new_object(unsigned bytes, uintptr_t methods) {
    uintptr_t *s = ALLOCATE(bytes);
    if (s)
        *s = methods;
    return s;
}

// The animation n of his card is still the one he shows?
ALWAYS int shows_animation(const Actor *a, int n) {
    return a->sheet->animations[n] == a->animation;
}

// ---------------------------------------------------------------------------
// Vegeta (table 0804ADC0): goes to a random place, then turns to the graphic sheet actor 52,
// Super Buu.

// 0803BC2C
void begin_vegeta_walk(GoAction *k, Actor *a) {
    int x, y;
    do {
        do {
            k->goal.x = (RANDOM_BELOW(294) + 96) << 8;
            k->goal.y = (RANDOM_BELOW(240) + 112) << 8;
        } while (!FITS_AT(a, &k->goal));
        x = k->goal.x - a->place.x;
        y = k->goal.y - a->place.y;
    } while ((x * x >> 8) + (y * y >> 8) < 0x5000);
}

// 0803BCAA
int tick_vegeta_walk(GoAction *k, Actor *a) {
    tick_going(k, a);
    return magnitude(k->goal.x - a->place.x) < 8 << 8 && magnitude(k->goal.y - a->place.y) < 8 << 8;
}

// 0803BD06
void leave_vegeta_walk(GoAction *k, Actor *a) {
    (void)k;
    CHANGE_STATE(a, STATE_STAND);
    const Actor *buu = (const Actor *)FIRST_RESPONSE(5, FIND_SHEET(52));
    if (!buu)
        return;
    FaceCommand look = {TABLE_FaceActorCommand, 0, buu};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
}

// 0803BD64
GoAction *create_vegeta_walk(void) {
    GoAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->speed = 179;
        k->range = 50;
        k->found = 0;
        k->methods = TABLE_VegetaWalkAction;
    }
    return k;
}

// ---------------------------------------------------------------------------
// Majin Vegeta: Final Flash (status 0804D7D0, action 0804C20C).

// 0803CD44
void enter_vegeta_flash(FinalFlashState *s, Actor *a) {
    begin_state(a);
    s->flash = 0;
}

// 0803CD52
void tick_vegeta_flash(FinalFlashState *s, Actor *a) {
    a->timer++;
    int frame = a->timer >> 3;
    a->frame = frame;
    if (!s->flash && a->timer == 24) {
        if (LARGEST_FREE() < 1536) {
            CHANGE_STATE(a, STATE_STAND);
            return;
        }
        Point place = pixels_from(a, &FLASH_MUZZLES[a->direction]);
        s->flash = CREATE_FINAL_FLASH(&place, a, 2);
        ADD_ACTOR(s->flash);
    }
    if (a->animation->count <= frame)
        a->frame = (frame + 1 & 1) + 3;
    if (a->timer > 180)
        CHANGE_STATE(a, STATE_STAND);
}

// 0803CE0E
int tick_vegeta_flash_action(StartAction *k, Actor *a) {
    if (!k->started) {
        k->started = 1;
        void *s = new_object(sizeof(FinalFlashState), TABLE_VegetaFlashState);
        SET_ANIMATION(a, 19);
        SET_ACTOR_STATE(a, s);
    }
    return !shows_animation(a, 19);
}

// 0803CE52
void *create_vegeta_flash(void) { return new_object(sizeof(StartAction), TABLE_VegetaFlashAction); }
