#ifndef NRF24_H
#define NRF24_H

#include "main.h"

// Register Map
#define CONFIG 0x00
#define EN_AA 0x01
#define EN_RXADDR 0x02
#define SETUP_AW 0x03
#define SETUP_RETR 0x04
#define RF_CH 0x05
#define RF_SETUP 0x06
#define STATUS 0x07
#define RPD 0x09
#define RX_ADDR_P0 0x0A
#define TX_ADDR 0x10
#define RX_PW_P0 0x11
#define FIFO_STATUS 0x17

// Bit Definitions
#define CONFIG_PRIM_RX 0
#define CONFIG_PWR_UP 1
#define RF_SETUP_CONT_WAVE 7
#define RF_SETUP_PLL_LOCK 4
#define RF_SETUP_RF_PWR_LOW 1
#define RF_SETUP_RF_PWR_HIGH 2
#define RF_SETUP_RF_DR_HIGH 3 // Bit 3 = 2Mbps

// Prototypes
void NRF24_Init(GPIO_TypeDef *csn_port, uint16_t csn_pin);
void NRF24_WriteReg(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t reg,
                    uint8_t data);
// NEW: Helper for multi-byte writes (Address/Payload)
void NRF24_WriteRegMulti(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t reg,
                         uint8_t *data, uint16_t size);
uint8_t NRF24_ReadReg(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t reg);
void NRF24_SetChannel(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t ch);
void NRF24_StartWave(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t channel);

// NEW: GFSK Jamming Functions
void NRF24_InitTxJam(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t channel);
void NRF24_TransmitJam(GPIO_TypeDef *csn_port, uint16_t csn_pin, uint8_t *data);

// Shared Control
void CE_Enable(void);
void CE_Disable(void);

#endif
