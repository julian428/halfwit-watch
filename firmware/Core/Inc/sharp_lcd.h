#ifndef _SHARP_LCD_H_
#define _SHARP_LCD_H_

#include <stdint.h>
#include "utils.h"
#include "main.h"
#include "stm32u0xx_hal.h"

void SHARP_LCD_Init(SPI_HandleTypeDef *hspi);
void SHARP_LCD_Clear(SPI_HandleTypeDef *hspi);
void SHARP_LCD_Update(SPI_HandleTypeDef *hspi);
void SHARP_LCD_Shutdown(SPI_HandleTypeDef *hspi);
void SHARP_LCD_DrawPixel(uint8_t x, uint8_t y, uint8_t color);
#endif
