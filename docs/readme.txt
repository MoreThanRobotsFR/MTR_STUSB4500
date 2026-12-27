# MTR_STUSB4500

Arduino library for the STMicroelectronics STUSB4500 USB PD sink controller.
Register addresses and formats follow ST document UM2650.

Status: tested against a simulated I2C bus only. It has not been tested on a real STUSB4500 yet.

# Before You Start

- Settings are volatile. They are written to the RAM of the chip and lost when it loses power. The library does not write to the non-volatile memory (NVM), so call the setters again at each start.
- Settings are not applied to a source that is already connected until you call `renegotiate()`.
- The I2C clock must not exceed 400 kHz.
- Always check VBUS with a multimeter before connecting a load.

# Functions

Except for the constructor and `init()`, every function returns `true` on success and `false` if an I2C transfer fails or an argument is refused.

1. **Constructor:**
   - `MTR_STUSB4500(uint8_t i2c_addr = STUSB4500_I2C_ADDR)`: Sets the I2C address, `0x28` by default.

2. **Initialization:**
   - `void init(uint32_t baudrate = 100000)`: Starts I2C with the `Wire` library. `baudrate` is in Hz, 400000 at most.

3. **Settings (sink PDOs):**
   - `bool setPdoNumber(uint8_t pdo_number)`: Sets the number of active PDOs, from 1 to 3.
   - `bool setVSinkPdo2(uint16_t voltage_mv)`, `bool setVSinkPdo3(uint16_t voltage_mv)`: Set the voltage in mV, from 5000 to 20000, in steps of 50. PDO1 is fixed at 5 V.
   - `bool setISinkPdo1(uint16_t current_ma)`, `bool setISinkPdo2(uint16_t current_ma)`, `bool setISinkPdo3(uint16_t current_ma)`: Set the current in mA, from 0 to 5000, in steps of 10.
   - A value that is out of range or not a multiple of the step is refused, and nothing is written. For example, `setVSinkPdo2(9025)` returns `false`.
   - Each PDO is a 32-bit little-endian word: PDO1 at `0x85`, PDO2 at `0x89`, PDO3 at `0x8D`. The voltage and current setters read the word, change only their own field, and write it back.

4. **Apply the settings:**
   - `bool renegotiate()`: Sends a USB PD soft reset, so that the source negotiates again with the new settings. It writes `0x0D` to `TX_HEADER_LOW` (`0x51`), then `0x26` to `PD_COMMAND_CTRL` (`0x1A`). If the first write fails, the command is not sent.
   - The setters never call it. Change all the settings first, then call it once.
   - `true` means that both writes succeeded. It does not mean that the source accepted the new contract.

5. **Status:**
   - `bool getAlertStatus(uint8_t &status)`: Reads `ALERT_STATUS_1` (`0x0B`).
   - `bool getPortStatus(uint8_t &status)`: Reads `PORT_STATUS_1` (`0x0E`), the current connection state. It does not clear the port alert.
   - `bool readAndClearPortStatus0(uint8_t &status)`: Reads `PORT_STATUS_0` (`0x0D`). Bit 0 is set if an attach transition was detected. Reading this register clears it and acknowledges the port alert (bit 6 of `getAlertStatus()`).
   - `bool getDeviceID(uint8_t &device_id)`: Reads the device ID (`0x2F`).

6. **Direct access:**
   - `bool sendCommand(uint8_t command)`: Writes to `PD_COMMAND_CTRL` (`0x1A`).
   - `bool readSinkPdo(uint8_t pdo_index, uint32_t &pdo)`, `bool writeSinkPdo(uint8_t pdo_index, uint32_t pdo)`: Read or write a raw 32-bit PDO, from 1 to 3. The content is not checked.
   - `bool readRegister(uint8_t reg_addr, uint8_t &data)`, `bool writeRegister(uint8_t reg_addr, uint8_t data)`: Read or write one register.
   - `bool readRegisters(uint8_t reg_addr, uint8_t *buffer, uint8_t length)`, `bool writeRegisters(uint8_t reg_addr, const uint8_t *buffer, uint8_t length)`: Read or write consecutive registers.

# Example

```cpp
#include <Wire.h>
#include <MTR_STUSB4500.h>

// Create an instance of the STUSB4500 class
MTR_STUSB4500 stusb4500;

void setup() {
  Serial.begin(115200);

  // Initialize the STUSB4500 device
  stusb4500.init();

  // Set the number of sink PDOs to 1
  stusb4500.setPdoNumber(1);

  // Set the voltage value for SNK_PDO1 to 5V
  // can't be set, because is hardcoded to 5V

  // Set the current value for SNK_PDO1 to 1A
  stusb4500.setISinkPdo1(1000);

  // Apply the settings: ask the source to negotiate again, once everything is set
  stusb4500.renegotiate();
}

void loop() {
  // Get the alert status from the STUSB4500
  uint8_t alertStatus;
  if (stusb4500.getAlertStatus(alertStatus)) {
    Serial.print("Alert status: 0x");
    Serial.println(alertStatus, HEX);
  }

  // Get the port status from the STUSB4500
  uint8_t portStatus;
  if (stusb4500.getPortStatus(portStatus)) {
    Serial.print("Port status: 0x");
    Serial.println(portStatus, HEX);
  }

  // Get the device ID from the STUSB4500
  uint8_t deviceID;
  if (stusb4500.getDeviceID(deviceID)) {
    Serial.print("Device ID: 0x");
    Serial.println(deviceID, HEX);
  }

  delay(1000); // Wait for 1 second
}
```
