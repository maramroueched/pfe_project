/**
 * @file ssd1306.h
 * @brief SSD1306 OLED Display Driver
 * 
 * Contrôleur I2C pour afficheur OLED SSD1306 128x64
 * Interface: I2C2 (PB10=SCL, PB11=SDA)
 * Adresse: 0x3C (avec ALT=GND)
 */

#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32f4xx_hal.h"

/* ====================================
   DIMENSIONS ÉCRAN
   ==================================== */
#define SSD1306_WIDTH           128
#define SSD1306_HEIGHT          64
#define SSD1306_PAGES           (SSD1306_HEIGHT / 8)  /* 8 pages de 8 pixels */

/* ====================================
   ADRESSE I2C
   ==================================== */
#define SSD1306_I2C_ADDR        (0x3C << 1)  /* 0x78 (adresse 7-bit=0x3C, décalée) */

/* ====================================
   COULEURS
   ==================================== */
typedef enum {
    Black = 0,
    White = 1
} SSD1306_COLOR;

/* ====================================
   POLICES
   ==================================== */
typedef struct {
    uint8_t width;
    uint8_t height;
} FontDef;

extern const FontDef Font_7x10;

/* ====================================
   BUFFER FRAMEBUFFER
   ==================================== */
extern uint8_t ssd1306_buffer[SSD1306_PAGES][SSD1306_WIDTH];

/* ====================================
   FONCTIONS PRINCIPALES
   ==================================== */

/**
 * @brief Initialise l'écran OLED via I2C
 */
void ssd1306_Init(void);

/**
 * @brief Remplir l'écran avec une couleur
 * @param color Black ou White
 */
void ssd1306_Fill(SSD1306_COLOR color);

/**
 * @brief Positionner le curseur (pixels, pas caractères)
 * @param x Position X (0-127)
 * @param y Position Y (0-63)
 */
void ssd1306_SetCursor(uint8_t x, uint8_t y);

/**
 * @brief Écrire une chaîne de caractères
 * @param str Chaîne à afficher
 * @param font Police de caractère
 * @param color Couleur (Black ou White)
 */
void ssd1306_WriteString(const char *str, const FontDef *font, SSD1306_COLOR color);

/**
 * @brief Mettre à jour l'écran (envoyer le buffer à l'écran)
 */
void ssd1306_UpdateScreen(void);

/**
 * @brief Écrire un pixel au buffer
 * @param x Position X (0-127)
 * @param y Position Y (0-63)
 * @param color Couleur
 */
void ssd1306_WritePixel(uint8_t x, uint8_t y, SSD1306_COLOR color);

#endif /* SSD1306_H */
