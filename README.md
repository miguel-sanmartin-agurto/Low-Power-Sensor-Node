# Ultra-Low Power BLE Sensor Node (ATtiny1616)

A compact, battery-powered IoT sensor node designed for home security and environmental monitoring. This device measures atmospheric data and transmits it via Bluetooth Low Energy (BLE), utilizing deep sleep modes to maximize battery life on a single LIR2032 coin cell.

![PCB Front Render](Low-Power-Sensor-Node_3D_f.jpg)
*(Front view showing component density and layout)*

![PCB Back Render](Low-Power-Sensor-Node_3D_b.jpg)
*(Back view showing LIR2032 holder and thermal relief strategy)*

## 🚀 Key Features

* **Core:** Microchip **ATtiny1616** (20MHz, 16KB Flash, 2KB SRAM) configured via UPDI.
* **Connectivity:** **HM-10 (CC2541)** Bluetooth Low Energy module for wireless data transmission.
* **Sensing:** Bosch **BME280** sensor for precise Temperature, Humidity, and Pressure readings.
* **Power Management:**
    * Powered by a rechargeable **LIR2032** Li-Ion coin cell.
    * **USB-C Charging:** Integrated **MCP73831** charge controller.
    * **Regulation:** Ultra-low quiescent current LDO (**MCP1700**) ensuring 3.3V stability.
    * **Protection:** P-Channel MOSFET (**Si2319**) for reverse polarity protection and power path switching (USB vs. Battery priority).
* **Efficiency:** Power gating for the BLE module via a dedicated MOSFET/Enable pin to achieve minimal sleep current.

## 🛠️ Technical Specifications

| Parameter | Value |
| :--- | :--- |
| **Input Voltage** | 5V (via USB-C) or 3.6V-4.2V (Battery) |
| **Operating Voltage** | 3.3V (Regulated) |
| **Charge Current** | ~40mA (Configured for LIR2032 safety) |
| **Communication** | UART (BLE) & I2C (Sensor) |
| **PCB Dimensions** | 29mm x 38.5mm |
| **Layers** | 2-Layer (1oz Copper) |

## ⚡ Circuit Description

### 1. Power Path & Charging
The system is powered via a USB-C connector. An **MCP73831** manages the charging cycle for the LIR2032 battery. A logic circuit using a P-MOSFET and a Schottky diode automatically switches the load between USB power (when available) and Battery power, ensuring the battery is not drained when plugged in.

### 2. Microcontroller & Logic
The **ATtiny1616** acts as the central processing unit. It communicates with the BME280 via I2C (Pins PA1/PA2) and the HM-10 via UART (Pins PA6/PA7). The MCU manages the system's power states, waking up periodically or on external interrupts to capture and transmit data.

### 3. Wireless Communication
The HM-10 module is mounted vertically to save PCB space and improve RF performance (antenna clearance). The `EN` (Enable) pin is controlled by the MCU to cut power to the module during deep sleep cycles.

## 📂 Repository Structure

* `/gerbers`: Production-ready files (Gerber & Drill) for manufacturing.
* `*.kicad_sch`: Schematic source file.
* `*.kicad_pcb`: PCB layout source file.

## 🔧 Programming

The ATtiny1616 is programmed via the **UPDI** interface using a 3-pin header (GND, UPDI, VBUS).
* **Board Manager:** megaTinyCore (Arduino IDE).
* **Settings:** ATtiny1616, 16MHz or 20MHz, millies enabled.

## 💻 Firmware Logic

The ATtiny1616 runs a power-optimized C++ firmware developed in the Arduino environment (using `megaTinyCore`). The logic is designed to maximize the lifespan of the LIR2032 battery by utilizing the **Power Down** sleep mode.

**Operational Cycle (Every 10 Minutes):**

1.  **Wake Up:** The MCU wakes up via the internal RTC Periodic Interrupt Timer (PIT).
2.  **Power On BLE:** The MCU sets the `EN` pin HIGH to wake the HM-10 Bluetooth module from zero-power state.
3.  **Acquire Data:** Reads Temperature, Humidity, and Pressure from the BME280 sensor via I2C.
4.  **Transmit:** Sends formatted data strings (e.g., `T:24.5,H:55,P:1013`) over UART to the BLE module.
5.  **Power Off BLE:** The MCU sets the `EN` pin LOW, cutting power to the radio immediately after transmission.
6.  **Deep Sleep:** The MCU enters `SLEEP_MODE_PWR_DOWN` (consuming <5µA) and waits for the next RTC interrupt cycle.

### Code Dependencies
To compile the source code, the following libraries are required:
* [megaTinyCore](https://github.com/SpenceKonde/megaTinyCore) (Board definitions)
* [Adafruit_BME280](https://github.com/adafruit/Adafruit_BME280_Library)

---
*Designed by Miguel San Martin*