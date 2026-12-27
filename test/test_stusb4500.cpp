#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include "MTR_STUSB4500.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(bool cond, const char* name, const char* detail = nullptr) {
    if (cond) {
        ++g_pass;
        std::printf("OK   %s\n", name);
    } else {
        ++g_fail;
        if (detail) {
            std::printf("FAIL %s — %s\n", name, detail);
        } else {
            std::printf("FAIL %s\n", name);
        }
    }
}

static void check_eq_u32(uint32_t got, uint32_t want, const char* name) {
    if (got == want) {
        ++g_pass;
        std::printf("OK   %s\n", name);
    } else {
        ++g_fail;
        std::printf("FAIL %s — obtenu 0x%08X attendu 0x%08X\n", name, got, want);
    }
}

static void check_eq_u8(uint8_t got, uint8_t want, const char* name) {
    if (got == want) {
        ++g_pass;
        std::printf("OK   %s\n", name);
    } else {
        ++g_fail;
        std::printf("FAIL %s — obtenu 0x%02X attendu 0x%02X\n", name, got, want);
    }
}

// Charge les valeurs NVM par défaut tirées d'UM2650 Rev 3 (§3.60-3.72, pp. 36-39)
static void load_um2650_nvm_defaults() {
    Wire.reset();
    Wire.regs[0x2F] = 0x25; // Device_ID (§3.27, p. 28)
    Wire.regs[0x70] = 0x03; // DPM_PDO_NUMB (§3.60, p. 36)
    // PDO1: 0x85..0x88 = 0x64, 0x90, 0x01, 0x04 -> 0x04019064 (5V, 1A, USB Comm=1)
    Wire.regs[0x85] = 0x64;
    Wire.regs[0x86] = 0x90;
    Wire.regs[0x87] = 0x01;
    Wire.regs[0x88] = 0x04;
    // PDO2: 0x89..0x8C = 0x96, 0xB0, 0x04, 0x00 -> 0x0004B096 (15V, 1.5A)
    Wire.regs[0x89] = 0x96;
    Wire.regs[0x8A] = 0xB0;
    Wire.regs[0x8B] = 0x04;
    Wire.regs[0x8C] = 0x00;
    // PDO3: 0x8D..0x90 = 0x64, 0x40, 0x06, 0x00 -> 0x00064064 (20V, 1A)
    Wire.regs[0x8D] = 0x64;
    Wire.regs[0x8E] = 0x40;
    Wire.regs[0x8F] = 0x06;
    Wire.regs[0x90] = 0x00;
}

// Écritures I2C tentées (registre + données), dans l'ordre
static std::vector<std::vector<uint8_t>> attempted_writes() {
    std::vector<std::vector<uint8_t>> out;
    for (const auto& e : Wire.log) {
        if (e.type == TwoWireTxLog::END_TX && e.sendStop) out.push_back(e.data);
    }
    return out;
}

int main() {
    // 1. Adresse I2C et carte des registres (DS12499 Table 12 p.17, UM2650 Table 5 pp.6-8)
    check_eq_u8(STUSB4500_I2C_ADDR, 0x28, "I2C addr 0x28 (DS12499 Table 12 p.17)");
    check_eq_u8(STUSB4500_ALERT_STATUS_REG, 0x0B, "REG ALERT_STATUS_1 0x0B (UM2650 §3.6 p.11)");
    check_eq_u8(STUSB4500_ALERT_STATUS_MASK_REG, 0x0C, "REG ALERT_STATUS_1_MASK 0x0C (UM2650 §3.7 p.12)");
    check_eq_u8(STUSB4500_PORT_STATUS_0_REG, 0x0D, "REG PORT_STATUS_0 0x0D (UM2650 §3.8 p.12)");
    check_eq_u8(STUSB4500_PORT_STATUS_1_REG, 0x0E, "REG PORT_STATUS_1 0x0E (UM2650 §3.9 p.14)");
    check_eq_u8(STUSB4500_CMD_CTRL_REG, 0x1A, "REG PD_COMMAND_CTRL 0x1A (UM2650 §3.18 p.22)");
    check_eq_u8(STUSB4500_DEVICE_ID_REG, 0x2F, "REG Device_ID 0x2F (UM2650 §3.27 p.28)");
    check_eq_u8(STUSB4500_DPM_PDO_NUMB_REG, 0x70, "REG DPM_PDO_NUMB 0x70 (UM2650 §3.60 p.36)");
    check_eq_u8(STUSB4500_DPM_SNK_PDO1_REG, 0x85, "REG DPM_SNK_PDO1 0x85 (UM2650 §3.61 p.36)");
    check_eq_u8(STUSB4500_DPM_SNK_PDO2_REG, 0x89, "REG DPM_SNK_PDO2 0x89 (UM2650 §3.65 p.37)");
    check_eq_u8(STUSB4500_DPM_SNK_PDO3_REG, 0x8D, "REG DPM_SNK_PDO3 0x8D (UM2650 §3.69 p.38)");

    // 2. init() et méthodes de lecture de statut / Device ID
    load_um2650_nvm_defaults();
    MTR_STUSB4500 dev;
    dev.init(400000);
    check(Wire.begun && Wire.clockHz == 400000, "init(400000) appelle Wire.begin/setClock");

    uint8_t val = 0;
    Wire.regs[0x0B] = 0x42;
    check(dev.getAlertStatus(val) && val == 0x42, "getAlertStatus lit 0x0B");
    Wire.regs[0x0E] = 0x21;
    check(dev.getPortStatus(val) && val == 0x21, "getPortStatus lit 0x0E (PORT_STATUS_1)");
    check(dev.getDeviceID(val) && val == 0x25, "getDeviceID lit 0x2F == 0x25");
    check(dev.sendCommand(0x26) && Wire.regs[0x1A] == 0x26, "sendCommand(0x26) écrit dans 0x1A");

    // 3. Adresse I2C personnalisée (0x29..0x2B, DS12499 p.17)
    Wire.reset();
    MTR_STUSB4500 dev29(0x29);
    dev29.writeRegister(0x70, 2);
    bool seenAddr29 = false;
    for (const auto& e : Wire.log) {
        if (e.type == TwoWireTxLog::BEGIN_TX && e.addr == 0x29) seenAddr29 = true;
    }
    check(seenAddr29 && Wire.regs[0x70] == 2, "adresse I2C personnalisée 0x29 transmise");

    // 4. Lecture little-endian des PDO NVM par défaut (UM2650 pp. 36-39)
    load_um2650_nvm_defaults();
    uint32_t pdo = 0;
    check(dev.readSinkPdo(1, pdo), "readSinkPdo(1) OK");
    check_eq_u32(pdo, 0x04019064UL, "PDO1 NVM défaut little-endian = 0x04019064 (5V, 1A, B26=1)");
    check(dev.readSinkPdo(2, pdo), "readSinkPdo(2) OK");
    check_eq_u32(pdo, 0x0004B096UL, "PDO2 NVM défaut little-endian = 0x0004B096 (15V, 1.5A)");
    check(dev.readSinkPdo(3, pdo), "readSinkPdo(3) OK");
    check_eq_u32(pdo, 0x00064064UL, "PDO3 NVM défaut little-endian = 0x00064064 (20V, 1A)");

    // 5. writeSinkPdo ordre des octets (little-endian) et indices hors bornes
    load_um2650_nvm_defaults();
    check(dev.writeSinkPdo(2, 0x2A3B4C5DUL), "writeSinkPdo(2, 0x2A3B4C5D)");
    check_eq_u8(Wire.regs[0x89], 0x5D, "PDO2 byte 0 (LSB) @ 0x89");
    check_eq_u8(Wire.regs[0x8A], 0x4C, "PDO2 byte 1 @ 0x8A");
    check_eq_u8(Wire.regs[0x8B], 0x3B, "PDO2 byte 2 @ 0x8B");
    check_eq_u8(Wire.regs[0x8C], 0x2A, "PDO2 byte 3 (MSB) @ 0x8C");
    check(!dev.readSinkPdo(0, pdo), "readSinkPdo(0) refusé");
    check(!dev.readSinkPdo(4, pdo), "readSinkPdo(4) refusé");
    check(!dev.writeSinkPdo(0, 0), "writeSinkPdo(0) refusé");
    check(!dev.writeSinkPdo(4, 0), "writeSinkPdo(4) refusé");

    // 6. setPdoNumber : bornes 1..3 (UM2650 §3.60 p.36)
    load_um2650_nvm_defaults();
    check(!dev.setPdoNumber(0), "setPdoNumber(0) refusé");
    check(!dev.setPdoNumber(4), "setPdoNumber(4) refusé");
    check(!dev.setPdoNumber(255), "setPdoNumber(255) refusé");
    check(dev.setPdoNumber(1) && Wire.regs[0x70] == 1, "setPdoNumber(1) écrit 1 @ 0x70");
    check(dev.setPdoNumber(2) && Wire.regs[0x70] == 2, "setPdoNumber(2) écrit 2 @ 0x70");
    check(dev.setPdoNumber(3) && Wire.regs[0x70] == 3, "setPdoNumber(3) écrit 3 @ 0x70");

    // 7. Encodage tension PDO2/PDO3 (50 mV/LSB, bits 19:10, UM2650 Table 2 p.3)
    // Préservation des bits hauts (B31..20) et du courant (B9..0)
    load_um2650_nvm_defaults();
    // Place un motif de contrôle dans B31..20 et B9..0 de PDO2
    const uint32_t pdo2_seed = 0x1A500000UL | (300U << 10) | 150U;
    dev.writeSinkPdo(2, pdo2_seed);
    // 9000 mV -> 9000/50 = 180 = 0x0B4 << 10 = 0x0002D000
    check(dev.setVSinkPdo2(9000), "setVSinkPdo2(9000)");
    dev.readSinkPdo(2, pdo);
    check_eq_u32(pdo, 0x1A500000UL | (180U << 10) | 150U, "PDO2 9V préserve B31..20 et B9..0");
    // 5000 mV (borne min) -> 100 << 10
    check(dev.setVSinkPdo2(5000), "setVSinkPdo2(5000) borne min");
    dev.readSinkPdo(2, pdo);
    check_eq_u32((pdo >> 10) & 0x3FFU, 100U, "PDO2 5V = 100 * 50mV");
    // 20000 mV (borne max) -> 400 << 10
    check(dev.setVSinkPdo3(20000), "setVSinkPdo3(20000) borne max");
    dev.readSinkPdo(3, pdo);
    check_eq_u32((pdo >> 10) & 0x3FFU, 400U, "PDO3 20V = 400 * 50mV");
    // 12000 mV -> 240 << 10
    check(dev.setVSinkPdo3(12000), "setVSinkPdo3(12000)");
    dev.readSinkPdo(3, pdo);
    check_eq_u32((pdo >> 10) & 0x3FFU, 240U, "PDO3 12V = 240 * 50mV");
    // Hors bornes tension
    check(!dev.setVSinkPdo2(4999), "setVSinkPdo2(4999) refusé");
    check(!dev.setVSinkPdo2(20001), "setVSinkPdo2(20001) refusé");
    check(!dev.setVSinkPdo3(4950), "setVSinkPdo3(4950) refusé");
    check(!dev.setVSinkPdo3(20050), "setVSinkPdo3(20050) refusé");

    // Non-multiple de 50 mV (B19..10 en pas de 50 mV, UM2650 Table 2 p.3) : refusé, sans écriture
    load_um2650_nvm_defaults();
    check(!dev.setVSinkPdo2(9025), "setVSinkPdo2(9025) refusé");
    check(!dev.setVSinkPdo2(5001), "setVSinkPdo2(5001) refusé");
    check(!dev.setVSinkPdo3(12049), "setVSinkPdo3(12049) refusé");
    check(!dev.setVSinkPdo3(19999), "setVSinkPdo3(19999) refusé");
    check(attempted_writes().empty(), "tension hors pas : aucune écriture I2C");
    check(dev.setVSinkPdo2(9050), "setVSinkPdo2(9050) accepté");
    dev.readSinkPdo(2, pdo);
    check_eq_u32((pdo >> 10) & 0x3FFU, 181U, "PDO2 9,05V = 181 * 50mV");

    // 8. Encodage courant PDO1/PDO2/PDO3 (10 mA/LSB, bits 9:0, UM2650 Table 2 p.3)
    load_um2650_nvm_defaults();
    check(dev.setISinkPdo1(0), "setISinkPdo1(0) borne min");
    dev.readSinkPdo(1, pdo);
    check_eq_u32(pdo, 0x04019000UL, "PDO1 0 mA préserve 5V et B26");

    check(dev.setISinkPdo1(3000), "setISinkPdo1(3000)");
    dev.readSinkPdo(1, pdo);
    check_eq_u32(pdo, 0x04019000UL | 300U, "PDO1 3A = 300 * 10mA, préserve 5V et B26");

    check(dev.setISinkPdo2(1500), "setISinkPdo2(1500)");
    dev.readSinkPdo(2, pdo);
    check_eq_u32(pdo & 0x3FFU, 150U, "PDO2 1.5A = 150 * 10mA");

    check(dev.setISinkPdo3(5000), "setISinkPdo3(5000) borne max");
    dev.readSinkPdo(3, pdo);
    check_eq_u32(pdo, 0x00064000UL | 500U, "PDO3 5A = 500 * 10mA, préserve 20V");

    check(!dev.setISinkPdo1(5001), "setISinkPdo1(5001) refusé");
    check(!dev.setISinkPdo2(5010), "setISinkPdo2(5010) refusé");
    check(!dev.setISinkPdo3(6000), "setISinkPdo3(6000) refusé");

    // Non-multiple de 10 mA (B9..0 en pas de 10 mA, UM2650 Table 2 p.3) : refusé, sans écriture
    load_um2650_nvm_defaults();
    check(!dev.setISinkPdo1(1), "setISinkPdo1(1) refusé");
    check(!dev.setISinkPdo2(1509), "setISinkPdo2(1509) refusé");
    check(!dev.setISinkPdo3(4999), "setISinkPdo3(4999) refusé");
    check(attempted_writes().empty(), "courant hors pas : aucune écriture I2C");
    check(dev.setISinkPdo2(1510), "setISinkPdo2(1510) accepté");
    dev.readSinkPdo(2, pdo);
    check_eq_u32(pdo & 0x3FFU, 151U, "PDO2 1,51A = 151 * 10mA");

    // 9. Erreurs I2C et paramètres invalides
    load_um2650_nvm_defaults();
    uint8_t dummy[4] = {};
    check(!dev.readRegisters(0x85, nullptr, 4), "readRegisters nullptr refusé");
    check(!dev.readRegisters(0x85, dummy, 0), "readRegisters length=0 refusé");
    check(!dev.writeRegisters(0x85, nullptr, 4), "writeRegisters nullptr refusé");
    check(!dev.writeRegisters(0x85, dummy, 0), "writeRegisters length=0 refusé");

    Wire.forceReadEndTxStatus = 2; // NACK adresse
    check(!dev.readSinkPdo(2, pdo), "readSinkPdo échoue sur NACK endTransmission(false)");
    check(!dev.setVSinkPdo2(9000), "setVSinkPdo2 échoue si lecture I2C échoue");
    Wire.forceReadEndTxStatus = 0;

    Wire.forceShortRead = 3; // seulement 3 octets sur 4 reçus
    check(!dev.readSinkPdo(2, pdo), "readSinkPdo échoue sur lecture courte (3/4 octets)");
    Wire.forceShortRead = -1;

    Wire.forceWriteEndTxStatus = 3; // NACK donnée en écriture
    check(!dev.writeSinkPdo(2, 0x0002D096UL), "writeSinkPdo échoue sur NACK écriture");
    check(!dev.setPdoNumber(2), "setPdoNumber échoue sur NACK écriture");
    check(!dev.setISinkPdo1(1000), "setISinkPdo1 échoue sur NACK écriture");
    Wire.forceWriteEndTxStatus = 0;

    // 10. Renégociation : SOFT_RESET (UM2650 §1.3 p.2-3, §1.5 p.3)
    check_eq_u8(STUSB4500_TX_HEADER_LOW_REG, 0x51, "REG TX_HEADER_LOW 0x51 (UM2650 §3.58 p.36)");
    load_um2650_nvm_defaults();
    using Writes = std::vector<std::vector<uint8_t>>;
    check(dev.renegotiate(), "renegotiate() OK");
    check(attempted_writes() == Writes{{0x51, 0x0D}, {0x1A, 0x26}}, "renegotiate() écrit 0x0D @ 0x51 puis 0x26 @ 0x1A, rien d'autre");

    load_um2650_nvm_defaults();
    Wire.forceWriteFailReg = 0x51;
    check(!dev.renegotiate(), "renegotiate() échoue si l'écriture de 0x51 échoue");
    check(attempted_writes() == Writes{{0x51, 0x0D}}, "renegotiate() n'envoie pas la commande si 0x51 échoue");

    load_um2650_nvm_defaults();
    Wire.forceWriteFailReg = 0x1A;
    check(!dev.renegotiate(), "renegotiate() échoue si l'écriture de 0x1A échoue");
    check(attempted_writes() == Writes{{0x51, 0x0D}, {0x1A, 0x26}}, "renegotiate() ne réessaie pas après l'échec de 0x1A");

    load_um2650_nvm_defaults();
    check(dev.setPdoNumber(3) && dev.setVSinkPdo2(9000) && dev.setVSinkPdo3(12000)
        && dev.setISinkPdo1(1000) && dev.setISinkPdo2(1500) && dev.setISinkPdo3(2000), "tous les réglages OK");
    bool commandSent = false;
    for (const auto& w : attempted_writes()) {
        if (w[0] == 0x51 || w[0] == 0x1A) commandSent = true;
    }
    check(!commandSent, "les set... ne renégocient pas d'eux-mêmes");

    // 11. PORT_STATUS_0 : lecture qui acquitte PORT_STATUS_AL (UM2650 Table 4 p.5, §3.8 p.12-13)
    load_um2650_nvm_defaults();
    Wire.regs[0x0D] = 0x01; // ATTACH_TRANS
    Wire.regs[0x0E] = 0x21; // valeur différente : détecte une confusion de registre
    check(dev.readAndClearPortStatus0(val) && val == 0x01, "readAndClearPortStatus0 lit 0x0D");
    bool only0D = true;
    for (const auto& e : Wire.log) {
        if (e.type == TwoWireTxLog::REQUEST_FROM && (e.reg != 0x0D || e.reqLen != 1)) only0D = false;
    }
    check(only0D && attempted_writes().empty(), "readAndClearPortStatus0 ne lit que 0x0D et n'écrit rien");
    Wire.forceReadEndTxStatus = 2;
    check(!dev.readAndClearPortStatus0(val), "readAndClearPortStatus0 échoue sur NACK");
    Wire.forceReadEndTxStatus = 0;

    // 12. Fréquence I2C par défaut, sous le maximum de 400 kHz de la puce
    Wire.reset();
    dev.init();
    check(Wire.clockHz == 100000, "init() utilise 100 kHz par défaut");

    std::printf("\nBILAN: %d OK, %d FAIL (total %d)\n", g_pass, g_fail, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
