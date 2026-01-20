#include "rc522.h"
#include "string.h"

// NOTE: uses hspi1 from user code

// low-level SPI read/write
void RC522_WriteReg(uint8_t addr, uint8_t val)
{
    uint8_t tx[2];
    tx[0] = (addr << 1) & 0x7E; // address format for write
    tx[1] = val;
    RC522_CS_LOW();
    HAL_SPI_Transmit(&hspi1, tx, 2, HAL_MAX_DELAY);
    RC522_CS_HIGH();
}

uint8_t RC522_ReadReg(uint8_t addr)
{
    uint8_t cmd = ((addr << 1) & 0x7E) | 0x80;
    uint8_t val = 0;
    RC522_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(&hspi1, &val, 1, HAL_MAX_DELAY);
    RC522_CS_HIGH();
    return val;
}

void RC522_SetBitMask(uint8_t reg, uint8_t mask)
{
    uint8_t tmp = RC522_ReadReg(reg);
    RC522_WriteReg(reg, tmp | mask);
}

void RC522_ClearBitMask(uint8_t reg, uint8_t mask)
{
    uint8_t tmp = RC522_ReadReg(reg);
    RC522_WriteReg(reg, tmp & (~mask));
}

void RC522_Reset(void)
{
    RC522_RST_LOW();
    HAL_Delay(5);
    RC522_RST_HIGH();
    HAL_Delay(5);
    RC522_WriteReg(CommandReg, PCD_RESETPHASE);
}

void RC522_AntennaOn(void)
{
    uint8_t val = RC522_ReadReg(TxControlReg);
    if ((val & 0x03) != 0x03)
    {
        RC522_SetBitMask(TxControlReg, 0x03);
    }
}

// Calculate CRC using MFRC522's CRC engine
uint8_t RC522_CalculateCRC(uint8_t *data, uint8_t len, uint8_t *result)
{
    RC522_WriteReg(CommandReg, PCD_IDLE);
    RC522_WriteReg(DivIrqReg, 0x04);      // Clear CRCIRq
    RC522_SetBitMask(FIFOLevelReg, 0x80); // Clear FIFO
    for (uint8_t i = 0; i < len; i++)
        RC522_WriteReg(FIFODataReg, data[i]);

    RC522_WriteReg(CommandReg, PCD_CALCCRC);

    // Wait for CRC completion
    uint16_t i = 5000;
    uint8_t n;
    do {
        n = RC522_ReadReg(DivIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x04)); // CRCIRq

    result[0] = RC522_ReadReg(CRCResultRegL);
    result[1] = RC522_ReadReg(CRCResultRegM);
    return (i != 0) ? MI_OK : MI_ERR;
}

// Transceive wrapper (sendData->card, read back into backData; returns status and sets backLen bits)
static uint8_t RC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint16_t *backLen)
{
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;

    if (command == PCD_AUTHENT) {
        irqEn = 0x12;
        waitIRq = 0x10;
    } else if (command == PCD_TRANSCEIVE) {
        irqEn = 0x77;
        waitIRq = 0x30;
    }

    RC522_WriteReg(ComIEnReg, irqEn | 0x80); // enable interrupts
    RC522_ClearBitMask(ComIrqReg, 0x80);     // Clear all interrupt request bits
    RC522_SetBitMask(FIFOLevelReg, 0x80);    // flush FIFO
    RC522_WriteReg(CommandReg, PCD_IDLE);

    // write data to FIFO
    for (uint8_t i = 0; i < sendLen; i++)
        RC522_WriteReg(FIFODataReg, sendData[i]);

    RC522_WriteReg(CommandReg, command);
    if (command == PCD_TRANSCEIVE)
        RC522_SetBitMask(BitFramingReg, 0x80); // StartSend

    // wait for completion — either waitIRq or timeout or error
    uint16_t i = 2000;
    uint8_t n;
    do {
        n = RC522_ReadReg(ComIrqReg);
        i--;
    } while ((i != 0) && !(n & waitIRq) && !(n & 0x01)); // 0x01 = TimerIrq (timeout)

    RC522_ClearBitMask(BitFramingReg, 0x80);

    if (i == 0) return MI_ERR;

    uint8_t errorRegValue = RC522_ReadReg(ErrorReg);
    if (errorRegValue & 0x1B)
        return MI_ERR;
    if (n & waitIRq) {
        uint8_t fifoLevel = RC522_ReadReg(FIFOLevelReg);
        uint8_t lastBits = RC522_ReadReg(ControlReg) & 0x07;
        if (lastBits) *backLen = (fifoLevel - 1) * 8 + lastBits;
        else *backLen = fifoLevel * 8;

        if (fifoLevel == 0) fifoLevel = 1;
        if (fifoLevel > 16) fifoLevel = 16;

        for (uint8_t i2 = 0; i2 < fifoLevel; i2++)
            backData[i2] = RC522_ReadReg(FIFODataReg);

        return MI_OK;
    }

    return MI_ERR;
}

// Initialization similar to MFRC522 library
void RC522_Init(void)
{
    RC522_Reset();

    // Timer: TPrescaler, TReload etc.
    RC522_WriteReg(TModeReg, 0x8D);
    RC522_WriteReg(TPrescalerReg, 0x3E);
    RC522_WriteReg(TReloadRegL, 30);
    RC522_WriteReg(TReloadRegH, 0);

    // Transmitter: 100% ASK
    RC522_WriteReg(TxASKReg, 0x40);
    RC522_WriteReg(ModeReg, 0x3D);

    // Clear bits and turn antenna on
    RC522_ClearBitMask(Status2Reg, 0x08);
    RC522_AntennaOn();

    HAL_Delay(5);
}

// Request A (REQA) — find cards in IDLE state
uint8_t RC522_Request(uint8_t reqMode, uint8_t *TagType)
{
    uint8_t status;
    uint8_t backBuf[16];
    uint16_t backLen = 0;

    RC522_WriteReg(BitFramingReg, 0x07); // TxLastBits = 7 (REQA is 7 bits), typical for REQA
    uint8_t buf[1];
    buf[0] = reqMode;

    status = RC522_ToCard(PCD_TRANSCEIVE, buf, 1, backBuf, &backLen);

    if ((status != MI_OK) || (backLen < 16)) // expect 16 bits (2 bytes)
        return MI_ERR;

    TagType[0] = backBuf[0];
    TagType[1] = backBuf[1];
    return MI_OK;
}

// Anti-collision — returns 4 byte UID in serNum
uint8_t RC522_Anticoll(uint8_t *serNum)
{
    uint8_t status;
    uint8_t backBuf[16];
    uint16_t backLen = 0;

    RC522_WriteReg(BitFramingReg, 0x00); // set framing to 0

    uint8_t serBuf[2];
    serBuf[0] = PICC_ANTICOLL;
    serBuf[1] = 0x20;

    status = RC522_ToCard(PCD_TRANSCEIVE, serBuf, 2, backBuf, &backLen);
    if (status == MI_OK) {
        // backBuf should contain 5 bytes (4 UID + BCC)
        // copy first 4 bytes
        for (uint8_t i = 0; i < 4; i++)
            serNum[i] = backBuf[i];

        // verify BCC
        uint8_t bcc = 0;
        for (uint8_t i = 0; i < 4; i++) bcc ^= backBuf[i];
        if (bcc != backBuf[4]) return MI_ERR;
        return MI_OK;
    }
    return MI_ERR;
}

// High-level check (like Arduino IsNewCardPresent + ReadCardSerial)
uint8_t RC522_Check(uint8_t *id)
{
    uint8_t tagType[2];
    if (RC522_Request(PICC_REQIDL, tagType) == MI_OK) {
        if (RC522_Anticoll(id) == MI_OK)
            return MI_OK;
    }
    return MI_ERR;
}
