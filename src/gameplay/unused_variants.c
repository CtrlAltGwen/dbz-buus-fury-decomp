// Variations without known call.
#include "../addresses.h"
#include <stdint.h>

// Action zones, as in map_screen.c. The following constructors accept an object already
// allocated; the versions used by the cards (create_passage...) always allocate.
typedef struct {
    uintptr_t methods;
    int16_t left, top, right, bottom;
    uintptr_t source; // +12
} Zone;

typedef struct {
    uintptr_t create, source;
    int16_t left, top, right, bottom;
    uintptr_t data; // +16: direction (one byte), code or script
} ZoneEntry;

typedef struct {
    Zone zone;
    uint8_t direction, key; // +16
    const ZoneEntry *entry; // +20
} Passage;

typedef struct {
    Zone zone;
    uintptr_t code;     // +16
    int32_t context[4]; // +20
} ExpressionZone;

typedef struct {
    Zone zone;
    uint16_t result, pad18; // +16
    uintptr_t script;       // +20
} ScriptZone;

#define CALL(type, address) ((type)(address))
#define ALLOC (ROM_allocate_block | 1)

static void *place_zone(void *zone, const ZoneEntry *entry, unsigned bytes, uintptr_t methods) {
    Zone *z = zone;
    if (!z) {
        z = CALL(Zone * (*)(unsigned), ALLOC)(bytes);
        if (!z)
            return 0;
    }
    CALL(void (*)(Zone *, const ZoneEntry *), (ROM_create_zone | 1))(z, entry);
    z->methods = methods;
    return z;
}

static Passage *finish_passage(Passage *p, const ZoneEntry *entry, unsigned direction,
                               uintptr_t keys) {
    p->entry = entry;
    p->direction = direction;
    p->key = ((const uint8_t *)keys)[direction];
    return p;
}

// 080071C4
Passage *init_passage(Passage *p, const ZoneEntry *entry) {
    p = place_zone(p, entry, sizeof(Passage), TABLE_Passage);
    return p ? finish_passage(p, entry, (uint8_t)entry->data, DATA_facing_keys) : 0;
}

// 08007304
ExpressionZone *init_expression_zone(ExpressionZone *z, const ZoneEntry *entry) {
    z = place_zone(z, entry, sizeof(ExpressionZone), TABLE_ExpressionZone);
    if (!z)
        return 0;
    z->code = entry->data;
    for (int i = 0; i < 4; i++)
        z->context[i] = 0;
    return z;
}

// 080073C0
ScriptZone *init_script_zone(ScriptZone *z, const ZoneEntry *entry) {
    z = place_zone(z, entry, sizeof(ScriptZone), TABLE_ScriptZone);
    if (!z)
        return 0;
    z->script = entry->data;
    z->result = 0;
    return z;
}

// 08007574
Passage *init_exit(Passage *p, const ZoneEntry *entry) {
    p = place_zone(p, entry, sizeof(Passage), TABLE_ExitZone);
    return p ? finish_passage(p, entry, entry->data & 15, DATA_facing_keys_2) : 0;
}
