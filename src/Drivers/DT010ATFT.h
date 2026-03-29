#ifndef DT010ATFT_H
#define DT010ATFT_H

#include <stdint.h>

// ---- Display Parameters ----
#define DT010ATFT_WIDTH     240
#define DT010ATFT_HEIGHT    240
#define DT010ATFT_BPP       16  // 16-bit color (RGB565)

// ---- Color Definitions (RGB565) ----
#define DT010ATFT_COLOR_BLACK       0x0000
#define DT010ATFT_COLOR_WHITE       0xFFFF
#define DT010ATFT_COLOR_RED         0xF800
#define DT010ATFT_COLOR_GREEN       0x07E0
#define DT010ATFT_COLOR_BLUE        0x001F
#define DT010ATFT_COLOR_CYAN        0x07FF
#define DT010ATFT_COLOR_MAGENTA     0xF81F
#define DT010ATFT_COLOR_YELLOW      0xFFE0

// ---- ST7789V Command Codes (typical for this display) ----
#define DT010ATFT_CMD_NOP           0x00
#define DT010ATFT_CMD_SWRESET       0x01
#define DT010ATFT_CMD_RDDID         0x04
#define DT010ATFT_CMD_RDDST         0x09
#define DT010ATFT_CMD_SLPIN         0x10
#define DT010ATFT_CMD_SLPOUT        0x11
#define DT010ATFT_CMD_PTLON         0x12
#define DT010ATFT_CMD_NORON         0x13
#define DT010ATFT_CMD_INVOFF        0x20
#define DT010ATFT_CMD_INVON         0x21
#define DT010ATFT_CMD_DISPOFF       0x28
#define DT010ATFT_CMD_DISPON        0x29
#define DT010ATFT_CMD_CASET         0x2A  // Column address set
#define DT010ATFT_CMD_RASET         0x2B  // Row address set
#define DT010ATFT_CMD_RAMWR         0x2C  // RAM write
#define DT010ATFT_CMD_RAMRD         0x2E
#define DT010ATFT_CMD_PTLAR         0x30
#define DT010ATFT_CMD_MADCTL        0x36  // Memory data access control
#define DT010ATFT_CMD_COLMOD        0x3A  // Interface pixel format
#define DT010ATFT_CMD_WRDISBV       0x51
#define DT010ATFT_CMD_FRMCTR1       0xB1  // Frame rate control
#define DT010ATFT_CMD_PWCTR1        0xC0  // Power control 1
#define DT010ATFT_CMD_PWCTR2        0xC1  // Power control 2
#define DT010ATFT_CMD_PWCTR3        0xC2  // Power control 3
#define DT010ATFT_CMD_PWCTR4        0xC3  // Power control 4
#define DT010ATFT_CMD_PWCTR5        0xC4  // Power control 5
#define DT010ATFT_CMD_VMCTR1        0xC5  // VCOM control 1
#define DT010ATFT_CMD_GAMCTRP       0xE0  // Gamma correction positive
#define DT010ATFT_CMD_GAMCTRN       0xE1  // Gamma correction negative

// ---- MADCTL Flags ----
#define DT010ATFT_MADCTL_MY         0x80
#define DT010ATFT_MADCTL_MX         0x40
#define DT010ATFT_MADCTL_MV         0x20
#define DT010ATFT_MADCTL_ML         0x10
#define DT010ATFT_MADCTL_BGR        0x08
#define DT010ATFT_MADCTL_MH         0x04

// ---- Font Parameters ----
#define DT010ATFT_FONT_WIDTH        5   // Character width in pixels
#define DT010ATFT_FONT_HEIGHT       7   // Character height in pixels

// ---- Text and Graphics Types ----
typedef struct {
    uint16_t fg_color;  // Foreground (text) color
    uint16_t bg_color;  // Background color
} dt010atft_text_color_t;

// ---- Function Prototypes ----

/**
 * Initialize the display (SPI communication and display setup)
 * @return 0 on success, negative error code on failure
 */
int InitDisplay(void);

/**
 * Send a command to the display
 * @param cmd Command byte
 * @return 0 on success, negative error code on failure
 */
int dt010atft_send_cmd(uint8_t cmd);

/**
 * Send command with data bytes
 * @param cmd Command byte
 * @param data Pointer to data bytes
 * @param len Number of data bytes
 * @return 0 on success, negative error code on failure
 */
int dt010atft_send_cmd_data(uint8_t cmd, const uint8_t *data, unsigned char len);

/**
 * Set the column address range
 * @param start_col Starting column (0-239)
 * @param end_col Ending column (0-239)
 * @return 0 on success, negative error code on failure
 */
int dt010atft_set_col_addr(uint16_t start_col, uint16_t end_col);

/**
 * Set the row address range
 * @param start_row Starting row (0-239)
 * @param end_row Ending row (0-239)
 * @return 0 on success, negative error code on failure
 */
int dt010atft_set_row_addr(uint16_t start_row, uint16_t end_row);

/**
 * Write pixel data to the display at the current address window
 * @param pixels Pointer to pixel data (RGB565, 16-bit per pixel)
 * @param count Number of pixels to write
 * @return 0 on success, negative error code on failure
 */
int dt010atft_write_pixels(const uint16_t *pixels, unsigned int count);

/**
 * Fill the entire display with a single color
 * @param color RGB565 color value
 * @return 0 on success, negative error code on failure
 */
int dt010atft_fill_screen(uint16_t color);

/**
 * Fill a rectangular region with a single color
 * @param x Starting x coordinate
 * @param y Starting y coordinate
 * @param width Width of rectangle
 * @param height Height of rectangle
 * @param color RGB565 color value
 * @return 0 on success, negative error code on failure
 */
int dt010atft_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);

/**
 * Enable or disable display inversion
 * @param invert 1 to invert, 0 for normal
 * @return 0 on success, negative error code on failure
 */
int dt010atft_set_invert(uint8_t invert);

/**
 * Turn display on or off
 * @param on 1 to turn on, 0 to turn off
 * @return 0 on success, negative error code on failure
 */
int dt010atft_set_display_on(uint8_t on);

// ---- Backlight PWM Control Functions ----

/**
 * Initialize backlight PWM control
 * Must be called before using other backlight functions
 * @return 0 on success, negative error code on failure
 */
int dt010atft_backlight_init(void);

/**
 * Set backlight brightness using PWM
 * @param brightness Brightness level 0-100 (0=off, 100=full brightness)
 * @return 0 on success, negative error code on failure
 */
int dt010atft_set_backlight(uint8_t brightness);

/**
 * Get current backlight brightness
 * @return Current brightness 0-100, negative on error
 */
int dt010atft_get_backlight(void);

// ---- Text Rendering Functions ----

/**
 * Set text foreground and background colors
 * @param fg_color RGB565 foreground (text) color
 * @param bg_color RGB565 background color
 */
void dt010atft_set_text_color(uint16_t fg_color, uint16_t bg_color);

/**
 * Draw a single character at specified position
 * @param x Starting x coordinate
 * @param y Starting y coordinate
 * @param character ASCII character to draw
 * @return 0 on success, negative error code on failure
 */
int dt010atft_write_char(uint16_t x, uint16_t y, char character);

/**
 * Write a text string at specified position
 * @param x Starting x coordinate
 * @param y Starting y coordinate
 * @param text Null-terminated string to write
 * @return 0 on success, negative error code on failure
 */
int dt010atft_write_text(uint16_t x, uint16_t y, const char *text);

// ---- Sprite/Bitmap Functions ----

/**
 * Draw a sprite/bitmap at specified position
 * Sprite data should be in RGB565 format (16-bit per pixel)
 * @param x Starting x coordinate (0-239)
 * @param y Starting y coordinate (0-239)
 * @param width Width of sprite in pixels
 * @param height Height of sprite in pixels
 * @param sprite_data Pointer to sprite pixel data (RGB565)
 * @return 0 on success, negative error code on failure
 */
int dt010atft_draw_sprite(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *sprite_data);

/**
 * Draw a sprite with transparent color (color key)
 * Pixels matching the transparent_color will not be drawn
 * @param x Starting x coordinate (0-239)
 * @param y Starting y coordinate (0-239)
 * @param width Width of sprite in pixels
 * @param height Height of sprite in pixels
 * @param sprite_data Pointer to sprite pixel data (RGB565)
 * @param transparent_color Color to skip drawing (transparency)
 * @return 0 on success, negative error code on failure
 */
int dt010atft_draw_sprite_transparent(uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
                                       const uint16_t *sprite_data, uint16_t transparent_color);

// ---- Battery Icon Functions ----

/**
 * Draw a small battery icon with dynamic fill
 * @param x Starting x coordinate (0-239)
 * @param y Starting y coordinate (0-239)
 * @param width Width of battery icon in pixels
 * @param height Height of battery icon in pixels
 * @param capacity Battery capacity 0-100%
 * @param outline_color Color for the battery outline
 * @param fill_color Color for the battery fill
 * @return 0 on success, negative error code on failure
 */
int dt010atft_draw_battery_icon(uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
                                 uint8_t capacity, uint16_t outline_color, uint16_t fill_color);

/**
 * Draw a full-screen battery icon with dynamic fill
 * Battery is centered on screen with large display
 * @param capacity Battery capacity 0-100%
 * @param outline_color Color for the battery outline
 * @param fill_color Color for the battery fill
 * @param bg_color Color for the background
 * @return 0 on success, negative error code on failure
 */
int dt010atft_draw_battery_fullscreen(uint8_t capacity, uint16_t outline_color, uint16_t fill_color, uint16_t bg_color);

#endif // DT010ATFT_H
