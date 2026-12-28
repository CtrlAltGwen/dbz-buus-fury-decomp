// Letters and texts drawn in a canvas.
#include "../addresses.h"
#include <stdint.h>
#include <stdarg.h>

typedef struct Font Font;
typedef struct Text Text;

struct Font {
    const uint16_t
        *glyphs;  // +0: glyphs[letter]: place of its width, followed by its columns ; 0 if absent
    int32_t wide; // +4: place of each letter, in half words, then width and
    const uint16_t *wide_columns; // +8: their columns, after
};
_Static_assert(sizeof(Font) == 12, "Font");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;

struct Text {
    uint8_t align; // +0: 0 left, 1 centered, 2 right; bit 2: stop at first line
    uint8_t line_height, shadow, colour;     // +1
    int32_t x, y;                            // +4: y, 12 pixels below the top of the letters
    const Font *font;                        // +12
    Rect clip;                               // +16
    void (*draw)(Text *, unsigned, Point *); // +32: Draws a letter and advances
};

typedef struct {
    const Letter *start, *end;
    int32_t width, last;
} Line;

typedef struct {
    uint8_t align, line_height;  // 0 left, 1 center, 2 right
    uint8_t shadow, shade;       // +2: shadow or outline, tinted letters
    int32_t x, y;                // +4: y is the base line, 12 pixels below the top of the letters
    const Font *font;            // +12
    Rect clip;                   // +16
    uintptr_t draw;              // +32: drawing of a letter (context, letter, position)
    uint8_t *pixels;             // +36
    int32_t width, height, size; // +40
} Canvas;

typedef struct {
    const uint16_t *columns;
    int width;
} Glyph;

// Visible part of a letter.
typedef struct {
    Rect area;
    int first;     // first column visible from the position of the letter
    int shift;     // hidden lines at the top
    uint32_t mask; // once offset, visible lines
} Window;

typedef struct {
    uint16_t width, height;
    uint8_t pixels[];
} Picture;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
enum { NEW_LINE = 10, NEW_PAGE = 11, COLOUR = 8 }; // 11: end of one page (cut_line)
#define WIDTH_OF(font, text) CALL(int (*)(const Font *, const Letter *), ROM_text_width)(font, text)
#define WIDTH_OF_FIRST(font, text, count)                                                          \
    CALL(int (*)(const Font *, const Letter *, int), ROM_text_part_width)(font, text, count)
#define DIVIDE_10(n)                                                                               \
    CALL(uint64_t (*)(uint32_t), ROM_divide_by_10_unsigned)(n) // remains in r0, quotient in r1
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(uint8_t *, int, int), ROM_fill_bytes)(to, value, bytes)
#define INIT_TEXT(c, font, clip)                                                                   \
    CALL(void *(*)(Canvas *, const Font *, const Rect *), ROM_init_text)(c, font, clip)
#define COMMON_RECT(out, a, b)                                                                     \
    CALL(void (*)(Rect *, const Rect *, const Rect *), ROM_rect_common)(out, a, b)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(const Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)

#define RECOLOUR(to, from, map, bytes)                                                             \
    CALL(void (*)(uint8_t *, const uint8_t *, const uint8_t *, unsigned), ROM_recolour)            \
    (to, from, map, bytes)

#define FIRST_WIDE 256
#define LETTERS 0x1D9D
#define MAX_COLUMNS 32
#define LETTER_HEIGHT 16 // one more line with shadow or outline

ALWAYS int advance_of(const Font *f, unsigned letter) {
    return letter < 255 ? f->glyphs[f->glyphs[letter]] + 1 : f->wide + 1;
}

ALWAYS int is_digit(Letter c) { return (unsigned)(c - '0') <= 9; }

// End of the line that starts in `text`: at the last space if it exceeds, if not after the return
// to the line.
ALWAYS const Letter *line_end(const Text *t, const Letter *text, int width) {
    const Letter *space = 0;
    int used = 0;
    for (;;) {
        unsigned letter = *text;
        if (!letter)
            return text;
        if (letter == NEW_LINE)
            return text + 1;
        if (letter == COLOUR) {
            text += 2;
            continue;
        }
        if (letter == ' ')
            space = text;
        used += advance_of(t->font, letter);
        if (used > width)
            return space ? space : text;
        text++;
    }
}

static inline uint8_t *pixel_at(const Canvas *c, int x, int y) {
    return c->pixels + y * c->width + x;
}

// Letter from the police, or false. 255 passes for a large letter and reads before the table, as
// in the original.
static int find_glyph(const Font *f, unsigned letter, Glyph *g) {
    if (letter >= 255) {
        if (letter >= LETTERS)
            return 0;
        g->width = f->wide;
        g->columns = f->wide_columns + (int)(letter - FIRST_WIDE) * g->width;
        return 1;
    }
    unsigned at = f->glyphs[letter];
    if (!at)
        return 0;
    g->width = f->glyphs[at];
    g->columns = f->glyphs + at + 1;
    return 1;
}

static int clip_letter(const Canvas *c, const Point *at, int left, int width, int height,
                       Window *w) {
    Rect box = {at->x + left, at->y, at->x + left + width, at->y + height};
    COMMON_RECT(&w->area, &box, &c->clip);
    if (w->area.left >= w->area.right || w->area.top >= w->area.bottom)
        return 0;
    w->first = w->area.left - at->x;
    w->shift = w->area.top - at->y;
    w->mask = (1u << (w->area.bottom - w->area.top)) - 1;
    return 1;
}

// A column: the letter in its tint, the rest in the shade.
static inline void draw_column(const Canvas *c, uint8_t *p, uint32_t front, uint32_t back) {
    for (; front | back; front >>= 1, back >>= 1, p += c->width) {
        if (front & 1)
            *p = c->shade;
        else if (back & 1)
            *p = c->shadow;
    }
}

// 0803DAAC
void draw_letters(Text *t, const Letter *text, int count, Point *place) {
    do {
        unsigned letter = *text++;
        if (letter == COLOUR) {
            t->colour = *text++;
            count--;
        } else {
            t->draw(t, letter, place);
        }
    } while (--count > 0);
}

// 0803DADA
void draw_text(Text *t, const Letter *text) {
    for (;;) {
        const Letter *end = text;
        while (*end && *end != NEW_LINE)
            end++;
        int count = end - text;
        if (count) {
            int width = WIDTH_OF_FIRST(t->font, text, count);
            Point place; // Alignment 3: x is not filled, as in the original
            place.y = t->y - 12;
            switch (t->align & 3) {
            case 0:
                place.x = t->x;
                if (!*end)
                    t->x += width;
                break;
            case 1:
                place.x = t->x - ((width + 1) >> 1);
                break;
            case 2:
                place.x = t->x - width;
                break;
            }
            draw_letters(t, text, count, &place);
        }
        if (t->align & 4 || !*end)
            return;
        t->y += t->line_height;
        text = end + 1;
    }
}

// 0803DB7C
void format_values(Letter *out, const Letter *format, const uintptr_t **values) {
    for (; *format; format++) {
        if (*format != '%') {
            *out++ = *format;
            continue;
        }
        Letter fill = ' ';
        int width = 0;
        format++;
        if (*format == '0') {
            fill = '0';
            format++;
        }
        while (is_digit(*format))
            width = width * 10 + *format++ - '0';
        switch (*format) {
        case 0:
            *out = 0;
            return;
        case 's':
            for (const Letter *s = (const Letter *)*(*values)++; *s; s++)
                *out++ = *s;
            break;
        case 'S':
            for (const uint8_t *s = (const uint8_t *)*(*values)++; *s; s++)
                *out++ = *s;
            break;
        case 'd': {
            int32_t value = *(*values)++;
            uint8_t digits[16]; // Inverted
            int count = 0, negative = value < 0;
            uint32_t rest = negative ? -(uint32_t)value : value;
            do {
                uint64_t parts = DIVIDE_10(rest);
                digits[count++] = (uint32_t)parts + '0';
                rest = parts >> 32;
            } while (rest);
            if (negative)
                digits[count++] = '-';
            for (int blanks = width - count; blanks > 0; blanks--)
                *out++ = fill;
            while (count)
                *out++ = digits[--count];
        }
        }
    }
    *out = 0;
}

// 0803DC96
void draw_format(Text *t, const Letter *format, ...) {
    Letter text[256];
    va_list values;
    va_start(values, format);
    format_values(text, format, (const uintptr_t **)&values);
    va_end(values);
    draw_text(t, text);
}

// 0803DCC4
void draw_fitted(Text *t, int width, const Letter *text) {
    if (WIDTH_OF(t->font, text) <= width) {
        draw_text(t, text);
        return;
    }
    Letter cut[128], *out = cut;
    int used = 2 * (t->font->glyphs[t->font->glyphs['.']] + 1);
    for (;;) {
        unsigned letter = *text;
        used += advance_of(t->font, letter);
        if (used > width)
            break;
        text++;
        *out++ = letter;
    }
    *out++ = '.';
    *out++ = '.';
    *out = 0;
    draw_text(t, cut);
}

// 0803DD38
void draw_fitted_format(Text *t, int width, const Letter *format, ...) {
    Letter text[128];
    va_list values;
    va_start(values, format);
    format_values(text, format, (const uintptr_t **)&values);
    va_end(values);
    draw_fitted(t, width, text);
}

// 0803DD66
void draw_wrapped(Text *t, int width, const Letter *text) {
    Point place;
    place.y = t->y - 12;
    while (place.y < t->clip.bottom) {
        while (*text == ' ')
            text++;
        if (!*text)
            return;
        const Letter *end = line_end(t, text, width);
        int count = end - text;
        if (count && place.y > t->clip.top - 16) {
            int used = WIDTH_OF_FIRST(t->font, text, count);
            switch (t->align) {
            case 0:
                place.x = t->x;
                break;
            case 1:
                place.x = t->x - ((used + 1) >> 1);
                break;
            case 2:
                place.x = t->x - used;
                break;
            }
            draw_letters(t, text, count, &place);
        }
        place.y += t->line_height;
        t->y += t->line_height;
        text = end;
    }
}

// 0803DE6A
void cut_line(const Text *t, const Letter *text, int width, Line *line) {
    while (*text == ' ' || *text == NEW_LINE || *text == NEW_PAGE)
        text++;
    line->start = line->end = text;
    line->last = 0;
    line->width = 0;
    const Letter *space = 0;
    int width_at_space = 0;
    for (;;) {
        unsigned letter = *line->end;
        if (letter == 0 || letter == NEW_PAGE) {
            line->last = 1;
            return;
        }
        if (letter == NEW_LINE)
            return;
        if (letter == COLOUR) {
            line->end += 2;
            continue;
        }
        if (letter == ' ') {
            space = line->end;
            width_at_space = line->width;
        }
        int used = line->width + advance_of(t->font, letter);
        if (used > width) {
            if (space) {
                line->end = space;
                line->width = width_at_space;
            }
            return;
        }
        line->end++;
        line->width = used;
    }
}

// 0803DEFA
void format_letters(Letter *out, const Letter *format, ...) {
    va_list values;
    va_start(values, format);
    format_values(out, format, (const uintptr_t **)&values);
    va_end(values);
}

// 0803F444
void draw_letter(Canvas *c, unsigned letter, Point *at) {
    Glyph g;
    Window w;
    if (!find_glyph(c->font, letter, &g))
        return;
    if (clip_letter(c, at, 0, g.width, LETTER_HEIGHT, &w)) {
        const uint16_t *column = g.columns + w.first;
        uint8_t *p = pixel_at(c, w.area.left, w.area.top);
        for (int n = w.area.right - w.area.left; n > 0; n--)
            draw_column(c, p++, *column++ >> w.shift & w.mask, 0);
    }
    at->x += g.width + 1;
}

// 0803F540
Canvas *create_canvas(Canvas *c, int width, int height) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return c;
    Rect clip = {0, 0, width, height};
    INIT_TEXT(c, 0, &clip);
    c->width = width;
    c->height = height;
    c->size = width * height;
    c->pixels = ALLOCATE(c->size);
    c->draw = ROM_draw_letter | 1;
    c->shade = 0;
    return c;
}

// 0803F5A4
void draw_letter_shadow(Canvas *c, unsigned letter, Point *at) {
    Glyph g;
    Window w;
    if (!find_glyph(c->font, letter, &g))
        return;
    if (clip_letter(c, at, 0, g.width + 1, LETTER_HEIGHT + 1, &w)) {
        uint32_t front[MAX_COLUMNS], shadow[MAX_COLUMNS];
        int i = 0;
        shadow[0] = 0;
        for (; i < g.width; i++) {
            front[i] = g.columns[i];
            shadow[i + 1] = g.columns[i] << 1;
        }
        front[i] = 0;
        uint8_t *p = pixel_at(c, w.area.left, w.area.top);
        for (i = w.first; i < w.first + w.area.right - w.area.left; i++)
            draw_column(c, p++, front[i] >> w.shift & w.mask, shadow[i] >> w.shift & w.mask);
    }
    at->x += g.width + 1;
}

// 0803F70C
void draw_letter_outline(Canvas *c, unsigned letter, Point *at) {
    Glyph g;
    Window w;
    if (!find_glyph(c->font, letter, &g))
        return;
    if (clip_letter(c, at, -1, g.width + 2, LETTER_HEIGHT + 1, &w)) {
        uint32_t front[MAX_COLUMNS], outline[MAX_COLUMNS]; // Outline[i]: column i - 1 of the letter
        int i = 0;
        outline[0] = outline[1] = 0;
        for (; i < g.width; i++) {
            uint32_t bits = g.columns[i];
            front[i] = bits;
            outline[i] |= bits;
            outline[i + 1] |= bits >> 1 | bits << 1;
            outline[i + 2] = bits;
        }
        front[i] = 0;
        uint8_t *p = pixel_at(c, w.area.left, w.area.top);
        for (i = w.first; i < w.first + w.area.right - w.area.left; i++)
            draw_column(c, p++, i < 0 ? 0 : front[i] >> w.shift & w.mask,
                        outline[i + 1] >> w.shift & w.mask);
    }
    at->x += g.width + 1;
}

// 0803F89A
void draw_image(Canvas *c, const Picture *image, const Point *at) {
    uint8_t *row = pixel_at(c, at->x, at->y);
    const uint8_t *from = image->pixels;
    for (int y = 0; y < image->height; y++, row += c->width)
        for (int x = 0; x < image->width; x++, from++)
            if (*from)
                row[x] = *from;
}

// 0803F8E2
void copy_rect(Canvas *c, const uint8_t *from, const Rect *r, int stride) {
    int width = r->right - r->left, height = r->bottom - r->top;
    if (!(width * height))
        return;
    uint8_t *p = pixel_at(c, r->left, r->top);
    int down = c->width - width; // Once read: the canvas is no longer read
    do {
        int n = width;
        do {
            if (*from)
                *p = *from;
            from++;
            p++;
        } while (--n);
        p += down;
        from += stride - width;
    } while (--height);
}

// 0803F922
void copy_rect_packed(Canvas *c, const uint8_t *from, const Rect *r) {
    int width = r->right - r->left, height = r->bottom - r->top, down = c->width - width;
    uint8_t *p = pixel_at(c, r->left, r->top);
    do {
        int n = width;
        do {
            if (*from)
                *p = *from;
            from++;
            p++;
        } while (--n);
        p += down;
    } while (--height);
}

// 0803F95C
void fill_transparent(Canvas *c, int colour) {
    uint8_t *p = c->pixels;
    int n = c->size;
    do {
        if (!*p)
            *p = colour;
        p++;
    } while (--n);
}

// 0803F974
void fill_rect(Canvas *c, const Rect *r, int colour) {
    int width = r->right - r->left;
    uint8_t *p = pixel_at(c, r->left, r->top);
    for (int y = r->top; y < r->bottom; y++, p += c->width)
        FILL_BYTES(p, colour, width);
}

// 0803F9B8
void canvas_to_tiles(const Canvas *c, uintptr_t to) {
    Rect whole = {0, 0, c->width, c->height};
    CANVAS_PART(c, to, &whole);
}

// 0803F9D4
void recolour_rect(Canvas *c, const Rect *r, const uint8_t *map) {
    int height = r->bottom - r->top, width = r->right - r->left;
    uint8_t *p = pixel_at(c, r->left, r->top);
    for (; height; height--, p += c->width)
        RECOLOUR(p, p, map, width);
}

// 0804001A
int text_part_width(const Font *font, const uint16_t *text, unsigned count) {
    int width = 0;
    while (count--) {
        unsigned letter = *text++;
        width += (letter < 255 ? font->glyphs[font->glyphs[letter]] : font->wide) + 1;
    }
    return width;
}
