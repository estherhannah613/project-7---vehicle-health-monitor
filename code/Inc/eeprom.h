#ifndef EEPROM_H
#define EEPROM_H

#include "main.h"
#include "spi.h"

// Define EEPROM CS pin (configured as GPIO_Output in CubeMX)
#define EEPROM_CS_GPIO_Port GPIOA
#define EEPROM_CS_Pin GPIO_PIN_3

#define EEPROM_CS_LOW()  HAL_GPIO_WritePin(EEPROM_CS_GPIO_Port, EEPROM_CS_Pin, GPIO_PIN_RESET)
#define EEPROM_CS_HIGH() HAL_GPIO_WritePin(EEPROM_CS_GPIO_Port, EEPROM_CS_Pin, GPIO_PIN_SET)

// EEPROM Opcodes
#define CmdWriteEnable  0x06
#define CmdWrite        0x02
#define CmdRead         0x03

#define USER_COUNT 5
#define PASSWORD_LENGTH 8   // changed to 8 for UID length

// Prototypes
uint8_t SpiTxn(uint8_t data);
void EepromWriteEnable(void);
void EepromWriteByte(uint16_t addr, uint8_t data);
uint8_t EepromReadByte(uint16_t addr);

void eeprom_write_password(uint8_t user, const char *password);
void eeprom_read_password(uint8_t user, char *password_out);

void init_uids(void);   // updated name
#endif
