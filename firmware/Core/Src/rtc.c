#include "rtc.h"

void RTC_Init(I2C_HandleTypeDef *hi2c){
	uint8_t RTC_control; // turn off 24h ram refresh
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, Control1, I2C_MEMADD_SIZE_8BIT, &RTC_control, 1, 100);
	RTC_control |= 1 << 3;
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, Control1, I2C_MEMADD_SIZE_8BIT, &RTC_control, 1, 100);

	uint8_t RTC_clkout = 0xC5; // 1Hz CLKOUT
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, 0x35, I2C_MEMADD_SIZE_8BIT, &RTC_clkout, 1, 100);

	uint8_t RTC_backup; // enable trickle charging at 15kom resistance and LSM
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, 0x37, I2C_MEMADD_SIZE_8BIT, &RTC_backup, 1, 100);
	RTC_backup &= 0x80;
	RTC_backup |= 0x3F;
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, 0x37, I2C_MEMADD_SIZE_8BIT, &RTC_backup, 1, 100);

	// enable interrupts and set a preiodic 1minute interrupt
	uint8_t status_control[] = {0, 0, 0};
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, Status, I2C_MEMADD_SIZE_8BIT, status_control, sizeof(status_control), 100);
	status_control[0] &= ~(1 << 4);
	status_control[1] |= 1 << 4;
	status_control[2] |= 1 << 5;
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, Status, I2C_MEMADD_SIZE_8BIT, status_control, sizeof(status_control), 100);
}

void RTC_GetTime(I2C_HandleTypeDef *hi2c, RTC_DateTypeDef *date){
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, Seconds, I2C_MEMADD_SIZE_8BIT, (uint8_t*)&date->sec, DATE_LENGTH, 100);
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, UNIXTime0, I2C_MEMADD_SIZE_8BIT, (uint8_t*)date, UNIX_LENGTH, 100);

	date->sec = bcdToDec(date->sec);
	date->min = bcdToDec(date->min);
	date->hour = bcdToDec(date->hour);
	date->day = bcdToDec(date->day);
	date->date = bcdToDec(date->date);
	date->month = bcdToDec(date->month);
	date->year = bcdToDec(date->year);
}

void RTC_SetTime(I2C_HandleTypeDef *hi2c, RTC_DateTypeDef *date){
	uint8_t RTC_time[] = {
		decToBcd(date->sec),
		decToBcd(date->min),
		decToBcd(date->hour),
		decToBcd(date->day),
		decToBcd(date->date),
		decToBcd(date->month),
		decToBcd(date->year)
	};

	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, Seconds, I2C_MEMADD_SIZE_8BIT, RTC_time, sizeof(RTC_time), 100);
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, UNIXTime0, I2C_MEMADD_SIZE_8BIT, (uint8_t*)date, UNIX_LENGTH, 100);
}

uint8_t RTC_GetRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address){
	uint8_t reg = 0;
	HAL_I2C_Mem_Read(hi2c, RTC_ADDR, (uint8_t)reg_address, I2C_MEMADD_SIZE_8BIT, &reg, 1, 100);
	return reg;
}

void RTC_SetRegisters(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t *value_ptr, uint8_t length){
	if((uint8_t)reg_address + length > 0x38) return;
	HAL_I2C_Mem_Write(hi2c, RTC_ADDR, (uint8_t)reg_address, I2C_MEMADD_SIZE_8BIT, value_ptr, length, 100);
}

void RTC_ClearRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t mask){
	uint8_t reg = RTC_GetRegister(hi2c, reg_address);
	reg &= ~mask;
	RTC_SetRegisters(hi2c, reg_address, &reg, 1);
}

void RTC_ClearFlags(I2C_HandleTypeDef *hi2c, uint8_t mask){
  uint8_t reg = ~mask;
  RTC_SetRegisters(hi2c, Status, &reg, 1);
}

void RTC_SetRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t mask){
	uint8_t reg = RTC_GetRegister(hi2c, reg_address);
	reg |= mask;
	RTC_SetRegisters(hi2c, reg_address, &reg, 1);
}

void RTC_SetAlarm(I2C_HandleTypeDef *hi2c, uint8_t hours, uint8_t minutes){
  uint8_t alarm[] = {
    decToBcd(minutes) & ~(1 << 7),
    decToBcd(hours) & ~(0xC0)
  };

	RTC_ClearFlags(hi2c, 1 << 2); // Clear alarm interrupt flag
	RTC_ClearRegister(hi2c, Control2, 1 << 3); // disable alarm interrupt events
	RTC_SetRegister(hi2c, DateAlarm, 1 << 7); // disable weekday/date alarm
	RTC_SetRegisters(hi2c, MinutesAlarm, (uint8_t*)alarm, sizeof(alarm));
	RTC_SetRegister(hi2c, Control2, 1 << 3); // enable alarm interrupt events
}

void RTC_SetTimer(I2C_HandleTypeDef *hi2c, uint16_t minutes){
  uint8_t timer[] = {
    (uint8_t)minutes,
    (uint8_t)(minutes >> 8) & 0x0F
  };

  RTC_ClearRegister(hi2c, Control1, 1 << 2); // Clear TE flag
  RTC_ClearRegister(hi2c, Control2, 1 << 4); // Clear TIE flag
  RTC_ClearFlags(hi2c, 1 << 3); //Clear TF flag
  
  RTC_ClearRegister(hi2c, Control1, 0x83); //Clear TRPT and TD
  RTC_SetRegister(hi2c, Control1, 0x03); //Set TD to 11 for 1/60 Hz

  RTC_SetRegisters(hi2c, TimerValue0, (uint8_t*)timer, sizeof(timer)); //Set the timer register

  RTC_SetRegister(hi2c, Control2, 1 << 4); //Set the TIE flag
  RTC_SetRegister(hi2c, Control1, 1 << 2); //Set the TE flag
}
