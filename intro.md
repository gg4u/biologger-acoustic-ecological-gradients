# **Biologger – Standard component integration guide**

This guide illustrates how to use the **Raspberry Pi Pico 2 W** as a microcontroller for the biologger.

### **1. Reference GPIO allocation**

| Interface | Function | Pico 2 W GPIO | Physical pin |
| --------- | -------- | ------------- | ------------ |
| Power     | 3V3(OUT) | —             | 36           |
| Power     | GND      | —             | 38           |
| PDM       | CLK      | GP2           | 4            |
| PDM       | DATA     | GP3           | 5            |
| I²C0      | SDA      | GP4           | 6            |
| I²C0      | SCL      | GP5           | 7            |
| SPI0      | MISO     | GP16          | 21           |
| SPI0      | CS       | GP17          | 22           |
| SPI0      | SCK      | GP18          | 24           |
| SPI0      | MOSI     | GP19          | 25           |
| LoRa      | RESET    | GP20          | 26           |
| LoRa      | DIO0     | GP21          | 27           |
| Analog    | ADC0     | GP26          | 31           |

### **2. Reference components**

| Component                 | Function                           | Interface |
| ------------------------- | ---------------------------------- | --------- |
| Infineon IM69D129         | Digital acoustic sensor            | PDM       |
| BME280                    | Temperature, humidity and pressure | I²C       |
| BNO085                    | Motion and orientation             | I²C       |
| SAM-M10Q                  | GNSS positioning                   | I²C       |
| RFM95W                    | LoRa communication                 | SPI       |
| TDK ICS-40300 + TLV2462IP | Analog acoustic acquisition        | ADC       |
| LSM303AGR (optional)      | Acceleration and magnetic field    | I²C       |

### **3. Standard output format for each subsequent component**

Maintain the following structure consistently:

1. **Component description** — function, integrated sensors and measured physical quantities.
2. **Wiring diagram** — graphical representation of connections to the Raspberry Pi Pico 2 W.
3. **Wiring table** — component pins, Pico 2 W GPIO assignments and physical pin numbers.
4. **Interface specifications** — communication protocol, supply voltage, addresses, current consumption, external resistors and additional hardware.
5. **MicroPython connection test** — executable code for basic hardware verification, where applicable.
6. **Expected output** — successful connection test results.
7. **Recommendation** — integration instructions, power optimization, compatibility and precautions.

### **4. Standard wiring colours**

**Green**

3.3 V power supply

**Black**

Ground (GND)

**Blue**

Digital data / analog signal

**Orange**

Clock signal

**Purple**

Control signals
