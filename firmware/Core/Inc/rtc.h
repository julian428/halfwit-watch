#ifndef _RTC_H_
#define _RTC_H_

#include <stdint.h>
#include "utils.h"
#include "stm32u0xx_hal.h"

constexpr uint8_t RTC_ADDR = 0x52 << 1;
constexpr uint8_t DATE_LENGTH = 7;
constexpr uint8_t UNIX_LENGTH = 4;

typedef struct {
	uint32_t unix_time;
	
	uint8_t sec;
	uint8_t min;
	uint8_t hour;
	uint8_t day;
	uint8_t date;
	uint8_t month;
	uint8_t year;
} RTC_DateTypeDef;

typedef enum {
	Seconds = 0x0, Minutes, Hours, Weekday, Date, Month, Year,
	MinutesAlarm, HoursAlarm, DateAlarm,
	TimerValue0, TimerValue1, TimerStatus1, TimerStatus2,
	Status, Control1, Control2,
	GPBits, CLKIM, EventControl,
	CountTS, SecondsTS, MinutesTs, HoursTS, DateTS, MonthTS, YearTS,
	UNIXTime0, UNIXTime1, UNIXTime2, UNIXTime3,
	UserRAM1, UserRAM2,
	PW0, PW1, PW2, PW3,
	EEADDR, EEDATA, EECMD, ID
} RTC_RegisterEnumDef;

void RTC_Init(I2C_HandleTypeDef *hi2c);

void RTC_GetTime(I2C_HandleTypeDef *hi2c, RTC_DateTypeDef *date);
void RTC_SetTime(I2C_HandleTypeDef *hi2c, RTC_DateTypeDef *date);

uint8_t RTC_GetRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address);
void RTC_SetRegisters(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t *value_ptr, uint8_t length);
void RTC_ClearRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t mask);
void RTC_ClearFlags(I2C_HandleTypeDef *hi2c, uint8_t mask);
void RTC_SetRegister(I2C_HandleTypeDef *hi2c, RTC_RegisterEnumDef reg_address, uint8_t mask);

void RTC_SetAlarm(I2C_HandleTypeDef *hi2c, uint8_t hours, uint8_t minutes);
void RTC_SetTimer(I2C_HandleTypeDef *hi2c, uint16_t minutes);

#endif
