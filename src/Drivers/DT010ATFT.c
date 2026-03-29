#include "../Drivers/DT010ATFT.h"
#include "../BSP/SPI.h"
#include "../BSP/IO.h"
#include "../BSP/PWM.h"
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>

// ---- PWM Backlight Configuration ----
// PWM backlight control is now handled by BSP PWM module
// Backlight uses PWM_CHANNEL_BACKLIGHT

// ---- Static Helper Functions ----

/**
 * Send a command byte with DC (Data/Command) pin control via IO module
 */
static int dt010atft_write_cmd_internal(uint8_t cmd)
{
    // DC pin LOW for command mode
    WriteDisplayDC(0);
    // CS LOW to select display
    WriteDisplayCS(0);
    int ret = myspi_write(&cmd, 1);
    // CS HIGH to deselect display
    WriteDisplayCS(1);
    return ret;
}

static int dt010atft_write_data_internal(const uint8_t *data, unsigned char len)
{
    // DC pin HIGH for data mode
    WriteDisplayDC(1);
    // CS LOW to select display
    WriteDisplayCS(0);
    int ret = myspi_write(data, len);
    // CS HIGH to deselect display
    WriteDisplayCS(1);
    return ret;
}

// ---- Font Data (5x7 ASCII Font Bitmap) ----
// Each character is 5 bits wide, stored in columns (top to bottom)
// Characters 32-126 are printable ASCII
static const uint8_t dt010atft_font_5x7[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, // 32: space
    0x3E, 0x5B, 0x4F, 0x5B, 0x3E, // 33: !
    0x3E, 0x41, 0x41, 0x41, 0x3E, // 34: "
    0x1F, 0x14, 0x04, 0x14, 0x1F, // 35: #
    0x44, 0x2A, 0xFF, 0x2A, 0x44, // 36: $
    0x43, 0x25, 0x15, 0x53, 0x61, // 37: %
    0x38, 0x54, 0x54, 0x58, 0x00, // 38: &
    0x00, 0x00, 0x04, 0x02, 0x04, // 39: '
    0x3C, 0x42, 0x81, 0x42, 0x3C, // 40: (
    0x3C, 0x42, 0x81, 0x42, 0x3C, // 41: )
    0x02, 0x05, 0x05, 0x05, 0x02, // 42: *
    0x00, 0x04, 0x0E, 0x04, 0x00, // 43: +
    0x00, 0x00, 0x00, 0x00, 0x00, // 44: ,
    0x00, 0x04, 0x04, 0x04, 0x00, // 45: -
    0x00, 0x00, 0x00, 0x00, 0x00, // 46: .
    0x20, 0x10, 0x08, 0x04, 0x02, // 47: /
    0x3E, 0x51, 0x49, 0x45, 0x3E, // 48: 0
    0x00, 0x42, 0x7F, 0x40, 0x00, // 49: 1
    0x72, 0x49, 0x49, 0x49, 0x46, // 50: 2
    0x21, 0x41, 0x49, 0x4D, 0x33, // 51: 3
    0x18, 0x14, 0x12, 0x7F, 0x10, // 52: 4
    0x27, 0x45, 0x45, 0x45, 0x39, // 53: 5
    0x3C, 0x4A, 0x49, 0x49, 0x31, // 54: 6
    0x41, 0x21, 0x11, 0x09, 0x07, // 55: 7
    0x36, 0x49, 0x49, 0x49, 0x36, // 56: 8
    0x46, 0x49, 0x49, 0x29, 0x1E, // 57: 9
    0x00, 0x00, 0x14, 0x00, 0x00, // 58: :
    0x00, 0x00, 0x14, 0x00, 0x00, // 59: ;
    0x08, 0x14, 0x22, 0x41, 0x00, // 60: <
    0x14, 0x14, 0x14, 0x14, 0x14, // 61: =
    0x00, 0x41, 0x22, 0x14, 0x08, // 62: >
    0x02, 0x01, 0x59, 0x09, 0x06, // 63: ?
    0x3E, 0x41, 0x5D, 0x55, 0x1E, // 64: @
    0x7E, 0x11, 0x11, 0x11, 0x7E, // 65: A
    0x7F, 0x49, 0x49, 0x49, 0x36, // 66: B
    0x3E, 0x41, 0x41, 0x41, 0x22, // 67: C
    0x7F, 0x41, 0x41, 0x41, 0x3E, // 68: D
    0x7F, 0x49, 0x49, 0x49, 0x41, // 69: E
    0x7F, 0x09, 0x09, 0x09, 0x01, // 70: F
    0x3E, 0x41, 0x49, 0x49, 0x7A, // 71: G
    0x7F, 0x08, 0x08, 0x08, 0x7F, // 72: H
    0x00, 0x41, 0x7F, 0x41, 0x00, // 73: I
    0x20, 0x40, 0x41, 0x3F, 0x01, // 74: J
    0x7F, 0x08, 0x14, 0x22, 0x41, // 75: K
    0x7F, 0x40, 0x40, 0x40, 0x40, // 76: L
    0x7F, 0x02, 0x0C, 0x02, 0x7F, // 77: M
    0x7F, 0x04, 0x08, 0x10, 0x7F, // 78: N
    0x3E, 0x41, 0x41, 0x41, 0x3E, // 79: O
    0x7F, 0x09, 0x09, 0x09, 0x06, // 80: P
    0x3E, 0x41, 0x51, 0x21, 0x5E, // 81: Q
    0x7F, 0x09, 0x19, 0x29, 0x46, // 82: R
    0x26, 0x49, 0x49, 0x49, 0x32, // 83: S
    0x01, 0x01, 0x7F, 0x01, 0x01, // 84: T
    0x3F, 0x40, 0x40, 0x40, 0x3F, // 85: U
    0x1F, 0x20, 0x40, 0x20, 0x1F, // 86: V
    0x3F, 0x40, 0x38, 0x40, 0x3F, // 87: W
    0x63, 0x14, 0x08, 0x14, 0x63, // 88: X
    0x07, 0x08, 0x70, 0x08, 0x07, // 89: Y
    0x61, 0x51, 0x49, 0x45, 0x43, // 90: Z
    0x3C, 0x42, 0x81, 0x42, 0x3C, // 91: [
    0x02, 0x04, 0x08, 0x10, 0x20, /* 92: backslash */
    0x3C, 0x42, 0x81, 0x42, 0x3C, // 93: ]
    0x02, 0x01, 0x02, 0x04, 0x02, // 94: ^
    0x40, 0x40, 0x40, 0x40, 0x40, // 95: _
    0x00, 0x01, 0x02, 0x04, 0x00, // 96: `
    0x20, 0x54, 0x54, 0x54, 0x78, // 97: a
    0x7F, 0x48, 0x44, 0x44, 0x38, // 98: b
    0x38, 0x44, 0x44, 0x44, 0x20, // 99: c
    0x38, 0x44, 0x44, 0x48, 0x7F, // 100: d
    0x38, 0x54, 0x54, 0x54, 0x18, // 101: e
    0x08, 0x7E, 0x09, 0x01, 0x02, // 102: f
    0x18, 0xA4, 0xA4, 0x9C, 0x78, // 103: g
    0x7F, 0x08, 0x04, 0x04, 0x78, // 104: h
    0x00, 0x44, 0x7D, 0x40, 0x00, // 105: i
    0x20, 0x40, 0x44, 0x3D, 0x00, // 106: j
    0x7F, 0x10, 0x28, 0x44, 0x00, // 107: k
    0x00, 0x41, 0x7F, 0x40, 0x00, // 108: l
    0x7C, 0x04, 0x18, 0x04, 0x78, // 109: m
    0x7C, 0x08, 0x04, 0x04, 0x78, // 110: n
    0x38, 0x44, 0x44, 0x44, 0x38, // 111: o
    0xFC, 0x24, 0x24, 0x24, 0x18, // 112: p
    0x18, 0x24, 0x24, 0x20, 0xFC, // 113: q
    0x7C, 0x08, 0x04, 0x04, 0x08, // 114: r
    0x48, 0x54, 0x54, 0x54, 0x20, // 115: s
    0x04, 0x3F, 0x44, 0x40, 0x20, // 116: t
    0x3C, 0x40, 0x40, 0x20, 0x7C, // 117: u
    0x1C, 0x20, 0x40, 0x20, 0x1C, // 118: v
    0x3C, 0x40, 0x30, 0x40, 0x3C, // 119: w
    0x44, 0x28, 0x10, 0x28, 0x44, // 120: x
    0x1C, 0xA0, 0xA0, 0x90, 0x0C, // 121: y
    0x44, 0x64, 0x54, 0x4C, 0x44, // 122: z
    0x00, 0x08, 0x36, 0x41, 0x00, // 123: {
    0x00, 0x00, 0x7F, 0x00, 0x00, // 124: |
    0x00, 0x41, 0x36, 0x08, 0x00, // 125: }
    0x02, 0x01, 0x02, 0x04, 0x02, // 126: ~
};

// ---- Text Color State ----
static dt010atft_text_color_t text_color = {
    .fg_color = DT010ATFT_COLOR_WHITE,
    .bg_color = DT010ATFT_COLOR_BLACK
};

// ---- Public API Functions ----

int InitDisplay(void)
{
    int ret;
    uint8_t data[15];
    
    // Initialize underlying SPI peripheral
    ret = InitSPI();
    if (ret) {
        printf("Failed to initialize SPI: %d\n", ret);
        return ret;
    }
    
    printf("DT010ATFT: SPI initialized\n");
    
    // Perform display hardware reset (optional, can be GPIO-controlled)
    // Usually: pull reset low for ~100ms, then high
    // This assumes reset pin is managed separately
    k_msleep(100);
    
    // Software reset
    ret = dt010atft_send_cmd(DT010ATFT_CMD_SWRESET);
    if (ret) return ret;
    k_msleep(150);  // Wait for reset to complete
    
    // Exit sleep mode
    ret = dt010atft_send_cmd(DT010ATFT_CMD_SLPOUT);
    if (ret) return ret;
    k_msleep(100);
    
    // Set pixel format to 16-bit color (RGB565)
    data[0] = 0x55;  // 16-bit/pixel
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_COLMOD, data, 1);
    if (ret) return ret;
    
    // Set memory data access control (orientation)
    // MY=0, MX=0, MV=0, ML=0, BGR=0, MH=0 (normal orientation, RGB order)
    data[0] = 0x00;
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_MADCTL, data, 1);
    if (ret) return ret;
    
    // Set frame rate control (mode 1, typically 60 FPS)
    data[0] = 0x0F;  // RTNA (front porch line number)
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_FRMCTR1, data, 1);
    if (ret) return ret;
    
    // Power control settings (typical values for ST7789V)
    data[0] = 0xA8;  // GVDD = 4.3V
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_PWCTR1, data, 1);
    if (ret) return ret;
    
    data[0] = 0xA7;  // AVDD = 6.8V, GVDD = 4.3V, mode 2
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_PWCTR2, data, 1);
    if (ret) return ret;
    
    // VCOM control
    data[0] = 0x38;  // VCOM = 0.9V
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_VMCTR1, data, 1);
    if (ret) return ret;
    
    // Positive gamma correction (14 bytes)
    data[0]  = 0xD0;
    data[1]  = 0x06;
    data[2]  = 0x0D;
    data[3]  = 0x0D;
    data[4]  = 0x06;
    data[5]  = 0x07;
    data[6]  = 0x2D;
    data[7]  = 0x44;
    data[8]  = 0x41;
    data[9]  = 0x08;
    data[10] = 0x0E;
    data[11] = 0x04;
    data[12] = 0x02;
    data[13] = 0x01;
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_GAMCTRP, data, 14);
    if (ret) return ret;
    
    // Negative gamma correction (14 bytes)
    data[0]  = 0xD0;
    data[1]  = 0x07;
    data[2]  = 0x0E;
    data[3]  = 0x0E;
    data[4]  = 0x07;
    data[5]  = 0x07;
    data[6]  = 0x2D;
    data[7]  = 0x43;
    data[8]  = 0x40;
    data[9]  = 0x08;
    data[10] = 0x0E;
    data[11] = 0x04;
    data[12] = 0x02;
    data[13] = 0x01;
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_GAMCTRN, data, 14);
    if (ret) return ret;
    
    // Normal display mode
    ret = dt010atft_send_cmd(DT010ATFT_CMD_NORON);
    if (ret) return ret;
    
    // Invert display colors (so black=0x0000 appears black, white=0xFFFF appears white)
    ret = dt010atft_send_cmd(DT010ATFT_CMD_INVON);
    if (ret) return ret;
    
    // Set display orientation to horizontal (90-degree rotation)
    // MADCTL = MV|MX (0x20|0x40 = 0x60) for 90-degree clockwise rotation
    uint8_t madctl_data = DT010ATFT_MADCTL_MV | DT010ATFT_MADCTL_MX;
    ret = dt010atft_send_cmd_data(DT010ATFT_CMD_MADCTL, &madctl_data, 1);
    if (ret) return ret;
    
    // Turn display on
    ret = dt010atft_send_cmd(DT010ATFT_CMD_DISPON);
    if (ret) return ret;
    k_msleep(100);
    
    // Initialize PWM backlight control via BSP
    ret = InitPWM();
    if (ret) {
        printf("DT010ATFT: PWM initialization failed\n");
        return ret;
    }
    
    printf("DT010ATFT: Initialized successfully\n");
    return 0;
}

int dt010atft_send_cmd(uint8_t cmd)
{
    return dt010atft_write_cmd_internal(cmd);
}

int dt010atft_send_cmd_data(uint8_t cmd, const uint8_t *data, unsigned char len)
{
    int ret;
    
    ret = dt010atft_write_cmd_internal(cmd);
    if (ret) return ret;
    
    if (len > 0) {
        ret = dt010atft_write_data_internal(data, len);
        if (ret) return ret;
    }
    
    return 0;
}

int dt010atft_set_col_addr(uint16_t start_col, uint16_t end_col)
{
    uint8_t data[4];
    
    data[0] = (start_col >> 8) & 0xFF;
    data[1] = start_col & 0xFF;
    data[2] = (end_col >> 8) & 0xFF;
    data[3] = end_col & 0xFF;
    
    return dt010atft_send_cmd_data(DT010ATFT_CMD_CASET, data, 4);
}

int dt010atft_set_row_addr(uint16_t start_row, uint16_t end_row)
{
    uint8_t data[4];
    
    data[0] = (start_row >> 8) & 0xFF;
    data[1] = start_row & 0xFF;
    data[2] = (end_row >> 8) & 0xFF;
    data[3] = end_row & 0xFF;
    
    return dt010atft_send_cmd_data(DT010ATFT_CMD_RASET, data, 4);
}

int dt010atft_write_pixels(const uint16_t *pixels, unsigned int count)
{
    int ret;
    
    // Send RAM write command with DC LOW (command)
    WriteDisplayDC(0);
    WriteDisplayCS(0);
    uint8_t ramwr_cmd = DT010ATFT_CMD_RAMWR;
    ret = myspi_write(&ramwr_cmd, 1);
    if (ret) {
        WriteDisplayCS(1);
        return ret;
    }
    
    // Switch to data mode (DC HIGH) and send pixel data while CS stays LOW
    WriteDisplayDC(1);
    ret = myspi_write((const uint8_t *)pixels, count * 2);
    WriteDisplayCS(1);  // Release CS after all pixels sent
    
    return ret;
}

int dt010atft_fill_screen(uint16_t color)
{
    return dt010atft_fill_rect(0, 0, DT010ATFT_WIDTH, DT010ATFT_HEIGHT, color);
}

int dt010atft_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    int ret;
    uint16_t x_end = x + width - 1;
    uint16_t y_end = y + height - 1;
    
    printf("[DT010] Fill rect at (%d,%d) size %dx%d with color 0x%04x\n", x, y, width, height, color);
    
    // Clamp to display boundaries
    if (x_end >= DT010ATFT_WIDTH) x_end = DT010ATFT_WIDTH - 1;
    if (y_end >= DT010ATFT_HEIGHT) y_end = DT010ATFT_HEIGHT - 1;
    
    // Set column and row addresses
    ret = dt010atft_set_col_addr(x, x_end);
    if (ret) return ret;
    
    ret = dt010atft_set_row_addr(y, y_end);
    if (ret) return ret;
    
    // Fill with color
    unsigned int pixel_count = width * height;
    uint8_t col_bytes[2];
    col_bytes[0] = (color >> 8) & 0xFF;
    col_bytes[1] = color & 0xFF;
    
    printf("[DT010] Filling %u pixels with bytes [0x%02x 0x%02x]\n", pixel_count, col_bytes[0], col_bytes[1]);
    
    // Send RAM write command
    ret = dt010atft_send_cmd(DT010ATFT_CMD_RAMWR);
    if (ret) return ret;
    
    // Set DC HIGH for data mode
    WriteDisplayDC(1);
    // Set CS LOW to select display
    WriteDisplayCS(0);
    
    // Send color data for all pixels in one batch
    for (unsigned int i = 0; i < pixel_count; i++) {
        ret = myspi_write(col_bytes, 2);
        if (ret) {
            WriteDisplayCS(1);  // Deselect on error
            return ret;
        }
    }
    
    // Set CS HIGH to deselect display
    WriteDisplayCS(1);
    
    printf("[DT010] Fill complete\n");
    return 0;
}

int dt010atft_set_invert(uint8_t invert)
{
    if (invert) {
        return dt010atft_send_cmd(DT010ATFT_CMD_INVON);
    } else {
        return dt010atft_send_cmd(DT010ATFT_CMD_INVOFF);
    }
}

int dt010atft_set_display_on(uint8_t on)
{
    if (on) {
        return dt010atft_send_cmd(DT010ATFT_CMD_DISPON);
    } else {
        return dt010atft_send_cmd(DT010ATFT_CMD_DISPOFF);
    }
}

// ---- Backlight PWM Control Functions ----

int dt010atft_backlight_init(void)
{
    // PWM initialization is now handled by InitPWM() in InitDisplay()
    // This function is deprecated but kept for backwards compatibility
    return 0;
}

int dt010atft_set_backlight(uint8_t brightness)
{
    // Delegate to BSP PWM module
    return SetBacklightBrightness(brightness);
}

int dt010atft_get_backlight(void)
{
    // Delegate to BSP PWM module
    return GetPWMBrightness(PWM_CHANNEL_BACKLIGHT);
}

// ---- Text Rendering Functions ----

void dt010atft_set_text_color(uint16_t fg_color, uint16_t bg_color)
{
    text_color.fg_color = fg_color;
    text_color.bg_color = bg_color;
}

int dt010atft_write_char(uint16_t x, uint16_t y, char character)
{
    int ret;
    
    // Check if character is in valid range (32-126: printable ASCII)
    if (character < 32 || character > 126) {
        return -1;  // Invalid character
    }
    
    // Get font data offset for this character
    unsigned int char_index = character - 32;
    const uint8_t *char_data = &dt010atft_font_5x7[char_index * 5];
    
    // Check bounds
    if (x + DT010ATFT_FONT_WIDTH > DT010ATFT_WIDTH ||
        y + DT010ATFT_FONT_HEIGHT > DT010ATFT_HEIGHT) {
        return -2;  // Character out of bounds
    }
    
    // Set address window for character
    ret = dt010atft_set_col_addr(x, x + DT010ATFT_FONT_WIDTH - 1);
    if (ret) return ret;
    
    ret = dt010atft_set_row_addr(y, y + DT010ATFT_FONT_HEIGHT - 1);
    if (ret) return ret;
    
    // Send RAM write command
    ret = dt010atft_send_cmd(DT010ATFT_CMD_RAMWR);
    if (ret) return ret;
    
    // Write character bitmap
    // Font is stored column-major (5 bytes = 5 columns, each byte is 7 pixels tall)
    // But display fills in row-major order, so we need to reorder
    uint16_t pixel_buffer[DT010ATFT_FONT_WIDTH * DT010ATFT_FONT_HEIGHT];
    
    // Fill buffer in row-major order (left-to-right, top-to-bottom)
    for (int row = 0; row < DT010ATFT_FONT_HEIGHT; row++) {
        for (int col = 0; col < DT010ATFT_FONT_WIDTH; col++) {
            uint8_t col_data = char_data[col];
            int buffer_idx = row * DT010ATFT_FONT_WIDTH + col;
            
            if (col_data & (1 << row)) {
                pixel_buffer[buffer_idx] = text_color.fg_color;
            } else {
                pixel_buffer[buffer_idx] = text_color.bg_color;
            }
        }
    }
    

    
    // Write pixel data
    return dt010atft_write_pixels(pixel_buffer, DT010ATFT_FONT_WIDTH * DT010ATFT_FONT_HEIGHT);
}

int dt010atft_write_text(uint16_t x, uint16_t y, const char *text)
{
    int ret;
    uint16_t current_x = x;
    
    if (!text) {
        return -1;  // Null pointer
    }
    
    // Write each character in the string
    while (*text) {
        ret = dt010atft_write_char(current_x, y, *text);
        if (ret) {
            return ret;  // Stop on error
        }
        
        current_x += DT010ATFT_FONT_WIDTH + 1;  // Add 1 pixel spacing between characters
        
        // Check if we've reached the end of the line
        if (current_x + DT010ATFT_FONT_WIDTH > DT010ATFT_WIDTH) {
            break;  // Stop if next character won't fit
        }
        
        text++;
    }
    return 0;
}

// ---- Sprite/Bitmap Functions ----

int dt010atft_draw_sprite(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *sprite_data)
{
    int ret;
    
    // Check bounds
    if (x + width > DT010ATFT_WIDTH || y + height > DT010ATFT_HEIGHT) {
        return -1;  // Sprite out of bounds
    }
    
    if (!sprite_data) {
        return -2;  // Null sprite data
    }
    
    // Set address window for sprite
    ret = dt010atft_set_col_addr(x, x + width - 1);
    if (ret) return ret;
    
    ret = dt010atft_set_row_addr(y, y + height - 1);
    if (ret) return ret;
    
    // Send RAM write command
    ret = dt010atft_send_cmd(DT010ATFT_CMD_RAMWR);
    if (ret) return ret;
    
    // Write sprite data
    return dt010atft_write_pixels(sprite_data, width * height);
}

int dt010atft_draw_sprite_transparent(uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
                                       const uint16_t *sprite_data, uint16_t transparent_color)
{
    int ret;
    
    // Check bounds
    if (x + width > DT010ATFT_WIDTH || y + height > DT010ATFT_HEIGHT) {
        return -1;  // Sprite out of bounds
    }
    
    if (!sprite_data) {
        return -2;  // Null sprite data
    }
    
    // Read background for transparent pixels, then blend with sprite
    // This is a pixel-by-pixel operation which is slower but handles transparency
    
    uint16_t pixel_buffer[width * height];
    
    // Copy sprite data, preserving transparent areas with background color
    for (unsigned int i = 0; i < (width * height); i++) {
        if (sprite_data[i] != transparent_color) {
            pixel_buffer[i] = sprite_data[i];
        } else {
            // Skip transparent pixels (will not be drawn, background will show through)
            pixel_buffer[i] = 0;
        }
    }
    
    // Set address window for sprite
    ret = dt010atft_set_col_addr(x, x + width - 1);
    if (ret) return ret;
    
    ret = dt010atft_set_row_addr(y, y + height - 1);
    if (ret) return ret;
    
    // Send RAM write command
    ret = dt010atft_send_cmd(DT010ATFT_CMD_RAMWR);
    if (ret) return ret;
    
    // Write sprite data
    WriteDisplayDC(1);  // Ensure DC is HIGH for data
    WriteDisplayCS(0);  // Select display for pixel data
    
    // Write pixels one by one, skipping transparent ones
    for (unsigned int i = 0; i < (width * height); i++) {
        if (sprite_data[i] != transparent_color) {
            uint8_t pixel_bytes[2];
            uint16_t color = sprite_data[i];
            pixel_bytes[0] = (color >> 8) & 0xFF;
            pixel_bytes[1] = color & 0xFF;
            ret = myspi_write(pixel_bytes, 2);
            if (ret) {
                WriteDisplayCS(1);  // Deselect on error
                return ret;
            }
        }
    }
    
    WriteDisplayCS(1);  // Deselect display after all pixels written
    return 0;
}

// ---- Battery Icon Functions ----

int dt010atft_draw_battery_icon(uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
                                 uint8_t capacity, uint16_t outline_color, uint16_t fill_color)
{
    int ret;
    uint16_t fill_height, empty_height;
    uint16_t margin = 2;  // Margin inside battery outline
    
    // Clamp capacity to 0-100
    if (capacity > 100) capacity = 100;
    
    // Check bounds for battery outline+terminal
    if (x + width > DT010ATFT_WIDTH || y + height > DT010ATFT_HEIGHT) {
        return -1;  // Battery out of bounds
    }
    
    // Calculate fill area height (leave space for outline margin)
    uint16_t fill_area_height = height - (2 * margin);
    
    // Calculate how much of the battery should be filled based on capacity
    fill_height = (fill_area_height * capacity) / 100;
    empty_height = fill_area_height - fill_height;
    
    // Draw battery outline (rectangular body)
    // Outline is 1-2 pixels thick
    ret = dt010atft_fill_rect(x, y, width, height, outline_color);
    if (ret) return ret;
    
    // Draw empty (background) interior
    if (empty_height > 0) {
        ret = dt010atft_fill_rect(x + margin, y + margin, width - (2 * margin), empty_height, DT010ATFT_COLOR_BLACK);
        if (ret) return ret;
    }
    
    // Draw filled portion (capacity indicator)
    if (fill_height > 0) {
        ret = dt010atft_fill_rect(x + margin, y + margin + empty_height, width - (2 * margin), fill_height, fill_color);
        if (ret) return ret;
    }
    
    // Draw battery terminal (small nub at top)
    uint16_t terminal_width = width / 3;
    uint16_t terminal_height = height / 8;
    uint16_t terminal_x = x + (width - terminal_width) / 2;
    uint16_t terminal_y = y - terminal_height;
    
    // Only draw terminal if it won't go off-screen
    if (terminal_y >= 0) {
        ret = dt010atft_fill_rect(terminal_x, terminal_y, terminal_width, terminal_height, outline_color);
        if (ret) return ret;
    }
    
    return 0;
}

int dt010atft_draw_battery_fullscreen(uint8_t capacity, uint16_t outline_color, uint16_t fill_color, uint16_t bg_color)
{
    int ret;
    
    // Clear screen with background color
    ret = dt010atft_fill_screen(bg_color);
    if (ret) return ret;
    
    // Battery icon dimensions - large, centered on screen
    // Make it roughly 60% of screen width, 40% of screen height
    uint16_t battery_width = (DT010ATFT_WIDTH * 60) / 100;   // 144 pixels for 240px screen
    uint16_t battery_height = (DT010ATFT_HEIGHT * 40) / 100; // 96 pixels for 240px screen
    
    // Center on screen
    uint16_t battery_x = (DT010ATFT_WIDTH - battery_width) / 2;
    uint16_t battery_y = (DT010ATFT_HEIGHT - battery_height) / 2;
    
    // Draw the battery icon
    ret = dt010atft_draw_battery_icon(battery_x, battery_y, battery_width, battery_height, 
                                       capacity, outline_color, fill_color);
    if (ret) return ret;
    
    return 0;
}
