## **TDK ICS-40300 – Analog MEMS microphone evaluation kit**

### **1. Component description**

| Parameter          | Description                       |
| ------------------ | --------------------------------- |
| Mouser part number | 410-EV_ICS-40300-FX               |
| Component          | TDK EV_ICS-40300-FX               |
| Integrated sensor  | Analog MEMS microphone            |
| Measured quantity  | Acoustic pressure                 |
| Application        | Low-frequency acoustic monitoring |
| Interface          | Analog output                     |
| Microcontroller    | Raspberry Pi Pico 2 W             |

Use the microphone with an external analog amplification stage before acquisition through the Pico 2 W ADC.

### **2. Wiring diagram**

Logical wiring diagram — amplifier conditioning components omitted.

![Description of image](sensors/schemes/TDK_analog_microphone.svg)

### **3. Wiring table**

| ICS-40300 signal | Connection      | Pico 2 W physical pin |
| ---------------- | --------------- | --------------------- |
| VDD              | 3V3(OUT)        | 36                    |
| GND              | AGND            | 33                    |
| OUT              | Amplifier input | —                     |
| Amplifier output | GP26 (ADC0)     | 31                    |
| Amplifier VCC    | 3V3(OUT)        | 36                    |
| Amplifier GND    | AGND            | 33                    |

Verify the evaluation board wire assignments before applying power. 
Implement the amplifier circuit with appropriate biasing, gain and filtering.

### **4. Interface specifications**

| Parameter                    | Specification                                 |
| ---------------------------- | --------------------------------------------- |
| Interface                    | Analog                                        |
| Supply voltage range         | 1.5–3.63 V                                    |
| Selected supply voltage      | 3.3 V                                         |
| Current consumption at 3.3 V | 210 µA typical                                |
| Frequency response           | 6 Hz–20 kHz                                   |
| Sensitivity                  | −45 dBV                                       |
| SNR                          | 63 dBA                                        |
| Acoustic overload point      | 130 dB SPL                                    |
| Output DC offset             | 0.8 V typical                                 |
| External resistors           | Required for amplifier circuit                |
| Additional hardware          | TLV2462IP amplifier, resistors and capacitors |
| Pico 2 W compatibility       | Compatible through ADC                        |

[image](https://www.google.com/s2/favicons?domain=https://invensense.tdk.com\&sz=32)

invensense.tdk.com+1

### **5. MicroPython connection test**

```
from machine import ADC
import time

mic = ADC(26)

while True:
    samples = [mic.read_u16() for _ in range(512)]

    amplitude = (max(samples) - min(samples))
    voltage_pp = amplitude * 3.3 / 65535

    print("Peak-to-peak:", voltage_pp, "V")
    time.sleep_ms(200)```

### **6. Expected output**

```
Peak-to-peak: 0.025 V
Peak-to-peak: 0.031 V
Peak-to-peak: 0.215 V
```

Verify that the measured amplitude increases when sound is produced near the microphone.

### **7. Recommendation**

- Maintain GP26 as the dedicated analog acoustic input.
- Use the TLV2462IP amplification stage with appropriate AC coupling and DC biasing.
- Keep the ADC input voltage between 0 and 3.3 V.
- Install a 100 nF supply bypass capacitor close to the microphone.
- Implement anti-aliasing filtering before ADC acquisition.
- Preserve the microphone's low-frequency response when selecting coupling capacitors.




**Manufacturer documentation:** [ICS-40300 datasheet](https://invensense.tdk.com/wp-content/uploads/2019/02/DS-ICS-40300-00-v1.3.pdf)
