/**
 * @file ssd1306_fonts.h
 * @brief Polices de caractères pour SSD1306
 */

#ifndef SSD1306_FONTS_H
#define SSD1306_FONTS_H

#include <stdint.h>
#include "ssd1306.h"

/* ====================================
   POLICE 7x10
   ==================================== */

extern const uint8_t Font_7x10_data[95][10];  /* 95 caractères ASCII (32-126) */

extern const FontDef Font_7x10;

#endif /* SSD1306_FONTS_H */
