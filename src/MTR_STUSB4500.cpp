#include "MTR_STUSB4500.h"

namespace {
constexpr uint32_t PDO_CURRENT_MASK = 0x000003FFUL; // bits 9:0  (10 mA / LSB)
constexpr uint32_t PDO_VOLTAGE_MASK = 0x000FFC00UL; // bits 19:10 (50 mV / LSB)
constexpr uint8_t  PDO_VOLTAGE_SHIFT = 10;
constexpr uint16_t VOLTAGE_STEP_MV = 50;
constexpr uint16_t CURRENT_STEP_MA = 10;
constexpr uint16_t MIN_VOLTAGE_MV = 5000;
constexpr uint16_t MAX_VOLTAGE_MV = 20000;
constexpr uint16_t MAX_CURRENT_MA = 5000;
}

MTR_STUSB4500::MTR_STUSB4500(uint8_t i2c_addr) : _i2c_addr(i2c_addr), _baudrate(100000) {}

void MTR_STUSB4500::init(uint32_t baudrate) {
    _baudrate = baudrate;
    Wire.begin();
    Wire.setClock(_baudrate);
}

bool MTR_STUSB4500::readRegister(uint8_t reg_addr, uint8_t &data) {
    return readRegisters(reg_addr, &data, 1);
}

bool MTR_STUSB4500::writeRegister(uint8_t reg_addr, uint8_t data) {
    return writeRegisters(reg_addr, &data, 1);
}

bool MTR_STUSB4500::readRegisters(uint8_t reg_addr, uint8_t *buffer, uint8_t length) {
    if (!buffer || length == 0) {
        return false;
    }
    Wire.beginTransmission(_i2c_addr);
    Wire.write(reg_addr);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    uint8_t received = Wire.requestFrom(_i2c_addr, length);
    if (received < length) {
        return false;
    }
    for (uint8_t i = 0; i < length; ++i) {
        buffer[i] = static_cast<uint8_t>(Wire.read());
    }
    return true;
}

bool MTR_STUSB4500::writeRegisters(uint8_t reg_addr, const uint8_t *buffer, uint8_t length) {
    if (!buffer || length == 0) {
        return false;
    }
    Wire.beginTransmission(_i2c_addr);
    Wire.write(reg_addr);
    for (uint8_t i = 0; i < length; ++i) {
        Wire.write(buffer[i]);
    }
    return (Wire.endTransmission() == 0);
}

bool MTR_STUSB4500::getAlertStatus(uint8_t &status) {
    return readRegister(STUSB4500_ALERT_STATUS_REG, status);
}

bool MTR_STUSB4500::getPortStatus(uint8_t &status) {
    return readRegister(STUSB4500_PORT_STATUS_1_REG, status);
}

bool MTR_STUSB4500::readAndClearPortStatus0(uint8_t &status) {
    return readRegister(STUSB4500_PORT_STATUS_0_REG, status);
}

bool MTR_STUSB4500::sendCommand(uint8_t command) {
    return writeRegister(STUSB4500_CMD_CTRL_REG, command);
}

bool MTR_STUSB4500::getDeviceID(uint8_t &device_id) {
    return readRegister(STUSB4500_DEVICE_ID_REG, device_id);
}

bool MTR_STUSB4500::renegotiate() {
    return writeRegister(STUSB4500_TX_HEADER_LOW_REG, STUSB4500_SOFT_RESET)
        && sendCommand(STUSB4500_SEND_COMMAND);
}

bool MTR_STUSB4500::setPdoNumber(uint8_t pdo_number) {
    if (pdo_number < 1 || pdo_number > 3) {
        return false;
    }
    return writeRegister(STUSB4500_DPM_PDO_NUMB_REG, pdo_number);
}

uint8_t MTR_STUSB4500::pdoBaseRegister(uint8_t pdo_index) {
    switch (pdo_index) {
        case 1: return STUSB4500_DPM_SNK_PDO1_REG;
        case 2: return STUSB4500_DPM_SNK_PDO2_REG;
        case 3: return STUSB4500_DPM_SNK_PDO3_REG;
        default: return 0;
    }
}

bool MTR_STUSB4500::readSinkPdo(uint8_t pdo_index, uint32_t &pdo) {
    uint8_t reg = pdoBaseRegister(pdo_index);
    if (reg == 0) {
        return false;
    }
    uint8_t raw[4];
    if (!readRegisters(reg, raw, 4)) {
        return false;
    }
    pdo = static_cast<uint32_t>(raw[0])
        | (static_cast<uint32_t>(raw[1]) << 8)
        | (static_cast<uint32_t>(raw[2]) << 16)
        | (static_cast<uint32_t>(raw[3]) << 24);
    return true;
}

bool MTR_STUSB4500::writeSinkPdo(uint8_t pdo_index, uint32_t pdo) {
    uint8_t reg = pdoBaseRegister(pdo_index);
    if (reg == 0) {
        return false;
    }
    uint8_t raw[4] = {
        static_cast<uint8_t>(pdo & 0xFF),
        static_cast<uint8_t>((pdo >> 8) & 0xFF),
        static_cast<uint8_t>((pdo >> 16) & 0xFF),
        static_cast<uint8_t>((pdo >> 24) & 0xFF),
    };
    return writeRegisters(reg, raw, 4);
}

bool MTR_STUSB4500::updateSinkPdoVoltage(uint8_t pdo_index, uint16_t voltage_mv) {
    if (pdo_index < 2 || pdo_index > 3) {
        return false;
    }
    if (voltage_mv < MIN_VOLTAGE_MV || voltage_mv > MAX_VOLTAGE_MV || voltage_mv % VOLTAGE_STEP_MV != 0) {
        return false;
    }
    uint32_t pdo = 0;
    if (!readSinkPdo(pdo_index, pdo)) {
        return false;
    }
    uint32_t steps = static_cast<uint32_t>(voltage_mv / VOLTAGE_STEP_MV);
    pdo = (pdo & ~PDO_VOLTAGE_MASK) | ((steps << PDO_VOLTAGE_SHIFT) & PDO_VOLTAGE_MASK);
    return writeSinkPdo(pdo_index, pdo);
}

bool MTR_STUSB4500::updateSinkPdoCurrent(uint8_t pdo_index, uint16_t current_ma) {
    if (pdo_index < 1 || pdo_index > 3) {
        return false;
    }
    if (current_ma > MAX_CURRENT_MA || current_ma % CURRENT_STEP_MA != 0) {
        return false;
    }
    uint32_t pdo = 0;
    if (!readSinkPdo(pdo_index, pdo)) {
        return false;
    }
    uint32_t steps = static_cast<uint32_t>(current_ma / CURRENT_STEP_MA);
    pdo = (pdo & ~PDO_CURRENT_MASK) | (steps & PDO_CURRENT_MASK);
    return writeSinkPdo(pdo_index, pdo);
}

bool MTR_STUSB4500::setVSinkPdo2(uint16_t voltage_mv) {
    return updateSinkPdoVoltage(2, voltage_mv);
}

bool MTR_STUSB4500::setVSinkPdo3(uint16_t voltage_mv) {
    return updateSinkPdoVoltage(3, voltage_mv);
}

bool MTR_STUSB4500::setISinkPdo1(uint16_t current_ma) {
    return updateSinkPdoCurrent(1, current_ma);
}

bool MTR_STUSB4500::setISinkPdo2(uint16_t current_ma) {
    return updateSinkPdoCurrent(2, current_ma);
}

bool MTR_STUSB4500::setISinkPdo3(uint16_t current_ma) {
    return updateSinkPdoCurrent(3, current_ma);
}
