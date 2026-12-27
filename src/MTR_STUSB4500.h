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
#define STUSB4500_DPM_PDO_NUMB_REG       0x70
#define STUSB4500_DPM_SNK_PDO1_REG       0x85 // 4 bytes (0x85..0x88), little-endian
#define STUSB4500_DPM_SNK_PDO2_REG       0x89 // 4 bytes (0x89..0x8C), little-endian
#define STUSB4500_DPM_SNK_PDO3_REG       0x8D // 4 bytes (0x8D..0x90), little-endian

// Legacy alias kept for compatibility
#define STUSB4500_PDO_NUMB_REG           STUSB4500_DPM_PDO_NUMB_REG

class MTR_STUSB4500 {
public:
    explicit MTR_STUSB4500(uint8_t i2c_addr = STUSB4500_I2C_ADDR);

    void init(uint32_t baudrate = 100000);

    bool readRegister(uint8_t reg_addr, uint8_t &data);
    bool writeRegister(uint8_t reg_addr, uint8_t data);
    bool readRegisters(uint8_t reg_addr, uint8_t *buffer, uint8_t length);
    bool writeRegisters(uint8_t reg_addr, const uint8_t *buffer, uint8_t length);

    bool getAlertStatus(uint8_t &status);
    bool getPortStatus(uint8_t &status);
    bool sendCommand(uint8_t command);
    bool getDeviceID(uint8_t &device_id);

    /** Sets the number of active sink PDOs (1 to 3) in volatile RAM (0x70). */
    bool setPdoNumber(uint8_t pdo_number);

    /** Reads/writes a raw 32-bit USB-PD Fixed Supply Sink PDO (pdo_index: 1..3). */
    bool readSinkPdo(uint8_t pdo_index, uint32_t &pdo);
    bool writeSinkPdo(uint8_t pdo_index, uint32_t pdo);

    /** Sets voltage in mV (5000..20000 mV, 50 mV steps) for SNK_PDO2 or SNK_PDO3. */
    bool setVSinkPdo2(uint16_t voltage_mv);
    bool setVSinkPdo3(uint16_t voltage_mv);

    /** Sets current in mA (0..5000 mA, 10 mA steps) for SNK_PDO1, SNK_PDO2, or SNK_PDO3. */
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
