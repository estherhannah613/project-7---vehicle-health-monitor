#ifndef __RC522_H
#define __RC522_H

#include "main.h"
#include <stdint.h>

extern SPI_HandleTypeDef hspi1;

// Pin macros — adjust if you wired differently
#define RC522_CS_LOW()    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define RC522_CS_HIGH()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)
#define RC522_RST_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define RC522_RST_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

// Return codes
#define MI_OK       0
#define MI_NOTAGERR 1
#define MI_ERR      2

// PCD (MFRC522) commands
#define PCD_IDLE            0x00
#define PCD_AUTHENT         0x0E
#define PCD_RECEIVE         0x08
#define PCD_TRANSMIT        0x04
#define PCD_TRANSCEIVE      0x0C
#define PCD_RESETPHASE      0x0F
#define PCD_CALCCRC         0x03

// PICC commands
#define PICC_REQIDL         0x26
#define PICC_REQALL         0x52
#define PICC_ANTICOLL       0x93
#define PICC_SELECTTAG      0x93
#define PICC_HALT           0x50

// Register map (subset, add more if needed)
#define CommandReg         0x01
#define ComIEnReg          0x02
#define DivIEnReg          0x03
#define ComIrqReg          0x04
#define DivIrqReg          0x05
#define ErrorReg           0x06
#define Status1Reg         0x07
#define Status2Reg         0x08
#define FIFODataReg        0x09
#define FIFOLevelReg       0x0A
#define WaterLevelReg      0x0B
#define ControlReg         0x0C
#define BitFramingReg      0x0D
#define CollReg            0x0E

#define ModeReg            0x11
#define TxModeReg          0x12
#define RxModeReg          0x13
#define TxControlReg       0x14
#define TxASKReg           0x15
#define TxSelReg           0x16
#define RxSelReg           0x17
#define TxThresholdReg     0x18
#define DemodReg           0x19

#define TModeReg           0x2A
#define TPrescalerReg      0x2B
#define TReloadRegH        0x2C
#define TReloadRegL        0x2D

#define VersionReg         0x37
#define CRCResultRegL      0x22
#define CRCResultRegM      0x21

// Prototypes
void RC522_Init(void);
uint8_t RC522_Check(uint8_t *id);            // high-level: request + anticoll
uint8_t RC522_Request(uint8_t reqMode, uint8_t *TagType);
uint8_t RC522_Anticoll(uint8_t *serNum);

void RC522_WriteReg(uint8_t addr, uint8_t val);
uint8_t RC522_ReadReg(uint8_t addr);
void RC522_Reset(void);
void RC522_AntennaOn(void);

void RC522_SetBitMask(uint8_t reg, uint8_t mask);
void RC522_ClearBitMask(uint8_t reg, uint8_t mask);
uint8_t RC522_CalculateCRC(uint8_t *data, uint8_t len, uint8_t *result);

#endif // __RC522_H
