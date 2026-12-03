# **Adafruit LSM303AGR 6-DoF eCompass Breakout**

It connects to the Raspberry Pi Pico via **I²C**, requiring only four wires.

![Description of image](../images/sensors/schemes/Adafruit_6DoF.svg)



### **Wiring**

| LSM303AGR | Raspberry Pi Pico | Physical pin |
| --------- | ----------------- | ------------ |
| VIN       | 3V3(OUT)          | 36           |
| GND       | GND               | 8            |
| SDA       | GP4 (I²C0 SDA)    | 6            |
| SCL       | GP5 (I²C0 SCL)    | 7            |

The remaining pins can be left unconnected for basic operation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.adafruit.com\&sz=32)

Adafruit Learning System+1



### **Interface specifications**

| Parameter             | Specification                                       |
| --------------------- | --------------------------------------------------- |
| Protocol              | I²C                                                 |
| Supply voltage        | 3.3 V from Pico                                     |
| Accelerometer address | `0x19`                                              |
| Magnetometer address  | `0x1E`                                              |
| Power consumption     | Mode-dependent; below 0.5 mA possible at chip level |
| External resistors    | Not required; onboard pull-ups                      |
| Additional hardware   | None, apart from connecting wires                   |
| Pico compatibility    | Directly compatible                                 |

### **MicroPython connection test**

```
from machine import Pin, I2Ci2c = I2C(0, sda=Pin(4), scl=Pin(5),          freq=100000)print([hex(addr) for addr in i2c.scan()])
```

Expected output:

```
['0x19', '0x1e']
```

**For your future sensors, I will use GP4 and GP5 as the shared I²C bus wherever possible**, so multiple sensors can be connected simultaneously, provided their I²C addresses do not conflict.
