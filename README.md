> [!WARNING]
> **Warning: the Arduino library has never been tried on a real chip.**
>
> - **Tests:** the library compiles and its tests pass, but only in simulation, on a computer.
> - **Voltage:** changing a PDO profile does not change the voltage of a supply that is already connected. Call `renegotiate()` once all settings are done. A `true` result means that the command was sent, not that the supply accepted it.
>
> Always measure VBUS with a multimeter before connecting a load.

> [!WARNING]
> **Avertissement : bibliothèque Arduino jamais essayée sur une vraie puce.**
>
> - **Tests :** la bibliothèque compile et ses tests passent, mais uniquement en simulation, sur ordinateur.
> - **Tension :** modifier un profil PDO ne change pas la tension d'une alimentation déjà connectée. Appelez `renegotiate()` une fois tous les réglages faits. Un résultat `true` signifie que la commande est partie, pas que l'alimentation l'a acceptée.
>
> Mesurez toujours VBUS au multimètre avant de brancher une charge.

# Explanation of the Functions

1. **Constructor:**
   - `MTR_STUSB4500(uint8_t i2c_addr = STUSB4500_I2C_ADDR)`: Initializes the I2C address with a default value of `0x28`.

2. **Initialization:**
   - `void init(uint32_t baudrate = 100000)`: Initializes the I2C communication using the `Wire` library. `baudrate` is in Hz, 400000 (400 kHz) at most.

3. **Read Register:**
   - `bool readRegister(uint8_t reg_addr, uint8_t &data)`: Reads a byte from the specified register address and stores it in the provided `data` variable. Returns `true` if the read operation is successful.

4. **Write Register:**
   - `bool writeRegister(uint8_t reg_addr, uint8_t data)`: Writes a byte to the specified register address. Returns `true` if the write operation is successful.

5. **Get Alert Status:**
   - `bool getAlertStatus(uint8_t &status)`: Reads the alert status register and stores the value in the `status` variable. Returns `true` if the read operation is successful.

6. **Get Port Status:**
   - `bool getPortStatus(uint8_t &status)`: Reads the `PORT_STATUS_1` (`0x0E`) register and stores the value in `status`. Does not clear the port alert. Returns `true` if the read operation is successful.
   - `bool readAndClearPortStatus0(uint8_t &status)`: Reads the `PORT_STATUS_0` (`0x0D`) register, which clears it and acknowledges the port alert (bit 6 of `getAlertStatus()`).

7. **Send Command:**
   - `bool sendCommand(uint8_t command)`: Writes a command to the command control register. Returns `true` if the write operation is successful.

8. **Get Device ID:**
   - `bool getDeviceID(uint8_t &device_id)`: Reads the device ID register and stores the value in the `device_id` variable. Returns `true` if the read operation is successful.

9. **Set PDO Number:**
   - `bool setPdoNumber(uint8_t pdo_number)`: Writes the number of sink PDOs to the corresponding register. Returns `true` if the write operation is successful.

10. **Set Voltage and Current for Sink PDOs (volatile RAM, UM2650 32-bit little-endian PDO format):**
    - `bool setVSinkPdo2(uint16_t voltage_mv)`, `bool setVSinkPdo3(uint16_t voltage_mv)`: Read-modify-write the 32-bit Fixed Supply Sink PDO registers (`0x89..0x8C` for PDO2, `0x8D..0x90` for PDO3) with voltage in mV (`5000..20000 mV`, 50 mV steps in bits 19:10; PDO1 is fixed at 5V).
    - `bool setISinkPdo1(uint16_t current_ma)`, `bool setISinkPdo2(uint16_t current_ma)`, `bool setISinkPdo3(uint16_t current_ma)`: Read-modify-write the current field (`0..5000 mA`, 10 mA steps in bits 9:0) for PDO1 (`0x85..0x88`), PDO2 (`0x89..0x8C`), and PDO3 (`0x8D..0x90`).
    - Values that are out of range or not a multiple of the step are refused: the function returns `false` and writes nothing.
    - Note: these registers are volatile (RAM). NVM flashing is not yet implemented in this library; always verify VBUS with a multimeter before connecting a load.

11. **Apply the settings:**
    - `bool renegotiate()`: Sends a USB PD soft reset so that the source negotiates again with the new settings. The setters do not do this: call them all first, then call `renegotiate()` once. `true` means that both I2C writes succeeded, not that the source accepted the new contract.

The library is tested against a simulated I2C bus. It has not been tested on a real STUSB4500 yet.

This implementation makes the library compatible with the Arduino platform and encapsulates the functionality in a clean, object-oriented interface, including the necessary register addresses and detailed function explanations.

# Example Use Case

The example sketch provided demonstrates how to initialize the STUSB4500 device, set the number of sink PDOs, configure the voltage and current values for the sink PDOs, and read the alert status, port status, and device ID periodically. The sketch uses the `MTR_STUSB4500` library to interact with the STUSB4500 device over I2C.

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