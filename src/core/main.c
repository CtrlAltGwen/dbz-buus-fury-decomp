// Main loop and title screen transitions.
#include "../addresses.h"
#include <stdint.h>

// Element screen (276 bytes).
typedef struct Screen {
    uintptr_t methods;
    int32_t count;   // +4
    void *items[64]; // +8
    void *focus;     // +0x108: pressed element, which receives keys alone
    int32_t choice;  // +0x10C: row of the selected element
    int32_t drawn;   // +0x110: 0 asks for a new drawing
} Screen;

#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define OPTIONS ((const uint8_t *)RAM_options)
#define MUSIC RAM_music
#define TITLE_MUSIC DATA_title_music
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define RUN_SCENE CALL(int (*)(void *), ROM_run_modal_scene)
#define CHANGE_SCENE CALL(void (*)(void *), ROM_change_scene)

INLINE void init_screen(Screen *s, uintptr_t methods) {
    s->count = 0;
    s->focus = 0;
    s->choice = 0;
    s->drawn = 0;
    s->methods = methods;
}

INLINE void play_title_music(void) {
    if (*(const uint8_t *)(MUSIC + 5) != 1 || *(const uint32_t *)(MUSIC + 12) != TITLE_MUSIC)
        CALL(void (*)(uintptr_t, uintptr_t), ROM_start_music)(MUSIC, TITLE_MUSIC);
}

// 0800419C
_Noreturn void main(void) {
    int32_t engine;
    CALL(void (*)(void *), ROM_start_engine)(&engine);
    RUN_SCENE(CALL(void *(*)(void *), ROM_create_logo)(0));
    CALL(void (*)(const uint8_t *), ROM_load_options)(OPTIONS);
    play_title_music();
    RUN_SCENE(CALL(void *(*)(void *), ROM_create_title)(0));
    for (;;) {
        Screen *menu = ALLOC(284);
        if (menu)
            init_screen(menu, TABLE_TitleMenu);
        CHANGE_SCENE(menu);
        CALL(int (*)(void), ROM_run_scene)();
    }
}
