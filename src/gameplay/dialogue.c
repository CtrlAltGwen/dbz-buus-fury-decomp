// Dialogues: tasks, orders, portraits.
#include "../addresses.h"
#include <stdint.h>

typedef struct Party Party;
typedef struct Script Script;

// Known energy attack: two bytes written together, only the second is reread here.
typedef struct {
    uint8_t first, level;
} AttackLevel;

typedef struct {
    uint8_t flags; // bit 0 present, bit 1 available at the backup point
    uint8_t unknown1;
    uint16_t fusion;      // +2: 4 bits per merged character, then 8 bits: character number
    int32_t fatigue;      // +4: drop at each image (rest_member)
    int32_t countdown;    // +8: -1, none
    uint8_t attack_count; // +0C
    uint8_t attacks[6];   // +0D: numbers in ATTACKS
    uint8_t dirty;        // +13: also receives bits of equipment
    uint8_t form;         // +14: FORMS line
    uint8_t selected;     // +15: selected attack
    int16_t hp, max_hp, ep, max_ep; // +16
    uint16_t reserve, reserve2;     // +1E, +20: replace EP during transformation
    uint8_t unknown22[2];
    uint32_t experience;   // +24
    uint8_t base[4];       // +28: STR, POW, END, SPD without equipment
    uint16_t points;       // +2C: to be distributed
    AttackLevel levels[6]; // +2E
    uint8_t unknown3A[2];
    int32_t equipment[4];     // +3C: ITEMS lines
    uint16_t stats[5];        // +4C: STR, POW, END, Energy NDE, SPD with equipment
    uint8_t cost_rate;        // +56: cost of attacks, /16
    uint8_t guard_cost;       // +57: cost of custody, /16
    uint16_t experience_rate; // +58: out of 256
    uint16_t unknown5A, reflected, unknown5E, guard_share; // +5A
    uint16_t rest_rate;                                    // +62: decreased fatigue per image, /64
    uint16_t regeneration;                                 // +64
    uint8_t critical, shielded; // +66; +67: not zero, not vulnerable to rest
} Member;

struct Party {
    uint8_t active; // +0
    uint8_t unknown1[1271];
    Member roster[9]; // +1272
};
_Static_assert(sizeof(Party) == 2208, "Party");

typedef struct {
    int32_t x, y;
} Point;

// Command in progress: +0 destroy, +4 start (0: already finished), +8 move forward (not null:
// finished).
typedef struct {
    uintptr_t methods;
} Task;

struct Script {
    uintptr_t *commands; // +0: a word less than 65536: end, and result
    uint16_t *result;    // +4
    uint16_t index;      // +8
    uint8_t unknown10[2];
    Point place; // +12: the one speaking, relative to the center
    union {
        int32_t *context;       // +20: programme variables
        uint32_t context_uword; // +20: , transmitted to expressions
    };
    union {
        int32_t local[4];  // +24
        uintptr_t *active; // +24
    };
    Task *active_task; // +40
};
_Static_assert(sizeof(Script) == 44, "Script");

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef void (*SetNumber)(void *, int);
typedef int (*Int1)(void *);
typedef uint16_t Letter; // 16 bit text

// Form of a character.
typedef struct {
    uint8_t flags; // FORM_...
    uint8_t unknown1[11];
    uint8_t member, unknown13;  // +0C: character number
    uint16_t sheet;             // +0E: number of his graphic sheet
    uint8_t faces[7], reverted; // +10: portraits according to mood; +17: form of withdrawal
} Form;

// Reviewer of the game programs.
typedef struct {
    int32_t count, stack[16], loops, unknown48[9];
} Program;

// Command of a script: number of the next, genre (indice in FACTORIES), then its data.
typedef struct {
    uint16_t next;
    uint8_t kind, speaker;
    union {
        const Letter *text; // +4
        const void *commands;
        Letter letters[2]; // text in the command
        struct {
            uint32_t bank : 6, start : 15, length : 11;
        } packed; // letters in a compressed block
    };
    uint8_t arguments[]; // +8: program values to be put in the text
} Command;

typedef struct {
    uintptr_t methods;
    void *box;         // +4
    Letter text[2048]; // +8: absent when text is elsewhere
} Speech;

typedef struct {
    uintptr_t methods;
    uint8_t *window;
} WindowTask;
typedef struct {
    uintptr_t methods;
    Script *script;
} DialogueScene;

// Playable or enemy character: 104 bytes.
typedef struct {
    uint8_t unknown0[3];
    uint8_t base; // +3: number of the starting character when it is transformed
    uint8_t unknown4[15];
    uint8_t on_screen; // +19: bit 0, its bar is displayed
    uint8_t kind;      // +20: index in KINDS
    uint8_t unknown21;
    int16_t hp, hp_max; // +22, +24
    int16_t unknown26[2];
    int16_t unknown30, unknown32; // +30, +32: reset by revert_member
    uint8_t unknown34[70];
} Character;

// Form of a character: 24 bytes.
typedef struct {
    uint8_t flags; // bit 5: 0801070E makes the starting character; bit 6: form of folding in +23
    uint8_t unknown1[7];
    void *factory; // +8
    uint16_t unknown12;
    uint16_t sheet;              // +14
    uint8_t portraits[6];        // +16: according to mood
    uint8_t unknown22, reverted; // +22, +23
} Kind;

typedef struct {
    uint8_t active, unknown1[0x4db];
    int32_t unknown4dc; // +0x4DC
    uint8_t unknown4e0[24];
    Character roster[]; // +0x4F8
} PartyA;

// Script interpreter, 108 bytes.
typedef struct {
    uint32_t unknown0[5];
    int32_t *context; // +20
    int32_t local[4]; // +24
} ScriptFrame;

typedef struct {
    int32_t count, stack[16]; // stacked values
    ScriptFrame frame;        // +68
} Interpreter;

typedef struct {
    uintptr_t methods;
    int16_t *result;    // +4
    uint8_t code[2048]; // +8: only in the object of create_packed_task
} ScriptTask;

typedef struct {
    uint16_t next;
    uint8_t kind, speaker, compressed, pad[3];
    const char *text[5];
    uint8_t arguments[];
} CommandB;

// Machine of 08008308 (LoG2) (88 bytes): battery depth, values, then loop pile.
typedef struct {
    int32_t status, values[16], loops, counters[4];
} Value;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    uint8_t align, line_height, pad[2]; // 0 left alignment, 1 center, 2 right
    int32_t x, y;                       // y: base line, 12 pixels below the top of the letters
    const uint16_t *font;               // +12
    Rect clip;                          // +16
    uintptr_t draw;                     // +32: drawing of a letter (context, code, position)
} Text;

typedef struct {
    Text text;
    uint8_t *pixels;                 // +36
    uint8_t shadow, shade, pad42[2]; // +40: shadow or outline, +41: tint of letters
    int32_t width, height, size;     // +44
} Canvas;

typedef const uint8_t *Code;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define PARTY ((Party *)RAM_game)
#define ACTORS ((void *)RAM_actors)
#define SCRIPT_MUTED (*(int32_t *)RAM_event_actor_changed) // non-zero: the result is not rendered
#define SCRIPT_DEPTH (*(int32_t *)RAM_script_depth)        // Current scripts
#define FORMS ((const Form *)DATA_forms)
#define FORM_OF(m) (&FORMS[(m)->form])
#define PORTRAITS ((const void *const *)DATA_portraits)
#define TEXT_BANKS ((const void *const *)DATA_text_banks)
#define FACTORIES ((Task * (*const *)(Script *, const Command *))0x080728ac)
#define NO_PLACE ((const Point *)DATA_no_place) // {-1, -1}
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FREE(block) CALL(Void1, ROM_free_block)(block)
#define COPY_LETTERS(to, from, bytes)                                                              \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define EVALUATE(p, code, context)                                                                 \
    CALL(void (*)(Program *, const void *, int32_t *), ROM_evaluate)(p, code, context)
#define FORMAT(to, format, values)                                                                 \
    CALL(void (*)(Letter *, const Letter *, int32_t **), ROM_format_values)(to, format, values)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define MAKE_TILE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define APPEND_ACTOR(a) CALL(Void2, ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL(Void2, ROM_remove_actor)(ACTORS, a)
#define RESUME_ACTORS() CALL(Void1, ROM_resume_actors)(ACTORS)
#define BROADCAST(n, argument)                                                                     \
    CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, n, argument)
#define CREATE_BOX                                                                                 \
    CALL(void *(*)(void *, const uint16_t *, const Letter *, const Point *, int, const void *,     \
                   int),                                                                           \
         ROM_create_window)
#define TICK_BOX(box) CALL(int (*)(void *), ROM_tick_window)(box)
#define CREATE_WINDOW CALL(uint8_t *(*)(void *, const void *), ROM_create_panel)
#define CREATE_BRANCH                                                                              \
    CALL(Task *(*)(void *, const void *, uint16_t *, Script *), ROM_create_script_task)
#define CREATE_PACKED_BRANCH                                                                       \
    CALL(Task *(*)(void *, const void *, uint16_t *, Script *), ROM_create_packed_task)
#define DESTROY(object) METHOD(SetNumber, object, 0)(object, 1)
#define PARTY_B ((PartyA *)RAM_game)
#define KINDS ((const Kind *)DATA_forms)
#define ACTIVE (&PARTY_B->roster[PARTY_B->active])
#define ALLOC(size) CALL(void *(*)(unsigned), ROM_allocate_block | 1)(size)
#define UNPACK_B(to, from) CALL(void (*)(void *, const void *), ROM_unpack | 1)(to, from)
#define INLINE static inline __attribute__((always_inline))

ALWAYS void format_text(Letter *to, const Letter *format, const Command *c, int32_t *context) {
    Program p;
    p.count = 0;
    p.loops = 0;
    EVALUATE(&p, c->arguments, context);
    int32_t *values = p.stack;
    FORMAT(to, format, &values);
}

// Unzip the block that contains the text and keep only its letters.
ALWAYS void unpack_letters(Letter *to, const Command *c) {
    Letter *bank = ALLOCATE(0x10000);
    UNPACK(TEXT_BANKS[c->packed.bank], bank);
    COPY_LETTERS(to, bank + c->packed.start, c->packed.length * 2);
    to[c->packed.length] = 0;
    FREE(bank);
}

ALWAYS void close_script(void) {
    SCRIPT_DEPTH--;
    BROADCAST(16, 0);
}

// Direct call from the drawing pointer (ROM is 08046AA6: same number of jumps).
#pragma GCC push_options
#pragma GCC optimize("O2")
INLINE void draw_char(Text *t, unsigned c, int32_t *position) {
    ((void (*)(Text *, unsigned, int32_t *))t->draw)(t, c, position);
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline int32_t *top(Value *v) { return &v->values[v->status - 1]; }
#pragma GCC pop_options
#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void push(Value *v, int32_t x) { v->values[v->status++] = x; }
#pragma GCC pop_options

// 08011F20
const void *portrait(int n) {
    if (n == 0 || n == 7)
        return 0;
    if (n < 8)
        n = KINDS[ACTIVE->kind].portraits[n - 1];
    return ((const void *const *)DATA_portraits)[n];
}

// 08011F5A
ScriptTask *create_script_task(ScriptTask *t, const uint8_t *code, int16_t *result,
                               ScriptFrame *caller) {
    if (!t) {
        t = ALLOC(8);
        if (!t)
            return 0;
    }
    t->methods = TABLE_ScriptTask;
    t->result = result;
    Interpreter script;
    script.count = 0;
    script.frame.unknown0[0] = 0;
    CALL(void (*)(Interpreter *, const uint8_t *, int32_t *), ROM_evaluate | 1)
    (&script, code, caller->context);
    if (script.count == 1)
        *t->result = script.stack[0];
    if (script.frame.context != caller->context) {
        caller->local[0] = script.frame.context[0];
        caller->local[1] = script.frame.context[1];
        caller->local[2] = script.frame.context[2];
        caller->local[3] = script.frame.context[3];
        caller->context = caller->local;
    }
    return t;
}

// 08011FC6
uint8_t *unpack_script(ScriptTask *t, const uint8_t *packed) {
    UNPACK_B(t->code, packed + 4);
    return t->code;
}

// 08011FD6
ScriptTask *create_packed_task(ScriptTask *t, const uint8_t *packed, int16_t *result,
                               ScriptFrame *caller) {
    if (!t) {
        t = ALLOC(sizeof(ScriptTask));
        if (!t)
            return 0;
    }
    create_script_task(t, unpack_script(t, packed), result, caller);
    t->methods = TABLE_PackedScriptTask;
    return t;
}

// 08012012
Speech *create_speech(Speech *s, const Letter *text, int speaker, const Point *place) {
    if (!s) {
        s = ALLOCATE(8);
        if (!s)
            return s;
    }
    s->methods = TABLE_Speech;
    uint16_t tiles[4];
    MAKE_TILE_ROOM(0x1000);
    tiles[0] = TAKE_TILES(0x1000);
    MAKE_TILE_ROOM(0x1000);
    tiles[1] = TAKE_TILES(0x1000);
    if (speaker != 0 && speaker != 7) {
        MAKE_TILE_ROOM(0x1000);
        tiles[3] = TAKE_TILES(0x1000);
    }
    MAKE_TILE_ROOM(0x800);
    tiles[2] = TAKE_TILES(0x800);

    Point centre = {120, 40};
    int side = 0;
    if (speaker == 0)
        centre.y = 120;
    else if (speaker == 1) {
        if (place->y >= 0)
            centre.y = 120;
        side = place->x < 0;
    } else {
        if (place->y < 0)
            centre.y = 120;
        side = place->x >= 0;
    }
    if (*text == '!') {
        centre.y = 40;
        text++;
    }
    if (*text == '@') {
        centre.y = 80;
        text++;
    }
    if (*text == '#') {
        centre.y = 120;
        text++;
    }

    const void *portrait = 0;
    if (speaker != 0 && speaker != 7) {
        if (speaker < 8)
            speaker = FORM_OF(&PARTY->roster[PARTY->active])->faces[speaker - 1];
        portrait = PORTRAITS[speaker];
        s->box = CREATE_BOX(0, tiles, text, &centre, 0, portrait, side);
    } else
        s->box = CREATE_BOX(0, tiles, text, &centre, speaker == 7, portrait, side);
    APPEND_ACTOR(s->box);
    return s;
}

// 08012166
int tick_speech(Speech *s) {
    if (!TICK_BOX(s->box))
        return 0;
    REMOVE_ACTOR(s->box);
    RESUME_ACTORS();
    return 1;
}

// 080121A8
Letter *format_speech(Speech *s, const Command *c, int32_t *context) {
    format_text(s->text, c->text, c, context);
    return s->text;
}

// 080121D8
Speech *create_formatted_speech(Speech *s, const Command *c, const Point *place, int32_t *context) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return s;
    }
    format_text(s->text, c->text, c, context);
    create_speech(s, s->text, c->speaker, place);
    s->methods = TABLE_ComputedSpeech;
    return s;
}

// 08012230
Letter *unpack_speech(Speech *s, const Command *c) {
    unpack_letters(s->text, c);
    return s->text;
}

// 0801227E
Speech *create_packed_speech(Speech *s, const Command *c, const Point *place) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return s;
    }
    create_speech(s, unpack_speech(s, c), c->speaker, place);
    s->methods = TABLE_PackedSpeech;
    return s;
}

// 080122B4
Letter *format_packed_speech(Speech *s, const Command *c, int32_t *context) {
    Letter format[2048];
    unpack_letters(format, c);
    format_text(s->text, format, c, context);
    return s->text;
}

// 08012334
Speech *create_packed_formatted_speech(Speech *s, const Command *c, const Point *place,
                                       int32_t *context) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return s;
    }
    create_speech(s, format_packed_speech(s, c, context), c->speaker, place);
    s->methods = TABLE_PackedComputedSpeech;
    return s;
}

// 0801236E
WindowTask *create_window_task(WindowTask *t, const Command *c) {
    if (!t) {
        t = ALLOCATE(sizeof *t);
        if (!t)
            return t;
    }
    t->methods = TABLE_WindowTask;
    t->window = CREATE_WINDOW(0, &c->text);
    APPEND_ACTOR(t->window);
    return t;
}

// 080123A2
int tick_window_task(WindowTask *t) {
    if (!(*(Int1 *)(t->window + 0x60))(t->window))
        return 0;
    REMOVE_ACTOR(t->window);
    return 1;
}

// 080123E8
Task *make_branch(Script *s, const Command *c) {
    return CREATE_BRANCH(0, &c->speaker, &s->index, s);
}

// 080123FA
Task *make_packed_branch(Script *s, const Command *c) {
    return CREATE_PACKED_BRANCH(0, c, &s->index, s);
}

// 0801240A
Speech *make_speech(Script *s, const Command *c) {
    return create_speech(0, c->letters, c->speaker, &s->place);
}

// 0801241C
Speech *make_formatted_speech(Script *s, const Command *c) {
    return create_formatted_speech(0, c, &s->place, s->context);
}

// 0801242C
Speech *make_packed_speech(Script *s, const Command *c) {
    return create_packed_speech(0, c, &s->place);
}

// 0801243A
Speech *make_packed_formatted_speech(Script *s, const Command *c) {
    return create_packed_formatted_speech(0, c, &s->place, s->context);
}

// 08012464.
WindowTask *make_window_task(Script *s, const Command *c) {
    (void)s;
    return create_window_task(0, c);
}

// 0801246E
Script *create_script(Script *s, const uintptr_t *commands, uint16_t *result, const Point *place,
                      int32_t *context) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return s;
    }
    s->commands = (uintptr_t *)commands;
    s->result = result;
    s->place = *place;
    s->active_task = 0;
    s->context = s->local;
    if (context)
        s->context = context;
    if (!SCRIPT_DEPTH)
        SCRIPT_MUTED = 0;
    SCRIPT_DEPTH++;
    s->index = *result;
    for (int i = 0; i < 4; i++)
        s->local[i] = 0;
    BROADCAST(15, 0);
    return s;
}

// 080124D2
void destroy_script(Script *s, int self) {
    SCRIPT_DEPTH--;
    BROADCAST(16, 0);
    if (self)
        FREE(s);
}

// 080124F8
int run_script(Script *s) {
    for (;;) {
        if (s->active_task) {
            if (METHOD(Int1, s->active_task, 8)(s->active_task)) {
                if (s->active_task)
                    DESTROY(s->active_task);
                s->active_task = 0;
            }
            return 0;
        }
        for (;;) {
            uintptr_t entry = s->commands[s->index];
            if (entry < 0x10000) {
                s->index = entry;
                if (!SCRIPT_MUTED)
                    *s->result = entry;
                return 1;
            }
            const Command *c = (const Command *)entry;
            s->index = c->next;
            s->active_task = FACTORIES[c->kind](s, c);
            if (METHOD(Int1, s->active_task, 4)(s->active_task))
                break;
            if (s->active_task)
                DESTROY(s->active_task);
            s->active_task = 0;
        }
    }
}

// 08012588
void run_dialogue(const uintptr_t *commands, int32_t *context) {
    uint16_t result = 0;
    Script script;
    create_script(&script, commands, &result, NO_PLACE, context);
    DialogueScene *scene = ALLOCATE(sizeof *scene);
    if (scene) {
        scene->methods = TABLE_DialogueScene;
        scene->script = &script;
    }
    RUN_SCENE(scene);
    close_script();
}

// 0801244A
uintptr_t *make_jump(Script *s, const CommandB *command) {
    s->commands = *(uintptr_t *const *)((const uint8_t *)command + 4);
    s->index = 0;
    uintptr_t *done = ALLOCATE(4);
    if (done)
        *done = TABLE_JumpTask;
    return done;
}

#pragma GCC push_options
#pragma GCC optimize("O2")

// ---------------------------------------------------------------------------
// Text: drawing context (36 bytes, 0803DA78) and 8-bit canvas (56 bytes, 0803F540). The cast is a
// table of half-words: index[256] and then glyphs, the first half-word of which is the width.
// Each letter moves forward by width + 1.

// 0803DA78
Text *init_text(Text *t, const uint16_t *font, const Rect *clip) {
    if (!t && !(t = ALLOCATE(sizeof *t)))
        return t;
    t->clip = *clip;
    t->font = font;
    t->align = 0;
    t->line_height = 0;
    t->x = clip->left;
    t->y = clip->top + 12;
    return t;
}

// 0803DE50
void draw_glyph(Text *t, unsigned c) {
    int32_t position[2] = {t->x, t->y - 12};
    draw_char(t, c, position);
}

// of its width; the given position is the top left corner.

// 0803F58C
void destroy_canvas(Canvas *c, int free_self) {
    FREE(c->pixels);
    if (free_self)
        FREE(c);
}

void op_byte(Value *v, Code *pc) {
    int32_t x = *(*pc)++;
    push(v, x);
} // 00, 08003C74

#pragma GCC pop_options
