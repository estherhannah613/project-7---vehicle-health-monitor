#include "FreeRTOS.h"
#include "task.h"
#include "eeprom.h"
#include "lcd.h"
#include "string.h"
#include <stdio.h>


extern SPI_HandleTypeDef hspi1;  // declared in spi.c
#define CmdRDSR  0x05
#define USER_ADDR(u) ((u) * 16)

char passkey[PASSWORD_LENGTH + 1];
char stored[PASSWORD_LENGTH + 1];

uint8_t SpiTxn(uint8_t data) {
    uint8_t rx;
    HAL_SPI_TransmitReceive(&hspi1, &data, &rx, 1, HAL_MAX_DELAY);
    return rx;
}


  // Read Status Register

static void EepromWaitForWriteComplete(void) {
    uint8_t cmd = CmdRDSR;
    uint8_t status = 0x01; // assume busy
    do {
        EEPROM_CS_LOW();
        HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
        HAL_SPI_Receive(&hspi1, &status, 1, HAL_MAX_DELAY);
        EEPROM_CS_HIGH();
    } while (status & 0x01); // WIP bit
}

void EepromWriteEnable(void) {
    uint8_t cmd = CmdWriteEnable;
    EEPROM_CS_LOW();
    HAL_Delay(1);
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    EEPROM_CS_HIGH();
    HAL_Delay(1);
}

void EepromWriteByte(uint16_t addr, uint8_t data) {
    uint8_t buf[3];
    buf[0] = CmdWrite;
    buf[1] = (addr >> 8) & 0xFF;
    buf[2] = addr & 0xFF;

    EepromWriteEnable();

    EEPROM_CS_LOW();
    HAL_Delay(1);
    HAL_SPI_Transmit(&hspi1, buf, 3, HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi1, &data, 1, HAL_MAX_DELAY);
    EEPROM_CS_HIGH();
    HAL_Delay(1);

    // instead of blind 5ms delay:
    EepromWaitForWriteComplete();
}

uint8_t EepromReadByte(uint16_t addr) {
    uint8_t buf[3];
    uint8_t data;

    buf[0] = CmdRead;
    buf[1] = (addr >> 8) & 0xFF;
    buf[2] = addr & 0xFF;

    EEPROM_CS_LOW();
    HAL_SPI_Transmit(&hspi1, buf, 3, HAL_MAX_DELAY);
    HAL_SPI_Receive(&hspi1, &data, 1, HAL_MAX_DELAY);
    EEPROM_CS_HIGH();

    return data;
}

void eeprom_write_password(uint8_t user, const char *password) {
    for (int i = 0; i < PASSWORD_LENGTH; i++) {
        EepromWriteByte(USER_ADDR(user) + i, password[i]);
    }
}

void eeprom_read_password(uint8_t user, char *password_out) {
    for (int i = 0; i < PASSWORD_LENGTH; i++) {
        password_out[i] = EepromReadByte(USER_ADDR(user) + i);
    }
    password_out[PASSWORD_LENGTH] = '\0';
}

//PASSWORD CHECK

void eeprom_clear_all(void) {
    for (uint16_t addr = 0; addr < USER_COUNT * PASSWORD_LENGTH; addr++) {
        EepromWriteByte(addr, 0x00);  // or 0xFF
    }
}

static const char *default_uids[USER_COUNT] = {
    "830C381C", "B3F2421C", "C3C3B1FA"
};


void init_uids(void)
{
    eeprom_clear_all();
    char temp[PASSWORD_LENGTH + 1];

    for (uint8_t u = 0; u < 3; u++)  // we have 3 valid UIDs
    {
        eeprom_read_password(u, temp);
        if (temp[0] == '\0')  // empty -> write
        {
            eeprom_write_password(u, default_uids[u]);
            HAL_Delay(10);
        }
    }
}


