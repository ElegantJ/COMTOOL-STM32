#include "ZD_LCD.h"

_lcd_dev lcd_dev =
{
    .id = 0x7796 ,
    .dir = SCREEN_DIR,
    #if  SCREEN_DIR
          .width = VER_RESOLUSION,
          .height = HOR_RESOLUSION,
    #else
          .width = HOR_RESOLUSION,
          .height = VER_RESOLUSION,
    #endif
    .wramcmd = 0x2C,
    .setxcmd = 0x2A,
    .setycmd = 0x2B

};


uint32_t g_point_color = 0xF800;
uint32_t g_back_color  = 0xFFFF;

/******************************************************************************************/


void lcd_wr_data(volatile uint16_t data)
{
    data = data;
    LCD->LCD_DATA = data;
}


void lcd_wr_cmd(volatile uint16_t cmd)
{
    cmd = cmd;
    LCD->LCD_CMD = cmd;
}


void lcd_wr_cd(volatile uint16_t cmd,volatile uint16_t data)
{
    LCD->LCD_CMD = cmd;
    LCD->LCD_DATA = data;
}


void lcd_write_ram_prepare(void)
{
    LCD->LCD_CMD = lcd_dev.wramcmd;
}


static void lcd_opt_delay(uint32_t i)
{
    while (i--);
}


static uint16_t lcd_rd_data(void)
{
    volatile uint16_t ram;
    lcd_opt_delay(2);
    ram = LCD->LCD_DATA;
    return ram;
}


void lcd_ex_st7789_reginit(void)
{
    lcd_wr_cmd(0x11);

    HAL_Delay(120);

    lcd_wr_cmd(0x36); /* Memory Data Access Control MY,MX~~ */
    lcd_wr_data(0x48);

    lcd_wr_cmd(0x3A);
    lcd_wr_data(0x55);

    lcd_wr_cmd(0xF0);
    lcd_wr_data(0xC3);

    lcd_wr_cmd(0xF0);
    lcd_wr_data(0x96);

    lcd_wr_cmd(0xB4);
    lcd_wr_data(0x01);

    lcd_wr_cmd(0xB6); /* Display Function Control */
    lcd_wr_data(0x0A);
    lcd_wr_data(0xA2);

    lcd_wr_cmd(0xB7);
    lcd_wr_data(0xC6);

    lcd_wr_cmd(0xB9);
    lcd_wr_data(0x02);
    lcd_wr_data(0xE0);

    lcd_wr_cmd(0xC0);
    lcd_wr_data(0x80);
    lcd_wr_data(0x16);

    lcd_wr_cmd(0xC1);
    lcd_wr_data(0x19);

    lcd_wr_cmd(0xC2);
    lcd_wr_data(0xA7);

    lcd_wr_cmd(0xC5);
    lcd_wr_data(0x16);

    lcd_wr_cmd(0xE8);
    lcd_wr_data(0x40);
    lcd_wr_data(0x8A);
    lcd_wr_data(0x00);
    lcd_wr_data(0x00);
    lcd_wr_data(0x29);
    lcd_wr_data(0x19);
    lcd_wr_data(0xA5);
    lcd_wr_data(0x33);

    lcd_wr_cmd(0xE0);
    lcd_wr_data(0xF0);
    lcd_wr_data(0x07);
    lcd_wr_data(0x0D);
    lcd_wr_data(0x04);
    lcd_wr_data(0x05);
    lcd_wr_data(0x14);
    lcd_wr_data(0x36);
    lcd_wr_data(0x54);
    lcd_wr_data(0x4C);
    lcd_wr_data(0x38);
    lcd_wr_data(0x13);
    lcd_wr_data(0x14);
    lcd_wr_data(0x2E);
    lcd_wr_data(0x34);

    lcd_wr_cmd(0xE1);
    lcd_wr_data(0xF0);
    lcd_wr_data(0x10);
    lcd_wr_data(0x14);
    lcd_wr_data(0x0E);
    lcd_wr_data(0x0C);
    lcd_wr_data(0x08);
    lcd_wr_data(0x35);
    lcd_wr_data(0x44);
    lcd_wr_data(0x4C);
    lcd_wr_data(0x26);
    lcd_wr_data(0x10);
    lcd_wr_data(0x12);
    lcd_wr_data(0x2C);
    lcd_wr_data(0x32);

    lcd_wr_cmd(0xF0);
    lcd_wr_data(0x3C);

    lcd_wr_cmd(0xF0);
    lcd_wr_data(0x69);

    HAL_Delay(120);

    lcd_wr_cmd(0x21);
    lcd_wr_cmd(0x29);
}


/******************************************************************************************/


void lcd_scan_dir(uint8_t dir)
{
    uint16_t regval = 0;
    uint16_t dirreg = 0;
    uint16_t temp;


    if (lcd_dev.dir == 1)
    {
        switch (dir)
        {
            case 0:
                dir = 6;
                break;

            case 1:
                dir = 7;
                break;

            case 2:
                dir = 4;
                break;

            case 3:
                dir = 5;
                break;

            case 4:
                dir = 1;
                break;

            case 5:
                dir = 0;
                break;

            case 6:
                dir = 3;
                break;

            case 7:
                dir = 2;
                break;
        }
    }


     switch(dir)
     {
         case L2R_U2D:
            regval |= (0 << 7) | (0 << 6) | (0 << 5);
            break;

        case L2R_D2U:
            regval |= (1 << 7) | (0 << 6) | (0 << 5);
            break;

        case R2L_U2D:
            regval |= (0 << 7) | (1 << 6) | (0 << 5);
            break;

        case R2L_D2U:
            regval |= (1 << 7) | (1 << 6) | (0 << 5);
            break;

        case U2D_L2R:
            regval |= (0 << 7) | (0 << 6) | (1 << 5);
            break;

        case U2D_R2L:
            regval |= (0 << 7) | (1 << 6) | (1 << 5);
            break;

        case D2U_L2R:
            regval |= (1 << 7) | (0 << 6) | (1 << 5);
            break;

        case D2U_R2L:
            regval |= (1 << 7) | (1 << 6) | (1 << 5);
            break;
     }

     dirreg = 0x36;

     regval |= 0x08;

     lcd_wr_cd(dirreg, regval);

     if (regval & 0x20)
     {
         if (lcd_dev.width < lcd_dev.height)
         {
             temp = lcd_dev.width;
             lcd_dev.width = lcd_dev.height;
             lcd_dev.height = temp;
         }
     }
     else
     {
         if (lcd_dev.width > lcd_dev.height)
         {
             temp = lcd_dev.width;
             lcd_dev.width = lcd_dev.height;
             lcd_dev.height = temp;
         }
     }

    lcd_wr_cmd(lcd_dev.setxcmd);
    lcd_wr_data(0);
    lcd_wr_data(0);
    lcd_wr_data((lcd_dev.width - 1) >> 8);
    lcd_wr_data((lcd_dev.width - 1) & 0xFF);
    lcd_wr_cmd(lcd_dev.setycmd);
    lcd_wr_data(0);
    lcd_wr_data(0);
    lcd_wr_data((lcd_dev.height - 1) >> 8);
    lcd_wr_data((lcd_dev.height - 1) & 0xFF);

}


void lcd_set_cursor(uint16_t x, uint16_t y)
{
    lcd_wr_cmd(lcd_dev.setxcmd);
    lcd_wr_data(x >> 8);
    lcd_wr_data(x & 0xFF);
    lcd_wr_cmd(lcd_dev.setycmd);
    lcd_wr_data(y >> 8);
    lcd_wr_data(y & 0xFF);
}


void lcd_clear(uint16_t color)
{
    uint32_t index = 0;
    uint32_t totalpoint = lcd_dev.width;

    totalpoint *= lcd_dev.height;
    lcd_set_cursor(0x00, 0x0000);
    lcd_write_ram_prepare();

    for (index = 0; index < totalpoint; index++)
    {
        LCD->LCD_DATA = color;
    }
}


void lcd_draw_point(uint16_t x, uint16_t y, uint32_t color)
{
    lcd_set_cursor(x, y);
    lcd_write_ram_prepare();
    LCD->LCD_DATA = color;
}


uint32_t lcd_read_point(uint16_t x, uint16_t y)
{
    uint16_t r = 0;

    if (x >= lcd_dev.width || y >= lcd_dev.height)
    {
        return 0;
    }

    lcd_set_cursor(x, y);

    lcd_wr_cmd(0x2E);

    r = lcd_rd_data();

    r = lcd_rd_data();

    return r;
}


void lcd_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    LCD_BL_CLK_Enable;

    GPIO_InitStruct.Pin = LCD_BL_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

    HAL_GPIO_Init(LCD_BL_GPIO_Port, &GPIO_InitStruct);

    lcd_ex_st7789_reginit();
    lcd_scan_dir(SCREEN_SCAN_DIR);
    LCD_BL(1);
    lcd_clear(WHITE);
}


void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color)
{
    uint16_t i, j;
    uint16_t xlen = 0;
    xlen = ex - sx + 1;

    for (i = sy; i <= ey; i++)
    {
        lcd_set_cursor(sx, i);
        lcd_write_ram_prepare();

        for (j = 0; j < xlen; j++)
        {
            LCD->LCD_DATA = color;
        }
    }
}


void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color)
{
    uint16_t height, width;
    uint16_t i, j;

    width = ex - sx + 1;
    height = ey - sy + 1;

    for (i = 0; i < height; i++)
    {
        lcd_set_cursor(sx, sy + i);
        lcd_write_ram_prepare();

        for (j = 0; j < width; j++)
        {
            LCD->LCD_DATA = color[i * width + j];
        }
    }
}
