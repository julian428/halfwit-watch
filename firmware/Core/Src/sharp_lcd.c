#include "sharp_lcd.h"

constexpr uint8_t ROW_WIDTH = 18;
constexpr uint8_t SCREEN_SIZE = 128;
constexpr uint8_t CHUNK_COUNT = 128;
constexpr uint16_t BUFFER_SIZE = 2304;
constexpr uint16_t CHUNK_SIZE = BUFFER_SIZE / CHUNK_COUNT;
static uint8_t frame_buffer[BUFFER_SIZE] = {0};

void SHARP_LCD_Clear(SPI_HandleTypeDef *hspi){
	const uint8_t ALL_CLEAR[] = {0x20, 0x00};
	HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_SET);
	HAL_SPI_Transmit(hspi, ALL_CLEAR, sizeof(ALL_CLEAR), 10);
	HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_RESET);

	HAL_GPIO_WritePin(GPIOB, DISP_EN_Pin, GPIO_PIN_SET);
	HAL_Delay(1);
}

void SHARP_LCD_Init(SPI_HandleTypeDef *hspi){
	__HAL_SPI_ENABLE(hspi);
	SHARP_LCD_Clear(hspi);

	//prepare frame buffer
	for (int i = 0; i < SCREEN_SIZE; i++) {
		frame_buffer[i * ROW_WIDTH] = 0x80;
		frame_buffer[1 + ROW_WIDTH*i] = reverseByte(i+1);
	}
}

void SHARP_LCD_Update(SPI_HandleTypeDef *hspi){
	const uint8_t END_BYTES[2] = {0};

	for(int i = 0; i < CHUNK_COUNT; i++){
		HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_SET);
		HAL_SPI_Transmit(hspi, frame_buffer+i*CHUNK_SIZE, CHUNK_SIZE, 100);
		HAL_SPI_Transmit(hspi, END_BYTES, 2, 10);
		HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_RESET);
		HAL_Delay(1);
	}
}

void SHARP_LCD_Draw_Pixel(uint8_t x, uint8_t y, uint8_t color){
	if(x > 127 || y > 127) return;

	uint16_t address = ROW_WIDTH * y + 2 + x / 8;
	uint8_t mask = 0x80 >> (x % 8);
	if (color)
		frame_buffer[address] |= mask;
	else
		frame_buffer[address] &= ~mask;
}

void SHARP_LCD_Shutdown(SPI_HandleTypeDef *hspi){

}
