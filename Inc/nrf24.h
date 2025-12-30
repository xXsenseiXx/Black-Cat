#ifndef NRF24_H
#define NRF24_H

#include "main.h" // Includes STM32 HAL definitions

// --- Register Map (Datasheet Page 57-58) ---
// We define these using #define.
// Format: #define NAME ADDRESS
#define CONFIG      0x00
#define EN_AA       0x01
#define EN_RXADDR   0x02
#define SETUP_AW    0x03
#define SETUP_RETR  0x04
#define RF_CH       0x05
#define RF_SETUP    0x06
#define STATUS      0x07

#define CONFIG_PRIM_RX 0  // Bit 0
#define CONFIG_PWR_UP  1  // Bit 1

// --- Prototypes ---
void NRF24_Init(void);
uint8_t NRF24_ReadReg(uint8_t reg);
void NRF24_WriteReg(uint8_t reg, uint8_t data);
void NRF24_SetChannel(uint8_t ch);

#endif
