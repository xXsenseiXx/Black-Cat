#include "nrf24.h"

extern SPI_HandleTypeDef hspi1;
#define NRF_SPI &hspi1

// CE is shared, so we keep these as macros (or hardcoded)
#define NRF_CE_PORT GPIOB
#define NRF_CE_PIN GPIO_PIN_1

// Shared CE Control
void CE_Enable(void) {
  HAL_GPIO_WritePin(NRF_CE_PORT, NRF_CE_PIN, GPIO_PIN_SET);
}

void CE_Disable(void) {
  HAL_GPIO_WritePin(NRF_CE_PORT, NRF_CE_PIN, GPIO_PIN_RESET);
}

// --- Dynamic CSN Select Helper ---
void CS_Select(GPIO_TypeDef *port, uint16_t pin) {
  HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
}

void CS_UnSelect(GPIO_TypeDef *port, uint16_t pin) {
  HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
}

// --- Functions modified to take Port/Pin ---

void NRF24_WriteReg(GPIO_TypeDef *port, uint16_t pin, uint8_t reg,
                    uint8_t data) {
  uint8_t buf[2];
  buf[0] = 0x20 | reg; // Write Command
  buf[1] = data;

  CS_Select(port, pin);
  HAL_SPI_Transmit(NRF_SPI, buf, 2, 1000);
  CS_UnSelect(port, pin);
}

uint8_t NRF24_ReadReg(GPIO_TypeDef *port, uint16_t pin, uint8_t reg) {
  uint8_t data = 0;
  CS_Select(port, pin);
  HAL_SPI_Transmit(NRF_SPI, &reg, 1, 100); // Send Address
  HAL_SPI_Receive(NRF_SPI, &data, 1, 100); // Read Value
  CS_UnSelect(port, pin);
  return data;
}

void NRF24_SetChannel(GPIO_TypeDef *port, uint16_t pin, uint8_t ch) {
  NRF24_WriteReg(port, pin, RF_CH, ch);
}

void NRF24_Init(GPIO_TypeDef *port, uint16_t pin) {
  // Initial Config for any module
  // 1. Disable CE (Shared) - Be careful, this affects both!
  // We assume init happens at startup before anything is running.
  CE_Disable();

  // 2. Set Config (CRC enabled, Power Up, RX Mode default)
  uint8_t config_value = 0x08 | (1 << CONFIG_PWR_UP) | (1 << CONFIG_PRIM_RX);
  NRF24_WriteReg(port, pin, CONFIG, config_value);

  // 3. Ensure CSN is high
  CS_UnSelect(port, pin);
}

void NRF24_StartWave(GPIO_TypeDef *port, uint16_t pin, uint8_t channel) {
  // Note: We do NOT call CE_Disable() here because it might kill the other
  // module. We assume the user handles CE.

  // 1. Configure Config (Tx Mode)
  uint8_t config = 0x08 | (1 << CONFIG_PWR_UP) | (0 << CONFIG_PRIM_RX);
  NRF24_WriteReg(port, pin, CONFIG, config);

  // 2. Wait 1.5ms (This blocks the CPU, fine for setup)
  HAL_Delay(2);

  // 3. RF Setup (Cont Wave, PLL Lock, Max Power)
  uint8_t rf_setup = (1 << RF_SETUP_CONT_WAVE) | (1 << RF_SETUP_PLL_LOCK) |
                     (1 << RF_SETUP_RF_PWR_LOW) |
                     (1 << RF_SETUP_RF_PWR_HIGH); // 0dBm

  NRF24_WriteReg(port, pin, RF_SETUP, rf_setup);

  // 4. Set Channel
  NRF24_WriteReg(port, pin, RF_CH, channel);

  // CE Enable must be called externally or handled carefully
}

// --- GFSK JAMMING FUNCTIONS ---

// Helper: Write multiple bytes (used for Address and Payload)
void NRF24_WriteRegMulti(GPIO_TypeDef *port, uint16_t pin, uint8_t reg,
                         uint8_t *data, uint16_t size) {
  uint8_t cmd_byte = 0x20 | reg; // Write Command
  if (reg == 0xA0)
    cmd_byte = 0xA0; // Write Payload command (W_TX_PAYLOAD)

  CS_Select(port, pin);
  HAL_SPI_Transmit(NRF_SPI, &cmd_byte, 1, 100);
  HAL_SPI_Transmit(NRF_SPI, data, size, 1000);
  CS_UnSelect(port, pin);
}

// Initialize Module for Packet Flooding (GFSK Jamming)
void NRF24_InitTxJam(GPIO_TypeDef *port, uint16_t pin, uint8_t channel) {
  // 1. Disable Auto Acknowledgement (EN_AA) -> Critical for fast jamming
  NRF24_WriteReg(port, pin, EN_AA, 0x00);

  // 2. Disable Retransmission (SETUP_RETR)
  NRF24_WriteReg(port, pin, SETUP_RETR, 0x00);

  // 3. Set RF Setup: Max Power (0dBm) + 2Mbps (Wider spectral footprint)
  // Bit 3=1 (RF_DR_HIGH=2Mbps), Bit 2+1=11 (0dBm power)
  uint8_t rf_setup = (1 << RF_SETUP_RF_DR_HIGH) | (1 << RF_SETUP_RF_PWR_LOW) |
                     (1 << RF_SETUP_RF_PWR_HIGH);
  NRF24_WriteReg(port, pin, RF_SETUP, rf_setup);

  // 4. Set Channel
  NRF24_WriteReg(port, pin, RF_CH, channel);

  // 5. Config: Power Up, TX Mode, CRC enabled
  // 0x0E = EN_CRC(bit3) + PWR_UP(bit1) + PRIM_RX=0(TX mode)
  NRF24_WriteReg(port, pin, CONFIG, 0x0E);

  // 6. Wait for power-up (1.5ms required)
  HAL_Delay(2);

  // 7. Set dummy TX address (5 bytes, required for TX)
  uint8_t addr[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
  NRF24_WriteRegMulti(port, pin, TX_ADDR, addr, 5);
  NRF24_WriteRegMulti(port, pin, RX_ADDR_P0, addr, 5);
}

// Transmit a garbage payload for jamming
void NRF24_TransmitJam(GPIO_TypeDef *port, uint16_t pin, uint8_t *data) {
  // 1. Flush TX FIFO (clean slate for new packet)
  uint8_t cmd_flush = 0xE1; // FLUSH_TX command
  CS_Select(port, pin);
  HAL_SPI_Transmit(NRF_SPI, &cmd_flush, 1, 100);
  CS_UnSelect(port, pin);

  // 2. Clear status flags (TX_DS, MAX_RT)
  NRF24_WriteReg(port, pin, STATUS, 0x70);

  // 3. Write 32-byte Payload (W_TX_PAYLOAD = 0xA0)
  NRF24_WriteRegMulti(port, pin, 0xA0, data, 32);

  // 4. CE pulse will be handled in main loop for precise timing
}
