// Writing and reading of the EEPROM.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    uint32_t bytes;
    uint16_t pages, wait;
    uint8_t bits; // +8: bits of a page number
} StorageChip;

typedef struct {
    uint32_t bytes;
    uint16_t pages, wait;
    uint8_t bits;
} Config;

#define CALL(type, address) ((type)((address) | 1))
#define REG16(address) (*(volatile uint16_t *)(address))
#define VCOUNT REG16(IO_VCOUNT)
#define CHIP (*(const StorageChip *volatile *)RAM_chip)
#define CHIP_512 ((const StorageChip *)DATA_chip_512)
#define CHIP_8K ((const StorageChip *)DATA_chip_8_k)
#define STORAGE_PORT ((volatile uint16_t *)0x0D000000)
enum {
    STORAGE_VERIFY_FAILED = 0x8000,
    STORAGE_CHIP_TOO_SMALL = 0x8080,
    STORAGE_BAD_PAGE = 0x80FF,
    STORAGE_TIMEOUT = 0xC001
};
#define SERIAL_DMA(from, to, count)                                                                \
    CALL(void (*)(const uint16_t *, volatile uint16_t *, unsigned), ROM_serial_dma)(from, to, count)
#define VERIFY_PAGE(page, from)                                                                    \
    CALL(uint32_t (*)(uint16_t, const uint16_t *), ROM_verify_page)(page, from)
#define CONFIG (*(const Config *volatile *)RAM_chip)
#define PORT ((volatile uint16_t *)0x0d000000)
#define IME REG16(IO_IME)
#define WAITCNT REG16(IO_WAITCNT)
uint32_t write_page(uint32_t page, const uint16_t *from, uint32_t settle);
void serial_dma(const volatile uint16_t *src, volatile uint16_t *dst, unsigned count);

// 080407A0
int select_storage_chip(uint32_t kilobits) {
    switch ((uint16_t)kilobits) {
    case 4:
        CHIP = CHIP_512;
        return 0;
    case 64:
        CHIP = CHIP_8K;
        return 0;
    default:
        CHIP = CHIP_512;
        return 1;
    }
}

// 08040918
int write_page_settled(uint32_t page, const uint16_t *from) {
    return (uint16_t)write_page((uint16_t)page, from, 1);
}

// 0804092C
uint32_t write_page(uint32_t page, const uint16_t *from, uint32_t settle) {
    uint16_t frame[82];
    page = (uint16_t)page;
    if (page >= CHIP->pages)
        return STORAGE_BAD_PAGE;

    // One bit per half-word, weight high in mind: 1, 0, page number, 64 bits of data, 0.
    uint16_t *p = frame + CHIP->bits + 66;
    *p = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned value = *from++;
        for (int j = 0; j < 16; ++j, value >>= 1)
            *--p = value;
    }
    for (int i = 0; i < CHIP->bits; ++i, page >>= 1)
        *--p = page;
    *--p = 0;
    *--p = 1;
    SERIAL_DMA(frame, STORAGE_PORT, CHIP->bits + 67);

    int ready = 0;
    unsigned last = VCOUNT, lines = 0;
    for (;;) {
        if (!ready && *STORAGE_PORT & 1) {
            ready = 1;
            if (!(uint8_t)settle)
                return 0;
        }
        unsigned now = VCOUNT;
        if (now == last)
            continue;
        lines += now > last ? now - last : now + 228 - last;
        if (lines > 136)
            return !ready && !(*STORAGE_PORT & 1) ? STORAGE_TIMEOUT : 0;
        last = now;
    }
}

// 08040AE4
int program_page_settled(uint32_t page, const uint16_t *from) {
    unsigned status = 0;
    for (int i = 0; i < 3; ++i) {
        status = (uint16_t)write_page_settled((uint16_t)page, from);
        if (!status)
            status = (uint16_t)VERIFY_PAGE(page, from);
        if (!status)
            break;
    }
    return status;
}

// 08040B24
int write_page_quickly(uint32_t page, const uint16_t *from) {
    if (CHIP->bytes == 512)
        return STORAGE_CHIP_TOO_SMALL;
    return (uint16_t)write_page((uint16_t)page, from, 0);
}

// 08040B5C
int program_page(uint32_t page, const uint16_t *from) {
    unsigned status = 0;
    for (int i = 0; i < 3; ++i) {
        status = (uint16_t)write_page_quickly((uint16_t)page, from);
        if (!status)
            status = (uint16_t)VERIFY_PAGE(page, from);
        if (!status)
            break;
    }
    return status;
}

// Each half-word DMA carries a bit of low weight, high bit first.
uint32_t read_page(uint16_t page, uint16_t *dst) {
    uint16_t frame[68];
    if (page >= CONFIG->pages)
        return 0x80ff;
    unsigned bits = CONFIG->bits;
    uint16_t *p = frame + bits + 2;
    *p = 0;
    uint8_t i = 0;
    do {
        __asm__("" : "+l"(i));
        *--p = page;
        page >>= 1;
    } while (++i < CONFIG->bits);
    frame[0] = frame[1] = 1;
    serial_dma(frame, PORT, bits + 3);
    serial_dma(PORT, frame, 68);
    p = frame + 4;
    __asm__ volatile("nop");
    for (int i = 3; i >= 0; --i) {
        uint16_t value = 0;
        for (uint8_t j = 0; j < 16; ++j) {
            __asm__("" : "+l"(j));
            value = (value << 1) | (*p++ & 1);
        }
        dst[i] = value;
        __asm__ volatile(".rept 5\n nop\n .endr");
    }
    return 0;
}

uint32_t verify_page(uint16_t page, const uint16_t *src) {
    uint16_t actual[4];
    if (page >= CONFIG->pages)
        return 0x80ff;
    read_page(page, actual);
    __asm__ volatile(".rept 3\n nop\n .endr");
    for (unsigned i = 0; i < 4; ++i) {
        __asm__ volatile(".rept 8\n nop\n .endr");
        if (src[i] != actual[i])
            return 0x8000;
    }
    return 0;
}

// 080407E8
void serial_dma(const volatile uint16_t *src, volatile uint16_t *dst, unsigned count) {
    uint16_t ime = IME;
    IME = 0;
    WAITCNT = (WAITCNT & 0xf8ff) | CONFIG->wait;
    volatile uint32_t *dma = (volatile uint32_t *)IO_DMA3SAD;
    dma[0] = (uintptr_t)src;
    dma[1] = (uintptr_t)dst;
    __asm__ volatile(".rept 6\n nop\n .endr");
    dma[2] = 0x80000000u | (uint16_t)count;
    while (REG16(IO_DMA3CNT_H) & 0x8000) {
    }
    IME = ime;
}
