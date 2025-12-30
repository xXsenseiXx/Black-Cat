#include "nrf24.h"

// 1. Tell the driver which SPI to use (Assumes SPI1 from CubeMX)
extern SPI_HandleTypeDef hspi1;
#define NRF_SPI &hspi1

// 2. Define Pin Macros for readability
// You said CS is PB0, CE is PB1
#define NRF_CSN_PORT   GPIOB
#define NRF_CSN_PIN    GPIO_PIN_0
#define NRF_CE_PORT    GPIOB
#define NRF_CE_PIN     GPIO_PIN_1

// Helper functions for CSN (Chip Select)
// CSN is Active LOW (Low = Selected, High = Deselected)
void CS_Select(void) {
    HAL_GPIO_WritePin(NRF_CSN_PORT, NRF_CSN_PIN, GPIO_PIN_RESET);
}

void CS_UnSelect(void) {
    HAL_GPIO_WritePin(NRF_CSN_PORT, NRF_CSN_PIN, GPIO_PIN_SET);
}

// Function to enable the Radio (CE Pin)
void CE_Enable(void) {
    HAL_GPIO_WritePin(NRF_CE_PORT, NRF_CE_PIN, GPIO_PIN_SET);
}

void CE_Disable(void) {
    HAL_GPIO_WritePin(NRF_CE_PORT, NRF_CE_PIN, GPIO_PIN_RESET);
}

// --- The Main Function: Read Register ---
// Inputs:  reg (The address of the register, e.g., 0x00 for CONFIG)
// Returns: The byte stored inside that register
uint8_t NRF24_ReadReg(uint8_t reg)
{
    uint8_t data = 0;

    // 1. Select the Slave
    CS_Select();

    // 2. Send the Command
    // Per Page 51, the Read command is 000AAAAA.
    // Since the top 3 bits are 0, the command is just the address number!
    HAL_SPI_Transmit(NRF_SPI, &reg, 1, 100);

    // 3. Read the Data
    // While we send dummy data (0xFF), the nRF sends back the register content
    HAL_SPI_Receive(NRF_SPI, &data, 1, 100);

    // 4. Deselect the Slave
    CS_UnSelect();

    return data;
}
// Write a byte to a register
void NRF24_WriteReg(uint8_t reg, uint8_t data)
{
    uint8_t buf[2];

    // 1. Prepare the Command
    // 0x20 is the W_REGISTER command (Page 51)
    // We "OR" it with the register address to tell the nRF WHERE to write.
    buf[0] = 0x20 | reg;

    // 2. The Data to write
    buf[1] = data;

    // 3. Send over SPI
    CS_Select();
    HAL_SPI_Transmit(NRF_SPI, buf, 2, 1000); // Send Command + Data
    CS_UnSelect();
}
void NRF24_SetChannel(uint8_t ch)
{
    // Write to RF_CH register (Address 0x05)
    NRF24_WriteReg(0x05, ch);
}

void NRF24_Init(void)
{
	CE_Disable();
	uint8_t config_value = (1 << CONFIG_PWR_UP) | (1 << CONFIG_PRIM_RX);
	NRF24_WriteReg(0x00, config_value); // Write 0x35 to RF_CH
    // Ensure pins are in idle state
    CE_Enable();
}

