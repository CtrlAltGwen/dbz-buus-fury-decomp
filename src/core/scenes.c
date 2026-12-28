// Scene stack and transitions.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef int (*Int1)(void *);

typedef struct {
    uint8_t unknown0;
    uint8_t can_restart;              // +1: combination of recovery allowed
    uint16_t held, pressed, released; // +2
} Pad;

typedef struct {
    void *volatile current;
    volatile uint32_t frames; // +4
} Scenes;

typedef struct {
    uintptr_t methods;
    int32_t result;
} LastScene;

// ALFP 0 addresses. Thumb pointers keep their fashion bit.
typedef uint32_t Word;

#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define PAD ((Pad *)RAM_input)
#define INTERRUPTS ((void **)RAM_interrupts) // +0: back from frame
#define SOUND_SYSTEM ((void *)RAM_sound)
#define EEPROM ((void *)RAM_eeprom)
#define SESSION                                                                                    \
    (*(void **)RAM_session) // session with two consoles, or its replacement for a player
#define REGISTER(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define INTERRUPT_ENABLE REGISTER(0x200)
#define SCENES ((Scenes *)RAM_scenes)
#define NO_SCENE ((void *)RAM_no_scene)          // empty scene, during the changes
#define LAST_SCENE ((LastScene *)RAM_last_scene) // scene that immediately returns a result
void poll_pad(Pad *pad);

// 0803D784
void on_vertical_blank(void) {
    if (SESSION)
        METHOD(Void1, SESSION, 24)(SESSION);
    void *scene = SCENES->current;
    METHOD(Void1, scene, 16)(scene);
}

// 0803D7AA
void *start_engine(void *engine) {
    if (!engine && !(engine = ALLOCATE(1)))
        return 0;
    CALL(void (*)(Pad *), ROM_reset_keys)(PAD);
    CALL(void (*)(void), ROM_init_heap)(); // the heap
    CALL(void (*)(void *), ROM_start_interrupts)(INTERRUPTS);
    CALL(void (*)(void), ROM_open_idle_session)(); // default session
    INTERRUPTS[0] = CALL(void *, ROM_on_vertical_blank);
    INTERRUPT_ENABLE |= 1;
    CALL(Void1, ROM_start_sound)(SOUND_SYSTEM);
    CALL(Void1, ROM_load_save)(EEPROM);
    poll_pad(PAD);
    return engine;
}

// 0803D7FA
int run_scene(void) {
    int result;
    do {
        void *scene = SCENES->current;
        METHOD(Void1, scene, 12)(scene);
        CALL(Void1, ROM_mix_sound)(SOUND_SYSTEM);
        CALL(void (*)(void *, int), ROM_wait_interrupt)(INTERRUPTS, 1); // Back from frame
        SCENES->frames++;
        poll_pad(PAD);
        if (!METHOD(Int1, SESSION, 20)(SESSION))
            CALL(void (*)(void), ROM_report_link_loss)();
        scene = SCENES->current;
        result = METHOD(Int1, scene, 20)(scene);
    } while (!result);
    return result;
}

// 0803D876
void end_scene(int result) {
    LAST_SCENE->result = result;
    void *scene = SCENES->current;
    SCENES->current = NO_SCENE;
    METHOD(Void1, scene, 8)(scene);
    METHOD(Void1, LAST_SCENE, 4)(LAST_SCENE);
    SCENES->current = LAST_SCENE;
}

// 08011C0C
Word broadcast_event(Word manager, Word event, Word argument) {
    typedef Word (*Handler)(Word, Word, Word);
    Word result = 0;
    for (unsigned group = 0; group < 2; ++group) {
        volatile Word *list = (volatile Word *)(manager + (group ? 0x40c : 4));
        for (int i = list[0]; i > 0; --i) {
            Word object = list[i];
            Word table = *(Word *)object;
            Handler handle = (Handler)(table + *(Word *)(table + 36));
            result |= handle(object, event, argument);
        }
    }
    return result;
}
