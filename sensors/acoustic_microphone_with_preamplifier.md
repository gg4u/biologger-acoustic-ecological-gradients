# **TDK ICS-40300 – Analog MEMS microphone with TLV2462IP preamplifier**

### **1. Component description**

| Parameter          | Description                                |
| ------------------ | ------------------------------------------ |
| Mouser part number | 410-EV_ICS-40300-FX                        |
| Integrated sensor  | Analog MEMS microphone                     |
| Measured quantity  | Acoustic pressure                          |
| Frequency range    | 6 Hz–20 kHz                                |
| Application        | Elephant acoustic communication monitoring |
| Interface          | Analog (ADC)                               |
| Microcontroller    | Raspberry Pi Pico 2 W                      |
| Preamplifier       | TLV2462IP                                  |

Use the TLV2462IP preamplifier to amplify the microphone signal and establish a 1.65 V DC midpoint for ADC acquisition. Preserve the infrasonic frequency range to record elephant rumbles.

### **2. Wiring diagram**

Logical wiring diagram.

![Logical wiring diagram.](sensors/schemes/TDK_analog_microphone_preamplified.svg)


### **3. Wiring table**

| Component signal            | Pico 2 W connection | Physical pin |
| --------------------------- | ------------------- | ------------ |
| Microphone VDD              | 3V3(OUT)            | 36           |
| Microphone GND              | AGND                | 33           |
| Microphone OUT              | Preamplifier input  | —            |
| TLV2462IP VCC (pin 8)       | 3V3(OUT)            | 36           |
| TLV2462IP GND (pin 4)       | AGND                | 33           |
| Preamplifier output (pin 1) | GP26 (ADC0)         | 31           |

### **4. Interface specifications**

| Parameter                 | Specification                       |
| ------------------------- | ----------------------------------- |
| Communication protocol    | Analog                              |
| Supply voltage            | 3.3 V                               |
| Microphone current        | Approximately 210 µA                |
| Preamplifier current      | Approximately 1.1 mA, both channels |
| Microphone sensitivity    | −45 dBV/Pa                          |
| Microphone SNR            | 63 dBA                              |
| Acoustic overload point   | 130 dB SPL                          |
| ADC resolution            | 12-bit                              |
| ADC midpoint              | 1.65 V                              |
| Default amplification     | 11× (+20.8 dB)                      |
| Optional amplification    | 101× (+40.1 dB)                     |
| High-pass cutoff          | 1.59 Hz nominal                     |
| Recommended sampling rate | 96 kHz                              |
| Additional hardware       | Resistors and capacitors            |

### **5. Preamplifier circuit construction**

#### **Required components**

| Mouser part number   | Component                  | Quantity |
| -------------------- | -------------------------- | -------- |
| 595-TLV2462IP        | Dual operational amplifier | 1        |
| 810-FG28X5R1E106KRT6 | 10 µF capacitor            | 2        |
| 603-MFR-25FBF52-10K  | 10 kΩ resistor             | 4        |
| 603-MFR-25FBF52-1K   | 1 kΩ resistor              | 1        |
| 603-MFR-25FBF52-100K | 100 kΩ resistor (optional) | 1        |
| Additional           | 100 nF bypass capacitor    | 2        |

#### **TLV2462IP pinout**

Top view — position the orientation notch upwards.

![Top view — position the orientation notch upwards.](sensors/schemes/preamp_chip.svg)

#### **5.1. Generate the 1.65 V midpoint**

Use amplifier B as a voltage follower to generate a stable reference voltage (VREF).

![Creating a stable reference voltage.](sensors/schemes/preamp_reference_voltage.svg)




| Component     | Connection       |
| ------------- | ---------------- |
| R1 – 10 kΩ    | 3.3 V → midpoint |
| R2 – 10 kΩ    | Midpoint → AGND  |
| C1 – 10 µF    | Midpoint → AGND  |
| Pin 7 (IN+ B) | Midpoint         |
| Pin 6 (IN− B) | Pin 5            |
| Pin 5 (OUT B) | VREF (1.65 V)    |

#### **5.2. Build the microphone amplification stage**

Use amplifier A in a non-inverting configuration.

![Non-inverting preamplifier with AC coupling and midpoint bias.](sensors/schemes/non_inverting_preamp.svg)

Non-inverting preamplifier with AC coupling and midpoint bias.





| Component        | Connection                  |
| ---------------- | --------------------------- |
| C2 – 10 µF       | Microphone OUT → pin 3      |
| R3 – 10 kΩ       | Pin 3 → VREF                |
| R4 – 10 kΩ (Rf)  | Pin 1 → pin 2               |
| R5 – 1 kΩ (Rg)   | Pin 2 → VREF                |
| Pin 1 (OUT A)    | Anti-aliasing filter → GP26 |
| 100 nF capacitor | Pin 8 → pin 4               |
| 100 nF capacitor | Microphone VDD → GND        |

#### **5.3. Configure the amplifier gain**

\\[ G=1+\frac{R_f}{R_g} \\]

Standard gainHigh gain

Feedback resistor (Rf)

# **100 kΩ**

Gain resistor (Rg)

# **1 kΩ**

Voltage gain

# **101×**

Amplification

# **40.1 dB**

Example: 20 mV peak input signal. High gain may cause clipping.

Use 11× amplification initially. Replace Rf with 100 kΩ only when recording faint acoustic signals without clipping.

#### **5.4. Configure the high-pass cutoff**

\\[ f_c=\frac{1}{2\pi RC} \\]

With R3 = 10 kΩ and C2 = 10 µF:

\\[ f_c=1.59\text{ Hz} \\]

### **High-pass frequency response**

![Description of image](sensors/schemes/HP_freq_response_example.svg)

Theoretical response of the input coupling circuit only.

| Frequency | Attenuation |
| --------- | ----------- |
| 1.59 Hz   | −3.01 dB    |
| 6 Hz      | −0.30 dB    |
| 10 Hz     | −0.11 dB    |
| 20 Hz     | −0.03 dB    |
| 100 Hz    | −0.001 dB   |

Measure the effective capacitance and frequency response to verify the cutoff.

### **6. MicroPython connection test**

```
from machine import ADC
import time

mic = ADC(26)

while True:
    samples = [mic.read_u16() for _ in range(1024)]

    mean = sum(samples) / len(samples)
    midpoint = mean * 3.3 / 65535
    amplitude = (max(samples) - min(samples))
    voltage_pp = amplitude * 3.3 / 65535

    print("Midpoint:", round(midpoint, 3), "V")
    print("Peak-to-peak:", round(voltage_pp, 3), "V")

    time.sleep_ms(200)
```

### **7. Expected output**

```
Midpoint: 1.650 V
Peak-to-peak: 0.025 V

Midpoint: 1.651 V
Peak-to-peak: 0.215 V
```

Verify a midpoint close to 1.65 V and increasing peak-to-peak amplitude in response to sound.

### **8. Calibration for elephant acoustic monitoring**

#### **8.1. Configure the recording parameters**

| Parameter                 | Recommended configuration |
| ------------------------- | ------------------------- |
| Recording frequency range | 6 Hz–20 kHz               |
| Priority infrasonic range | 6–20 Hz                   |
| Sampling rate             | 96,000 Hz                 |
| ADC resolution            | 12-bit                    |
| WAV storage resolution    | 16-bit PCM                |
| Audio channels            | Mono                      |
| Initial gain              | 11×                       |
| Analog high-pass cutoff   | 1.59 Hz                   |
| Analog low-pass filter    | Anti-aliasing filter      |
| Automatic gain control    | Disabled                  |
| Noise suppression         | Disabled                  |
| Acquisition method        | ADC FIFO + DMA            |

Use continuous, hardware-timed ADC sampling. Preserve the original waveform without speech-oriented filtering.

#### **8.2. Verify the frequency response**

Use a signal generator, oscilloscope and calibrated acoustic reference microphone capable of measuring infrasonic frequencies.

Perform electrical calibration by injecting a known AC signal at the preamplifier input with the microphone disconnected. Perform acoustic calibration separately with the complete microphone assembly.

Electrical frequency-response calibration setup.

Set the signal generator to 10 mV RMS and the oscilloscope to DC coupling. Measure the output amplitude at each frequency.

| Test frequency | Purpose                                 |
| -------------- | --------------------------------------- |
| 6 Hz           | Lower microphone frequency limit        |
| 10 Hz          | Infrasonic response                     |
| 15 Hz          | Elephant rumble monitoring              |
| 20 Hz          | Infrasound boundary                     |
| 30 Hz          | Low-frequency vocalizations             |
| 50 Hz          | Low-frequency response and interference |
| 100 Hz         | Low-frequency harmonics                 |
| 1 kHz          | Reference gain                          |
| 5 kHz          | Higher-frequency response               |
| 10 kHz         | Upper-frequency response                |
| 20 kHz         | Upper microphone frequency limit        |

Calculate the relative frequency response using 1 kHz as the reference:

\\[ A(f)=20\log\_{10} \left(\frac{V\_{\mathrm{out}}(f)} {V\_{\mathrm{out}}(1000)}\right) \\]

Target an electrical response within ±1 dB across 6 Hz–20 kHz. Record the actual acoustic response separately.

#### **8.3. Implement anti-aliasing filtering**

Add a low-pass filter between the preamplifier output and GP26.

| Parameter            | Design target  |
| -------------------- | -------------- |
| Passband             | 6 Hz–20 kHz    |
| Passband attenuation | Maximum 1 dB   |
| Stopband start       | 48 kHz         |
| Stopband attenuation | At least 40 dB |
| Sampling rate        | 96 kHz         |

**Additional hardware required:** Implement a suitable multi-pole low-pass filter using additional resistors, capacitors and operational amplifier stages. The listed preamplifier components alone do not provide adequate anti-aliasing protection.

#### **8.4. Perform acoustic sensitivity calibration**

Use a calibrated 94 dB SPL, 1 kHz acoustic calibrator with a suitable microphone adapter.

| Parameter                  | Nominal value |
| -------------------------- | ------------- |
| Reference sound pressure   | 1 Pa RMS      |
| Reference SPL              | 94 dB SPL     |
| Microphone output          | 5.62 mV RMS   |
| Preamplifier output (11×)  | 61.9 mV RMS   |
| Preamplifier output (101×) | 568 mV RMS    |

Calculate the measured system sensitivity:

\\[ S\_{\mathrm{system}}= \frac{V\_{\mathrm{RMS}}}{1\text{ Pa}} \\]

Store the measured sensitivity with the recording metadata.

Use a calibrated infrasonic pressure source or reference microphone to verify acoustic sensitivity at 6, 10, 15 and 20 Hz. A standard 1 kHz acoustic calibrator does not establish infrasonic sensitivity.

#### **8.5. Validate the complete recording system**

Verify the 1.65 V DC midpoint.

Verify the 11× amplification.

Verify the electrical response from 6 Hz to 20 kHz.

Verify the acoustic response from 6 Hz to 20 kHz.

Verify anti-aliasing filter attenuation.

Verify continuous 96 kHz sampling without dropped samples.

Verify recordings without clipping.

Measure background noise and 50 Hz electrical interference.

Repeat acoustic calibration with the final enclosure and windscreen installed.

### **9. Recommendation**

- Maintain GP26 as the dedicated analog acoustic input.
- Use 11× amplification as the default configuration.
- Preserve frequencies below 20 Hz during acquisition and post-processing.
- Use ADC FIFO and DMA for continuous recording.
- Use a windscreen suitable for infrasonic measurements.
- Isolate the microphone from enclosure vibration and animal movement.
- Disable Wi-Fi and LoRa transmission during sensitive acoustic recordings where possible.
- Use an external low-noise audio ADC if the Pico 2 W ADC cannot achieve the required recording quality.
- Allocate approximately 691.2 MB per hour for uncompressed 96 kHz, 16-bit mono recordings.

**Manufacturer documentation:**

- [TDK ICS-40300 datasheet](https://invensense.tdk.com/wp-content/uploads/2019/02/DS-ICS-40300-00-v1.3.pdf)
- [Texas Instruments TLV2462 datasheet](https://www.ti.com/lit/ds/symlink/tlv2462.pdf)
