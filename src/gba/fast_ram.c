// C implementations of routines copied to internal work RAM.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    uint32_t unknown0[9];
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    const uint32_t *next;
    uint32_t word;
    int left;
} Bits;
typedef struct {
    int32_t row[4][3];
} Matrix;
typedef struct {
    int32_t position, step;
    const int8_t *samples;
    int32_t volume;
} Voice; // 14 bit fraction

typedef struct {
    uint8_t unknown0[5], ready; // +05: a complete package has arrived
    uint8_t unknown6[0x22];
    void *checked, *received; // +28: packages to read, packages in receipt
} CableBuffers;

#define CABLE ((volatile CableBuffers *)RAM_cable)
#define INTERRUPTS_ON (*(volatile uint8_t *)IO_IME)

static inline unsigned read_bit(Bits *b) {
    if (--b->left < 0) {
        b->word = *b->next++;
        b->left = 31;
    }
    unsigned bit = b->word >> 31;
    b->word <<= 1;
    return bit;
}

static unsigned read_bits(Bits *b, unsigned count) {
    unsigned value = 0;
    while (count--)
        value = value << 1 | read_bit(b);
    return value;
}

// At least 2: a 1, then bits followed each by a bit "still".
static unsigned read_length(Bits *b) {
    unsigned value = 1;
    do
        value = value << 1 | read_bit(b);
    while (read_bit(b));
    return value;
}

static uint8_t *unpack(uint8_t *to, const uint32_t *from, const uint8_t *table) {
    Bits b = {from, 0, 0};
    // The size of a read byte comes out of an uninitialized register if the stream does not fix it
    // first.
    unsigned literal_bits = 0, literal_base = 0, low_bits = 8, distance = 1, count;
#define TRANSLATED(v) (table ? table[v] : (v))
    for (;;) {
        if (read_bit(&b)) { // 1: byte
            unsigned value = read_bits(&b, literal_bits) + literal_base;
            *to++ = TRANSLATED(value);
            continue;
        }
        if (read_bit(&b)) { // 01: copy
            unsigned high = read_length(&b);
            if (high == 2) { // same distance as the previous one
                count = read_length(&b);
            } else {
                distance = ((high - 3) << low_bits) + read_bits(&b, low_bits);
                count = read_length(&b);
                if (distance >= 0x10000)
                    count += 3;
                else if (distance >= 0x37FF)
                    count += 2;
                else if (distance >= 0x27F)
                    count += 1;
                else if (distance <= 127)
                    count += 4;
            }
        } else if (read_bit(&b)) { // 001: near byte, zero or setting
            int back = (int)read_bits(&b, 4) - 1;
            if (back == 0) {
                *to++ = 0; // never translated by the table
            } else if (back > 0) {
                *to = to[-back];
                to++;
            } else if (read_bit(&b)) { // blocks of 256 bytes gross
                do {
                    for (int i = 0; i < 256; i++) {
                        unsigned value = read_bits(&b, 8);
                        *to++ = TRANSLATED(value);
                    }
                } while (read_bit(&b));
            } else {
                literal_base = 0;
                literal_bits = 7 + read_bit(&b);
                if (literal_bits == 7)
                    literal_base = read_bits(&b, 8);
            }
            continue;
        } else { // 000: short copy, fine or fine
            unsigned near = read_bits(&b, 7);
            count = read_bits(&b, 2);
            if (!near) {
                if (!count)
                    return to;
                low_bits = read_bits(&b, count + 3);
                continue;
            }
            distance = near;
            count += 2;
        }
        do {
            *to = to[-(int)distance];
            to++;
        } while (--count);
    }
}

// 8 × 8, 64 bytes each; `skip` words skipped after each row.
static inline void copy_tiles(const uint8_t *from, int stride, int width, int height, uint32_t *to,
                              int skip) {
    do {
        const uint8_t *tile = from;
        int columns = width;
        do {
            const uint8_t *line = tile;
            for (int y = 0; y < 8; y++, line += stride) {
                *to++ = ((const uint32_t *)line)[0];
                *to++ = ((const uint32_t *)line)[1];
            }
            tile += 8;
        } while ((columns -= 8) != 0);
        from += stride * 8;
        to += skip;
    } while ((height -= 8) != 0);
}

static inline int32_t project_row(const int32_t *v, const Matrix *m, int column) {
    int64_t sum = 0;
    for (int k = 0; k < 3; k++)
        sum += (int64_t)v[k] * m->row[k][column];
    return sum >> 10;
}

static int clamp_sample(int v) { return v > 127 ? 127 : v < -128 ? -128 : v; }

// 03000040, relay 08049120.
void fast_unpack(uint8_t *to, const uint32_t *from) { unpack(to, from, 0); }

// 03000CA0, relay 080491A8. Bytes read pass through a table; zeros and copies, no.
void fast_unpack_mapped(uint8_t *to, const uint32_t *from, const uint8_t *table) {
    unpack(to, from, table);
}

// 030002DC, relay 0804918C. Translates non-zero bytes; `bytes` multiple of four, not zero.
void fast_recolour(uint32_t *to, const uint32_t *from, const uint8_t *table, int bytes) {
    do {
        uint32_t in = *from++, out = 0;
        for (int shift = 0; shift < 32; shift += 8) {
            uint8_t colour = in >> shift;
            if (colour)
                out |= (uint32_t)table[colour] << shift;
        }
        *to++ = out;
    } while ((bytes -= 4) != 0);
}

// 03000330, without calling. Sets up an image of the size of the canvas; null bytes are
// transparent.
void fast_overlay(Canvas *c, const uint8_t *image) {
    for (int i = 0; i < (c->size & ~3); i++)
        if (image[i])
            c->pixels[i] = image[i];
}

// 03000388, relay 08049150. All canvas.
void fast_canvas_to_tiles(const Canvas *c, uint32_t *tiles) {
    copy_tiles(c->pixels, c->width, c->width, c->height, tiles, 0);
}

// 03000414, without calling. The rectangle alone, in its place in the tiles of the whole canvas.
void fast_area_in_place(const Canvas *c, uint8_t *tiles, const Rect *r) {
    int width = r->right - r->left;
    copy_tiles(c->pixels + c->width * r->top + r->left, c->width, width, r->bottom - r->top,
               (uint32_t *)(tiles + c->width * r->top + r->left * 8), (c->width - width) * 2);
}

// 030004C0, relay 0804915C. The rectangle alone, its tiles in a row.
void fast_area_to_tiles(const Canvas *c, uint32_t *tiles, const Rect *r) {
    copy_tiles(c->pixels + c->width * r->top + r->left, c->width, r->right - r->left,
               r->bottom - r->top, tiles, 0);
}

// 03000560, relay 08049174. out = a, then b; out may be a or b.
void fast_multiply(Matrix *out, const Matrix *a, const Matrix *b) {
    Matrix r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            r.row[i][j] = project_row(a->row[i], b, j) + (i == 3 ? b->row[3][j] : 0);
    *out = r;
}

// 03000700, relay 08049180. Place a point; out may be v.
void fast_transform(int32_t out[3], const int32_t v[3], const Matrix *m) {
    int32_t x = project_row(v, m, 0) + m->row[3][0], y = project_row(v, m, 1) + m->row[3][1];
    out[2] = project_row(v, m, 2) + m->row[3][2];
    out[0] = x;
    out[1] = y;
}

// 03000768, relay 08049138.
void fast_copy_words(uint32_t *to, const uint32_t *from, int bytes) {
    do
        *to++ = *from++;
    while ((bytes -= 4) > 0);
}

// 030007A8, relay 0804912C.
void fast_fill_words(uint32_t *to, uint32_t value, int bytes) {
    do
        *to++ = value;
    while ((bytes -= 4) > 0);
}

// 030007FC, relay 08049144.
void fast_copy_halves(uint16_t *to, const uint16_t *from, int bytes) {
    int count = bytes ? (bytes + 1) / 2 : 8;
    do
        *to++ = *from++;
    while (--count);
}

// 03000858, relay 08049168. `bytes` counts bytes, but half-words are written.
void fast_fill_halves(uint16_t *to, uint16_t value, int bytes) {
    do
        *to++ = value;
    while ((bytes -= 2) > 0);
}

// 03000868, rowed by update_voice in the voice, called by this address. Adds a voice to the mix;
// zero adds eight.
void fast_mix(const Voice *v, int32_t *mix, unsigned count) {
    const int8_t *at = v->samples + (v->position >> 14);
    uint32_t fraction = (uint32_t)v->position << 18, step = (uint32_t)v->step << 18;
    if (!count)
        count = 8;
    do {
        *mix++ += v->volume * *at;
        fraction += step;
        at += (v->step >> 14) + (fraction < step);
    } while (--count);
}

// 03000A4C, relay 080491B4. Each word carries both tracks, 16 bits each; the mixture is reset to
// zero.
void fast_split(uint16_t *low, uint16_t *high, uint32_t *mix, int count) {
    do {
        uint32_t a = mix[0], b = mix[1];
        *mix++ = 0;
        *mix++ = 0;
        *low++ = (clamp_sample((int16_t)a >> 6) & 255) | clamp_sample((int16_t)b >> 6) << 8;
        *high++ = (clamp_sample((int32_t)a >> 22) & 255) | clamp_sample((int32_t)b >> 22) << 8;
    } while ((count -= 2) > 0);
}

// 03000000, relay 080491C0. Exchange both buffers without interruption; makes it true if a packet
// was waiting.
unsigned fast_swap_received(void) {
    INTERRUPTS_ON = 0;
    void *checked = CABLE->checked;
    CABLE->checked = CABLE->received;
    CABLE->received = checked;
    unsigned ready = CABLE->ready;
    CABLE->ready = 0;
    INTERRUPTS_ON = 1;
    return ready;
}
