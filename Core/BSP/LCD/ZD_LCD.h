#ifndef __ZD_LCD_H_
#define __ZD_LCD_H_

#include "main.h"


#define LCD_FSMC_NEX         4
#define LCD_FSMC_AX          6

#define LCD_FSMC_BCRX        FSMC_Bank1->BTCR[(LCD_FSMC_NEX - 1) * 2]
#define LCD_FSMC_BTRX        FSMC_Bank1->BTCR[(LCD_FSMC_NEX - 1) * 2 + 1]
#define LCD_FSMC_BWTRX       FSMC_Bank1E->BWTR[(LCD_FSMC_NEX - 1) * 2]


/******************************************************************************************/


typedef struct
{
    uint16_t width;
    uint16_t height;
    uint16_t id;        /* LCD ID */
    uint8_t dir;
    uint16_t wramcmd;
    uint16_t setxcmd;
    uint16_t setycmd;
} _lcd_dev;

#define LCD_BL_GPIO_Port     GPIOB
#define LCD_BL_Pin           GPIO_PIN_15
#define LCD_BL_CLK_Enable    do{ __HAL_RCC_GPIOB_CLK_ENABLE();}while(0)


#define LCD_BL(x)   do{ x ? \
                      HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET) : \
                      HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_RESET); \
                     }while(0)


typedef struct
{
    volatile uint16_t LCD_CMD;
    volatile uint16_t LCD_DATA;
} LCD_TypeDef;


#define LCD_BASE        (uint32_t)((0x60000000 + (0x4000000 * (LCD_FSMC_NEX - 1))) | (((1 << LCD_FSMC_AX) * 2) -2))
#define LCD             ((LCD_TypeDef *) LCD_BASE)


/******************************************************************************************/


#define L2R_U2D         0
#define L2R_D2U         1
#define R2L_U2D         2
#define R2L_D2U         3

#define U2D_L2R         4
#define U2D_R2L         5
#define D2U_L2R         6
#define D2U_R2L         7

#define SCREEN_SCAN_DIR    L2R_U2D


#define WHITE           0xFFFF
#define BLACK           0x0000
#define RED             0xF800
#define GREEN           0x07E0
#define BLUE            0x001F
#define MAGENTA         0xF81F
#define YELLOW          0xFFE0
#define CYAN            0x07FF


#define BROWN           0xBC40
#define BRRED           0xFC07
#define GRAY            0x8430
#define DARKBLUE        0x01CF
#define LIGHTBLUE       0x7D7C
#define GRAYBLUE        0x5458
#define LIGHTGREEN      0x841F
#define LGRAY           0xC618
#define LGRAYBLUE       0xA651
#define LBBLUE          0x2B12


/******************************************************************************************/


#define HOR_RESOLUSION     320
#define VER_RESOLUSION     480
#define SCREEN_DIR         1


/******************************************************************************************/


extern _lcd_dev lcd_dev;

extern uint32_t  g_point_color;
extern uint32_t  g_back_color;


/******************************************************************************************/

void lcd_init(void);
void lcd_write_ram_prepare(void);


void lcd_set_cursor(uint16_t x, uint16_t y);
void lcd_scan_dir(uint8_t dir);
uint32_t lcd_read_point(uint16_t x, uint16_t y);
void lcd_draw_point(uint16_t x, uint16_t y, uint32_t color);

void lcd_clear(uint16_t color);
void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color);
void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);

#endif
