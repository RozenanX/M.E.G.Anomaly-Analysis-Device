#pragma once

#include <stdint.h>

typedef struct {
    uint32_t codepoint;
    uint32_t offset;
    uint8_t width;
    uint8_t rows;
    uint8_t advance;
    int8_t left;
    int8_t top;
} br_glyph_t;

typedef struct {
    const uint8_t *bits;
    const br_glyph_t *glyphs;
    uint16_t count;
    uint8_t line_height;
    uint8_t baseline;
} br_font_t;

extern const br_font_t br_font_body;
extern const br_font_t br_font_heading;
extern const br_font_t br_font_strong;
