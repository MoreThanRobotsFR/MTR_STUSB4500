#ifndef MTR_STUSB4500_H
#define MTR_STUSB4500_H

#include <Arduino.h>
#include <Wire.h>

/**
 * @brief Default I2C address of the STUSB4500
 */
#define STUSB4500_I2C_ADDR 0x28

/**
 * @brief STUSB4500 Register Addresses (ST UM2650)
 */
#define STUSB4500_ALERT_STATUS_REG       0x0B
#define STUSB4500_ALERT_STATUS_MASK_REG  0x0C
#define STUSB4500_PORT_STATUS_0_REG      0x0D
#define STUSB4500_PORT_STATUS_1_REG      0x0E
#define STUSB4500_CMD_CTRL_REG           0x1A
#define STUSB4500_DEVICE_ID_REG          0x2F
#define STUSB4500_TX_HEADER_LOW_REG      0x51
#define STUSB4500_DPM_PDO_NUMB_REG       0x70
#define STUSB4500_DPM_SNK_PDO1_REG       0x85 // 4 bytes (0x85..0x88), little-endian
#define STUSB4500_DPM_SNK_PDO2_REG       0x89 // 4 bytes (0x89..0x8C), little-endian
#define STUSB4500_DPM_SNK_PDO3_REG       0x8D // 4 bytes (0x8D..0x90), little-endian

/**
 * @brief Values used to send a USB PD soft reset (UM2650 section 1.3)
 */
#define STUSB4500_SOFT_RESET             0x0D // written to TX_HEADER_LOW
#define STUSB4500_SEND_COMMAND           0x26 // written to PD_COMMAND_CTRL

// Legacy alias kept for compatibility
#define STUSB4500_PDO_NUMB_REG           STUSB4500_DPM_PDO_NUMB_REG

class MTR_STUSB4500 {
public:
    explicit MTR_STUSB4500(uint8_t i2c_addr = STUSB4500_I2C_ADDR);

    /** Starts I2C. baudrate is in Hz; the STUSB4500 supports 400000 (400 kHz) at most. */
    void init(uint32_t baudrate = 100000);

    bool readRegister(uint8_t reg_addr, uint8_t &data);
    bool writeRegister(uint8_t reg_addr, uint8_t data);
    bool readRegisters(uint8_t reg_addr, uint8_t *buffer, uint8_t length);
    bool writeRegisters(uint8_t reg_addr, const uint8_t *buffer, uint8_t length);

    bool getAlertStatus(uint8_t &status);

    /** Reads PORT_STATUS_1 (0x0E): current connection state. Does not clear the port alert. */
    bool getPortStatus(uint8_t &status);

    /**
     * Reads PORT_STATUS_0 (0x0D): bit 0 is set if an attach transition was detected.
     * Reading this register clears it and acknowledges PORT_STATUS_AL (bit 6 of getAlertStatus()).
     */
    bool readAndClearPortStatus0(uint8_t &status);

    bool sendCommand(uint8_t command);
    bool getDeviceID(uint8_t &device_id);

    /**
     * Sends a USB PD soft reset so that the source negotiates again with the current PDO settings.
     * The setters below do not do this: call them all first, then call renegotiate() once.
     * Returns true if both I2C writes succeeded, not that the source accepted the new contract.
     */
    bool renegotiate();

    /** Sets the number of active sink PDOs (1 to 3) in volatile RAM (0x70). */
    bool setPdoNumber(uint8_t pdo_number);

    /** Reads/writes a raw 32-bit USB-PD Fixed Supply Sink PDO (pdo_index: 1..3). */
    bool readSinkPdo(uint8_t pdo_index, uint32_t &pdo);
    bool writeSinkPdo(uint8_t pdo_index, uint32_t pdo);

    /** Sets voltage in mV (5000..20000 mV) for SNK_PDO2 or SNK_PDO3. Refused if not a multiple of 50 mV. */
    bool setVSinkPdo2(uint16_t voltage_mv);
    bool setVSinkPdo3(uint16_t voltage_mv);

    /** Sets current in mA (0..5000 mA) for SNK_PDO1, SNK_PDO2, or SNK_PDO3. Refused if not a multiple of 10 mA. */
    bool setISinkPdo1(uint16_t current_ma);
    bool setISinkPdo2(uint16_t current_ma);
    bool setISinkPdo3(uint16_t current_ma);

private:
    uint8_t _i2c_addr;
    uint32_t _baudrate;

    static uint8_t pdoBaseRegister(uint8_t pdo_index);
    bool updateSinkPdoVoltage(uint8_t pdo_index, uint16_t voltage_mv);
    bool updateSinkPdoCurrent(uint8_t pdo_index, uint16_t current_ma);
};

#endif // MTR_STUSB4500_H
