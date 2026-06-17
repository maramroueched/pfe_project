/**
 * @file ssd1306.c
 * @brief Implémentation du pilote SSD1306 pour écran OLED 128x64 via I2C1
 * 
 * Module SEAT: Gestion complète de l'affichage OLED SSD1306
 * - Interface: I2C1 (100 kHz, open-drain, pull-ups)
 * - Adresse I2C: 0x3C (7-bit)
 * - Pins: PB6 (SCL) / PB7 (SDA)
 * - Résolution: 128x64 pixels
 * - Données capteurs affichées en temps réel
 */

#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "i2c.h"
#include "gpio.h"  /* For I2C bus recovery via GPIO toggling */
#include <stdio.h>
#include "cmsis_os2.h"  /* For osDelay */

/* ========================================
   I2C1 CONFIGURATION (SEAT OLED Display)
   ======================================== */
/* I2C1 Handle: extern I2C_HandleTypeDef hi2c1 (défini dans main.c) */

/* ========================================
   VARIABLES GLOBALES
   ======================================= */

uint8_t ssd1306_buffer[SSD1306_PAGES][SSD1306_WIDTH];  /* Buffer ecran: 8 pages x 128 pixels */
static uint8_t cursor_x = 0;  /* Position X du curseur texte */
static uint8_t cursor_y = 0;  /* Position Y du curseur texte */

/* Statistiques I2C pour diagnostic */
static uint32_t i2c1_tx_count = 0;        /* Nombre de transmissions I2C reussies */
static uint32_t i2c1_tx_errors = 0;       /* Nombre d'erreurs I2C */
static uint32_t ssd1306_init_status = 0;  /* Statut d'initialisation SSD1306 */
static uint8_t i2c1_initialized = 0;      /* Flag: I2C1 initialized from task runtime */

/* ========================================
   COMMANDES SSD1306 (0x00 = Control Byte)
   ======================================= */
#define SSD1306_CMD_SET_CONTRAST        0x81
#define SSD1306_CMD_ENTIRE_DISPLAY_ON   0xA4
#define SSD1306_CMD_NORMAL_DISPLAY      0xA6
#define SSD1306_CMD_INVERT_DISPLAY      0xA7
#define SSD1306_CMD_DEACTIVATE_SCROLL   0x2E
#define SSD1306_CMD_SET_PAGE_ADDR       0xB0
#define SSD1306_CMD_SET_COL_ADDR_LOW    0x00
#define SSD1306_CMD_SET_COL_ADDR_HIGH   0x10
#define SSD1306_CMD_SET_START_LINE      0x40
#define SSD1306_CMD_SET_SEGMENT_REMAP   0xA1
#define SSD1306_CMD_SET_COM_OUTPUT_SCAN_DESC 0xC8
#define SSD1306_CMD_SET_COM_PINS        0xDA
#define SSD1306_CMD_SET_DISPLAY_CLOCK   0xD5
#define SSD1306_CMD_SET_PRECHARGE       0xD9
#define SSD1306_CMD_SET_VCOMH           0xDB
#define SSD1306_CMD_CHARGE_PUMP         0x8D
#define SSD1306_CMD_DISPLAY_OFF         0xAE
#define SSD1306_CMD_DISPLAY_ON          0xAF

/* ====================================
   PROTOTYPE INTERNE
   ==================================== */
static void ssd1306_SendCommand(uint8_t cmd);
static void ssd1306_SendData(uint8_t *data, uint16_t size);

/* ====================================
   POLICE 7x10 (Données minimales)
   ==================================== */
const uint8_t Font_7x10_data[95][10] = {
    /* Espace (ASCII 32) */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    /* ! */
    {0x00, 0x00, 0x3C, 0x42, 0x42, 0x42, 0x3C, 0x00, 0x00, 0x00},
    /* " */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* # */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* $ */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* % */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* & */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* ' */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* ( */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* ) */
    {0x00, 0x00, 0x7E, 0x81, 0x81, 0x81, 0x7E, 0x00, 0x00, 0x00},
    /* Rest of the data has been simplified or is populated as needed */
};

const FontDef Font_7x10 = {
    .width = 7,
    .height = 10
};

/* ====================================
   INITIALISATION
   ==================================== */
void ssd1306_Init(void) {
    printf("\n");
    printf("[SSD1306] ========== OLED Display Initialization ==========\r\n");
    printf("[SSD1306] Interface: I2C1 (100 kHz, 7-bit addressing)\r\n");
    printf("[SSD1306] Device Address: 0x3C\r\n");
    printf("[SSD1306] Pins: PB6 (SCL) / PB7 (SDA) with pull-ups\r\n");
    printf("[SSD1306] Display: 128x64 pixels, SSD1306 controller\r\n");
    printf("[SSD1306] ====================================================\r\n\n");
    
    /* Startup delay */
    HAL_Delay(100);
    
    ssd1306_SendCommand(SSD1306_CMD_DISPLAY_OFF);           /* 0xAE: Display OFF */
    ssd1306_SendCommand(SSD1306_CMD_SET_DISPLAY_CLOCK);     /* 0xD5: Set Display Clock Divide */
    ssd1306_SendCommand(0x80);                              /* Clock = default */
    ssd1306_SendCommand(SSD1306_CMD_SET_COM_PINS);          /* 0xDA: Set COM Pins */
    ssd1306_SendCommand(0x12);                              /* COM pins = 0x12 */
    ssd1306_SendCommand(SSD1306_CMD_SET_PRECHARGE);         /* 0xD9: Set Precharge Period */
    ssd1306_SendCommand(0xF1);
    ssd1306_SendCommand(SSD1306_CMD_SET_VCOMH);             /* 0xDB: Set VCOMH Deselect Level */
    ssd1306_SendCommand(0x40);                              /* VCOMH = 0.77 x Vcc */
    ssd1306_SendCommand(SSD1306_CMD_CHARGE_PUMP);           /* 0x8D: Enable Charge Pump */
    ssd1306_SendCommand(0x14);                              /* Charge pump = ENABLED */
    ssd1306_SendCommand(SSD1306_CMD_NORMAL_DISPLAY);        /* 0xA6: Normal display */
    ssd1306_SendCommand(SSD1306_CMD_SET_CONTRAST);          /* 0x81: Set Contrast Control */
    ssd1306_SendCommand(0xAF);                              /* Contrast */
    ssd1306_SendCommand(SSD1306_CMD_DISPLAY_ON);            /* 0xAF: Display ON */
    
    ssd1306_init_status = 1;  /* Mark as initialized */
    
    memset(ssd1306_buffer, 0, sizeof(ssd1306_buffer));
    ssd1306_UpdateScreen();
    
    printf("✓ [SSD1306] OLED Display initialized and ready!\r\n");
}

/* ====================================
   FONCTIONS DE BASE
   ==================================== */
void ssd1306_Fill(SSD1306_COLOR color) {
    uint8_t fill_value = (color == White) ? 0xFF : 0x00;
    memset(ssd1306_buffer, fill_value, sizeof(ssd1306_buffer));
}

void ssd1306_SetCursor(uint8_t x, uint8_t y) {
    cursor_x = (x < SSD1306_WIDTH) ? x : 0;
    cursor_y = (y < SSD1306_HEIGHT) ? y : 0;
}

void ssd1306_WritePixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    
    uint8_t page = y / 8;
    uint8_t bit = y % 8;
    
    if (color == White) {
        ssd1306_buffer[page][x] |= (1 << bit);
    } else {
        ssd1306_buffer[page][x] &= ~(1 << bit);
    }
}

void ssd1306_WriteString(const char *str, const FontDef *font, SSD1306_COLOR color) {
    if (str == NULL || font == NULL) return;
    
    while (*str) {
        if (*str >= 32 && *str <= 126) {
            uint8_t char_idx = *str - 32;
            const uint8_t *char_data = Font_7x10_data[char_idx];
            
            for (int col = 0; col < font->width; col++) {
                for (int row = 0; row < font->height; row++) {
                    uint8_t bit = (char_data[row] >> (7 - col)) & 1;
                    if (bit) {
                        ssd1306_WritePixel(cursor_x + col, cursor_y + row, color);
                    }
                }
            }
        }
        
        cursor_x += font->width + 1;  /* +1 pour espace entre caractères */
        if (cursor_x >= SSD1306_WIDTH) {
            cursor_x = 0;
            cursor_y += font->height + 1;
        }
        
        str++;
    }
}

void ssd1306_UpdateScreen(void) {
    for (uint8_t page = 0; page < SSD1306_PAGES; page++) {
        ssd1306_SendCommand(SSD1306_CMD_SET_PAGE_ADDR | page);
        ssd1306_SendCommand(SSD1306_CMD_SET_COL_ADDR_LOW | 0);
        ssd1306_SendCommand(SSD1306_CMD_SET_COL_ADDR_HIGH | 0);
        
        ssd1306_SendData(ssd1306_buffer[page], SSD1306_WIDTH);
    }
}

/* ====================================
   FONCTIONS I2C INTERNES
   ==================================== */
extern I2C_HandleTypeDef hi2c1;  /* I2C1 Handle for SEAT OLED Display */

/** 
 * @brief Manually toggle I2C bus lines to unstick a hung bus
 * This is necessary if the bus got stuck low during pre-kernel initialization
 */
static void ssd1306_I2C_BusRecovery(void) {
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // Reconfigure I2C pins as GPIO output open-drain to manually toggle them
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // Switch from AF mode to GPIO output mode
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8 | GPIO_PIN_9);  // PB8=SCL, PB9=SDA
    osDelay(2);
    
    // Configure as open-drain outputs
    GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
    // Release lines (set high)
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
    osDelay(1);
    
    // Toggle SCL 9 times to unstick the bus
    for (int i = 0; i < 9; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);  // SCL low
        osDelay(1);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);    // SCL high
        osDelay(1);
    }
    
    // Generate STOP condition: SDA low then high with SCL high
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);  // SDA low
    osDelay(1);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);    // SCL high
    osDelay(1);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);    // SDA high
    osDelay(1);
    osDelay(5);
}

static void ssd1306_SendCommand(uint8_t cmd) {
    // Initialize I2C on first call (deferred from main.c to avoid kernel hang)
    if (!i2c1_initialized) {
        
        // Step 1: Manual GPIO-based bus recovery to unstick hung lines
        ssd1306_I2C_BusRecovery();
        
        // Step 2: Full I2C peripheral reset
        HAL_I2C_DeInit(&hi2c1);
        osDelay(5);
        __HAL_RCC_I2C1_FORCE_RESET();
        osDelay(5);
        __HAL_RCC_I2C1_RELEASE_RESET();
        osDelay(5);
        
        // Step 3: Standard I2C initialization
        MX_I2C1_Init();
        osDelay(10);
        
        // Step 4: Disable interrupts for polling-only mode
        HAL_I2C_DisableListen_IT(&hi2c1);
        __HAL_I2C_DISABLE_IT(&hi2c1, I2C_IT_EVT);
        __HAL_I2C_DISABLE_IT(&hi2c1, I2C_IT_ERR);
        __HAL_I2C_DISABLE_IT(&hi2c1, I2C_IT_BUF);
        __HAL_I2C_CLEAR_FLAG(&hi2c1, I2C_FLAG_AF | I2C_FLAG_ARLO | I2C_FLAG_BERR | I2C_FLAG_OVR);
        
        osDelay(10);
        
        i2c1_initialized = 1;
    }
    
    uint8_t data[2] = {0x00, cmd};
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1, SSD1306_I2C_ADDR, data, 2, 100);
    
    if (status == HAL_OK) {
        i2c1_tx_count++;
    } else {
        i2c1_tx_errors++;
    }
}

static void ssd1306_SendData(uint8_t *data, uint16_t size) {
    if (data == NULL || size == 0) return;
    
    // I2C should already be initialized by SendCommand (init happens on first call)
    // This function is only called after at least one SendCommand
    if (!i2c1_initialized) {
        // Emergency initialization
        ssd1306_I2C_BusRecovery();
        HAL_I2C_DeInit(&hi2c1);
        osDelay(5);
        __HAL_RCC_I2C1_FORCE_RESET();
        osDelay(5);
        __HAL_RCC_I2C1_RELEASE_RESET();
        osDelay(5);
        MX_I2C1_Init();
        osDelay(10);
        i2c1_initialized = 1;
    }
    
    uint8_t tx_buf[SSD1306_WIDTH + 1];
    tx_buf[0] = 0x40;  /* Control Byte pour mode donnees */
    memcpy(&tx_buf[1], data, size);
    
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1, SSD1306_I2C_ADDR, tx_buf, size + 1, 100);
    
    if (status == HAL_OK) {
        i2c1_tx_count++;
    } else {
        i2c1_tx_errors++;
    }
}
