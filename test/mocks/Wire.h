#ifndef WIRE_H
#define WIRE_H

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <vector>

struct TwoWireTxLog {
    enum Type { BEGIN_TX, WRITE, END_TX, REQUEST_FROM, SET_CLOCK, BEGIN };
    Type type;
    uint8_t addr = 0;
    uint8_t reg = 0;
    std::vector<uint8_t> data;
    bool sendStop = true;
    uint8_t reqLen = 0;
    uint32_t clockHz = 0;
};

class TwoWire {
public:
    uint8_t regs[256] = {};
    uint8_t lastEndTxStatus = 0;
    int forceWriteEndTxStatus = 0;
    int forceWriteFailReg = -1; // >=0 : NACK seulement pour les écritures vers ce registre
    int forceReadEndTxStatus = 0;
    int forceShortRead = -1; // >=0 overrides received byte count
    uint32_t clockHz = 0;
    bool begun = false;
    std::vector<TwoWireTxLog> log;

    void reset() {
        std::memset(regs, 0, sizeof(regs));
        lastEndTxStatus = 0;
        forceWriteEndTxStatus = 0;
        forceWriteFailReg = -1;
        forceReadEndTxStatus = 0;
        forceShortRead = -1;
        clockHz = 0;
        begun = false;
        log.clear();
        txBuf.clear();
        rxBuf.clear();
        rxPos = 0;
        activeAddr = 0;
        activeReg = 0;
    }

    void begin() {
        begun = true;
        TwoWireTxLog e;
        e.type = TwoWireTxLog::BEGIN;
        log.push_back(e);
    }

    void setClock(uint32_t hz) {
        clockHz = hz;
        TwoWireTxLog e;
        e.type = TwoWireTxLog::SET_CLOCK;
        e.clockHz = hz;
        log.push_back(e);
    }

    void beginTransmission(uint8_t address) {
        activeAddr = address;
        txBuf.clear();
        TwoWireTxLog e;
        e.type = TwoWireTxLog::BEGIN_TX;
        e.addr = address;
        log.push_back(e);
    }

    size_t write(uint8_t value) {
        txBuf.push_back(value);
        return 1;
    }

    uint8_t endTransmission(bool sendStop = true) {
        TwoWireTxLog e;
        e.type = TwoWireTxLog::END_TX;
        e.addr = activeAddr;
        e.sendStop = sendStop;
        e.data = txBuf;

        if (!sendStop) {
            if (!txBuf.empty()) {
                activeReg = txBuf[0];
                e.reg = activeReg;
            }
            log.push_back(e);
            if (forceReadEndTxStatus != 0) {
                lastEndTxStatus = static_cast<uint8_t>(forceReadEndTxStatus);
                return lastEndTxStatus;
            }
            lastEndTxStatus = 0;
            return 0;
        }

        if (!txBuf.empty()) {
            activeReg = txBuf[0];
            e.reg = activeReg;
        }
        log.push_back(e);
        if (forceWriteEndTxStatus != 0) {
            lastEndTxStatus = static_cast<uint8_t>(forceWriteEndTxStatus);
            return lastEndTxStatus;
        }
        if (forceWriteFailReg >= 0 && !txBuf.empty() && activeReg == forceWriteFailReg) {
            lastEndTxStatus = 3;
            return lastEndTxStatus;
        }
        for (size_t i = 1; i < txBuf.size(); ++i) {
            uint8_t r = static_cast<uint8_t>(activeReg + (i - 1));
            regs[r] = txBuf[i];
        }
        lastEndTxStatus = 0;
        return 0;
    }

    uint8_t requestFrom(uint8_t address, uint8_t quantity) {
        TwoWireTxLog e;
        e.type = TwoWireTxLog::REQUEST_FROM;
        e.addr = address;
        e.reg = activeReg;
        e.reqLen = quantity;
        log.push_back(e);

        rxBuf.clear();
        rxPos = 0;
        uint8_t count = (forceShortRead >= 0) ? static_cast<uint8_t>(forceShortRead) : quantity;
        if (count > quantity) count = quantity;
        for (uint8_t i = 0; i < count; ++i) {
            rxBuf.push_back(regs[static_cast<uint8_t>(activeReg + i)]);
        }
        return count;
    }

    int read() {
        if (rxPos >= rxBuf.size()) return -1;
        return rxBuf[rxPos++];
    }

private:
    uint8_t activeAddr = 0;
    uint8_t activeReg = 0;
    std::vector<uint8_t> txBuf;
    std::vector<uint8_t> rxBuf;
    size_t rxPos = 0;
};

inline TwoWire Wire;

#endif // WIRE_H
