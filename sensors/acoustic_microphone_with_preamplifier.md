# Analog microphone preamplifier – ICS-40300 and TLV2462IP

The goal of this guide is to build a biologger for elephant communication recording, targeting acoustic frequency range 6 Hz–20 kHz to cover the whole spectra of acoustic communication. 
The device uses Raspberry Pi Pico 2 W as microcontroller, an acoustic microphone with high-sensitivity in the desired range, and a pre-amplifier circuit allowing for acoustic calibration.

## 1. Component description

The TLV2462IP preamplifier amplifies the ICS-40300 analog MEMS microphone signal before acquisition by the Pico 2 W ADC. Amplifier A provides broadband amplification; amplifier B buffers the 1.65 V midpoint reference. The input coupling cutoff and voltage gain are independently configurable. Low-frequency preservation does not require high gain.

| Reference | Component | Baseline quantity | Purpose |
|---|---|---:|---|
| 410-EV_ICS-40300-FX | Microphone evaluation board | 1 | Acoustic acquisition |
| 595-TLV2462IP | Dual op amp, DIP-8 | 1 | Amplification and midpoint buffering |
| 810-FG28X5R1E106KRT6 | 10 µF, 25 V ceramic capacitor | 3 | Input coupling, midpoint and supply stabilization |
| 603-MFR-25FBF52-10K | 10 kΩ, 1% metal-film resistor | 3 | Two divider resistors and one feedback resistor |
| 603-MFR-25FBF52-1K | 1 kΩ, 1% metal-film resistor | 1 | Gain resistor |
| 603-MFR-25FBF52-100K | 100 kΩ, 1% metal-film resistor | 1 | Input bias resistor |

Additional quantities of the same component types permit alternative settings: a second 100 kΩ resistor for high gain while retaining the extended input coupling, a second 1 kΩ resistor for intermediate gain, and spare 10 kΩ resistors or 10 µF capacitors for alternative coupling arrangements.

## 2. Wiring diagram

![Logical microphone, preamplifier and Pico 2 W connections.](sensors/schemes/preamp/preamp_wiring.svg)

Green: 3.3 V supply. Dark gray: ground. Blue: analog signal. Purple: midpoint reference in the circuit diagrams.

## 3. Wiring table

| Component terminal | Raspberry Pi Pico 2 W | Physical pin |
|---|---|---:|
| ICS-40300 VDD | 3V3 OUT | 36 |
| ICS-40300 GND | AGND | 33 |
| TLV2462IP pin 8 (VCC) | 3V3 OUT | 36 |
| TLV2462IP pin 4 (GND) | AGND | 33 |
| TLV2462IP pin 1 (OUT A) | GP26 / ADC0 | 31 |

| Microphone terminal | Preamplifier connection |
|---|---|
| Analog OUT | C1, 10 µF coupling capacitor |
| Other terminal of C1 | TLV2462IP pin 3 (IN+A) |

## 4. Interface specifications

| Parameter | Specification |
|---|---|
| Interface | Analog |
| Supply voltage | 3.3 V |
| Microphone frequency range | 6 Hz–20 kHz |
| Nominal sensitivity at 1 kHz | −45 dBV/Pa (5.62 mV/Pa) |
| TLV2462 typical gain-bandwidth product | 6.4 MHz |
| Midpoint reference | 1.65 V |
| Initial gain | 11× (+20.8 dB) |
| Alternative gains | 51× (+34.2 dB), 101× (+40.1 dB) |
| Initial nominal input coupling cutoff | 0.159 Hz |
| ADC channel | ADC0 / GP26 |
| Native ADC resolution | 12 bits |
| Target sampling rates | 24 kHz or 48 kHz, mono |
| Target recording bandwidth at 24 kHz | 6 Hz–11 kHz |
| Target recording bandwidth at 48 kHz | 6 Hz–20 kHz |

Manufacturer references: [TDK ICS-40300](https://www.invensense.tdk.com/en-us/products/microphone/ics-40300) and [Texas Instruments TLV2462](https://www.ti.com/product/TLV2462).

## 5. Instructions for building the analog preamplifier

### 5.1. TLV2462IP pin configuration

Place the DIP-8 package across the central breadboard separation with the notch upwards.

![Top view — position the orientation notch upwards.](sensors/schemes/preamp/preamp_chip.svg)

| Pin | Function | Circuit allocation |
|---:|---|---|
| 1 | OUT A | Amplified signal |
| 2 | IN− A | Gain feedback network |
| 3 | IN+ A | Microphone input |
| 4 | GND | Analog ground |
| 5 | IN+ B | Midpoint divider |
| 6 | IN− B | Reference buffer feedback |
| 7 | OUT B | Buffered 1.65 V reference |
| 8 | VCC | 3.3 V supply |

### 5.2. Step 1 – Connect the power supply

Disconnect power during assembly. Connect Pico pin 36 to the positive rail and pin 33 to analog ground. Connect TLV2462 pins 8 and 4 to these rails, respectively. Connect microphone VDD and GND to the corresponding rails. Place C3 (10 µF) close to the op amp between pins 8 and 4. Use local 100 nF bypass capacitors where already available, following the manufacturer recommendations.

### 5.3. Step 2 – Build the 1.65 V midpoint reference

![Midpoint divider and amplifier B voltage follower.](sensors/schemes/preamp/preamp_midpoint.svg)

| Component | First connection | Second connection |
|---|---|---|
| R1 – 10 kΩ | 3.3 V | Midpoint junction |
| R2 – 10 kΩ | Midpoint junction | AGND |
| C2 – 10 µF | Midpoint junction | AGND |
| Jumper | Midpoint junction | Pin 5 |
| Jumper | Pin 6 | Pin 7 |

`VREF = 3.3 × R2 / (R1 + R2) = 1.65 V`

C2 stabilizes the divider voltage; it does not set the microphone's high-pass cutoff. Pin 7 supplies the buffered midpoint to the signal amplifier.

### 5.4. Step 3 – Build the low-frequency input coupling circuit

Connect C1 between the microphone analog output and pin 3. Connect Rb between pin 3 and VREF (pin 7). The capacitor removes the microphone DC bias and the resistor establishes the amplifier operating midpoint.

`fc = 1 / (2π × Rb × C1)`

| Standard low-frequency coupling | Extended low-frequency coupling |
|---|---|
| ![10 kΩ input coupling.](sensors/schemes/preamp/preamp_input_10k.svg) | ![100 kΩ input coupling.](sensors/schemes/preamp/preamp_input_100k.svg) |
| Rb = 10 kΩ | Rb = 100 kΩ |
| C1 = 10 µF | C1 = 10 µF |
| Cutoff = 1.59 Hz | Cutoff = 0.159 Hz |
| Attenuation at 6 Hz = −0.295 dB | Attenuation at 6 Hz = −0.003 dB |
| Attenuation at 10 Hz = −0.109 dB | Attenuation at 10 Hz = −0.001 dB |
| Lower impedance; reduced susceptibility to interference | Minimal additional infrasonic attenuation |

The 100 kΩ option preserves the microphone's low-frequency response with negligible additional coupling attenuation. The 10 kΩ option remains suitable for the 6 Hz target and provides lower impedance. Compare noise and interference during calibration. The microphone's own frequency response is separate from the preamplifier response.

#### Capacitor configuration options

| Series | Single | Parallel |
|---|---|---|
| ![Two capacitors in series.](sensors/schemes/preamp/preamp_cap_series.svg) | ![Single capacitor.](sensors/schemes/preamp/preamp_cap_single.svg) | ![Two capacitors in parallel.](sensors/schemes/preamp/preamp_cap_parallel.svg) |
| 5 µF | 10 µF | 20 µF |
| 10 kΩ: 3.18 Hz | 10 kΩ: 1.59 Hz | 10 kΩ: 0.796 Hz |
| 100 kΩ: 0.318 Hz | 100 kΩ: 0.159 Hz | 100 kΩ: 0.0796 Hz |

Parallel capacitors increase capacitance and lower the cutoff. Series capacitors decrease capacitance and raise the cutoff. These options require spare capacitors; retain C2 and C3 in all configurations. Capacitance values are nominal and depend on tolerance, voltage and temperature.

**Recommendation:** Begin with 100 kΩ and one 10 µF capacitor. A 10 kΩ resistor with two parallel 10 µF capacitors is an alternative if spare capacitors are available.

### 5.5. Step 4 – Build the signal amplification circuit

Connect Rf between pins 1 and 2. Connect Rg between pin 2 and VREF (pin 7). Connect pin 1 to GP26. The gain is independent of the input coupling setting.

`Av = 1 + Rf / Rg`

| Standard gain | High gain |
|---|---|
| ![11× gain feedback network.](sensors/schemes/preamp/preamp_gain_11x.svg) | ![101× gain feedback network.](sensors/schemes/preamp/preamp_gain_101x.svg) |
| Rf = 10 kΩ | Rf = 100 kΩ |
| Rg = 1 kΩ | Rg = 1 kΩ |
| Gain = 11× | Gain = 101× |
| +20.8 dB | +40.1 dB |
| Approximate bandwidth = 582 kHz | Approximate bandwidth = 63.4 kHz |
| Estimated attenuation at 20 kHz = −0.005 dB | Estimated attenuation at 20 kHz = −0.41 dB |
| General monitoring; greater clipping headroom | Faint signals; greater ADC utilization |

Both gain settings support the target frequency range in the nominal small-signal model. Higher gain amplifies the entire spectrum, not only infrasound. The actual usable gain is established through calibration.

### 5.6. Gain configuration using different resistors

| Rf | Rg | Gain | Amplification |
|---:|---:|---:|---:|
| 10 kΩ | 10 kΩ | 2× | +6.0 dB |
| 10 kΩ | 1 kΩ | 11× | +20.8 dB |
| 100 kΩ | 10 kΩ | 11× | +20.8 dB |
| 100 kΩ | Two 1 kΩ in series | 51× | +34.2 dB |
| 100 kΩ | 1 kΩ | 101× | +40.1 dB |

![Intermediate 51× gain feedback network.](sensors/schemes/preamp/preamp_gain_51x.svg)

### 5.7. Static design settings comparison

![Normalized frequency response for alternative coupling and gain settings.](sensors/schemes/preamp/preamp_frequency_response.svg)

The curves show the theoretical electrical response, normalized to the nominal passband gain, excluding microphone, enclosure and ADC characteristics. They replace the interactive design selector in the chat version.

| Input resistor | C1 | Rf | Rg | Cutoff | Gain | Estimated amplifier loss at 20 kHz |
|---:|---:|---:|---:|---:|---:|---:|
| 10 kΩ | 10 µF | 10 kΩ | 1 kΩ | 1.59 Hz | 11× | −0.005 dB |
| 100 kΩ | 10 µF | 10 kΩ | 1 kΩ | 0.159 Hz | 11× | −0.005 dB |
| 100 kΩ | 10 µF | 100 kΩ | 2 kΩ | 0.159 Hz | 51× | −0.109 dB |
| 100 kΩ | 10 µF | 100 kΩ | 1 kΩ | 0.159 Hz | 101× | −0.412 dB |
| 10 kΩ | 20 µF | 10 kΩ | 1 kΩ | 0.796 Hz | 11× | −0.005 dB |

Only one gain setting operates at a time. Disconnect power before changing component values.

### 5.8. Final circuit connection table

| Component | Value | Connection 1 | Connection 2 |
|---|---|---|---|
| R1 | 10 kΩ | 3.3 V | Midpoint junction |
| R2 | 10 kΩ | Midpoint junction | AGND |
| Rb | 100 kΩ | Pin 3 | Pin 7 |
| Rf | 10 kΩ | Pin 1 | Pin 2 |
| Rg | 1 kΩ | Pin 2 | Pin 7 |
| C1 | 10 µF | Microphone OUT | Pin 3 |
| C2 | 10 µF | Midpoint junction | AGND |
| C3 | 10 µF | Pin 8 | Pin 4 |
| Jumper | — | Midpoint junction | Pin 5 |
| Jumper | — | Pin 6 | Pin 7 |
| Jumper | — | Pin 8 | 3.3 V |
| Jumper | — | Pin 4 | AGND |
| Jumper | — | Pin 1 | Pico GP26 |

### 5.9. Complete preamplifier architecture

![Complete preamplifier circuit blocks and shared connection labels.](sensors/schemes/preamp/preamp_complete.svg)

All VREF labels refer to the same node, pin 7. The input coupling output and amplifier A non-inverting input are the same node, pin 3.

## 6. MicroPython connection test

```
from machine import ADC, Pin
from time import sleep_ms

mic = ADC(Pin(26))
ADC_REF = 3.3
ADC_MAX = 65535
SAMPLES = 1024

print("ICS-40300 analog microphone")
print("TLV2462IP preamplifier")
print("ADC0 - GP26")

while True:
    minimum = ADC_MAX
    maximum = 0
    total = 0
    for _ in range(SAMPLES):
        sample = mic.read_u16()
        minimum = min(minimum, sample)
        maximum = max(maximum, sample)
        total += sample
    dc_voltage = (total / SAMPLES) * ADC_REF / ADC_MAX
    peak_to_peak = (maximum - minimum) * ADC_REF / ADC_MAX
    print("DC: {:.3f} V | Vpp: {:.4f} V".format(dc_voltage, peak_to_peak))
    sleep_ms(500)
```

For continuous audio recording, configure hardware-timed ADC acquisition using the ADC FIFO and DMA, with target recording sampling rates of 24 kHz or 48 kHz. 
The connection test measures DC voltage and peak-to-peak voltage variation.

## 7. Expected output

```text
ICS-40300 analog microphone
TLV2462IP preamplifier
ADC0 - GP26
DC: 1.651 V | Vpp: 0.0082 V
DC: 1.650 V | Vpp: 0.0095 V
DC: 1.652 V | Vpp: 0.0831 V
DC: 1.649 V | Vpp: 0.1264 V
```

| Parameter | Expected behavior |
|---|---|
| DC voltage | Approximately 1.65 V |
| Quiet conditions | Small signal fluctuations |
| Acoustic stimulation | Increased peak-to-peak voltage |
| Strong stimulation | No clipping within selected operating range |
| ADC voltage range | 0–3.3 V |

## 8. Oscilloscope calibration

### 8.1. Calibration equipment

| Equipment | Purpose |
|---|---|
| Digital multimeter | Supply and midpoint measurement |
| Oscilloscope | Amplitude, waveform and clipping measurement |
| Function generator | Electrical frequency and gain calibration |
| 94 dB SPL acoustic calibrator, 1 kHz | Absolute sensitivity reference |
| Calibrated low-frequency pressure source and reference sensor | Infrasonic calibration |
| Calibrated broadband source and reference microphone | Acoustic frequency response through 20 kHz |

### 8.2. DC voltage calibration

Power the circuit and allow the midpoint to settle.

| Measurement point | Expected voltage |
|---|---:|
| Pin 8 | 3.3 V |
| Pin 4 | 0 V |
| Pin 5 | Approximately 1.65 V |
| Pin 6 | Approximately 1.65 V |
| Pin 7 | Approximately 1.65 V |
| Pin 3 | Approximately 1.65 V |
| Pin 1 | Approximately 1.65 V |

Record the actual midpoint and available output swing for each gain setting.

### 8.3. Oscilloscope connection

![Function generator and oscilloscope electrical calibration connections.](sensors/schemes/preamp/preamp_calibration.svg)

Disconnect microphone OUT during electrical calibration. Inject the function generator signal before C1. Connect the instrument ground clips to AGND only, not VREF. Use DC coupling on both channels. CH1 measures input; CH2 measures output. Verify the actual generator amplitude at the circuit rather than relying on its termination-dependent display.

### 8.4. Electrical gain calibration

| Parameter | Setting |
|---|---|
| Waveform | Sine |
| Frequency | 1 kHz |
| Actual input amplitude | 5 mV RMS |
| Generator DC offset | 0 V |
| Oscilloscope coupling | DC |

| Measurement | 11× | 51× | 101× |
|---|---:|---:|---:|
| Input RMS | 5 mV | 5 mV | 5 mV |
| Expected AC output RMS | 55 mV | 255 mV | 505 mV |
| Expected output Vpp | 155.6 mV | 721.2 mV | 1428.4 mV |

`Measured gain = output AC RMS / input AC RMS`

Remove the DC midpoint mathematically when calculating AC RMS, or measure peak-to-peak voltage for the sine wave.

### 8.5. Electrical frequency-response calibration

Maintain 5 mV RMS input. Capture multiple complete cycles at each frequency. The following values are nominal predictions for 100 kΩ and 10 µF coupling, using a single-pole approximation to the amplifier response.

| Frequency | 11× output (mV RMS) | 101× output (mV RMS) | Purpose |
|---:|---:|---:|---|
| 6 Hz | 55.0 | 504.8 | Lower recording boundary |
| 10 Hz | 55.0 | 504.9 | Infrasonic response |
| 15 Hz | 55.0 | 505.0 | Rumble range |
| 20 Hz | 55.0 | 505.0 | Infrasonic boundary |
| 30 Hz | 55.0 | 505.0 | Low-frequency response |
| 50 Hz | 55.0 | 505.0 | Low-frequency response |
| 100 Hz | 55.0 | 505.0 | Low-frequency response |
| 1,000 Hz | 55.0 | 504.9 | Reference |
| 5,000 Hz | 55.0 | 503.4 | Broadband response |
| 10,000 Hz | 55.0 | 498.8 | High-frequency response |
| 11,000 Hz | 55.0 | 497.6 | Upper target boundary for 24 kHz recording |
| 20,000 Hz | 55.0 | 481.6 | Upper target boundary for 48 kHz recording |

**Acceptance target:** Electrical response within ±1 dB relative to 1 kHz across 6 Hz–20 kHz. This target applies to the analog preamplifier, not the microphone's intrinsic acoustic response.

### 8.6. Absolute acoustic sensitivity calibration

Reconnect the microphone. Apply a calibrated 94 dB SPL, 1 kHz acoustic signal using a suitable coupling adapter. This corresponds approximately to 1 Pa RMS.

| Parameter | 11× | 51× | 101× |
|---|---:|---:|---:|
| Nominal microphone output | 5.62 mV RMS | 5.62 mV RMS | 5.62 mV RMS |
| Nominal preamplifier output | 61.9 mV RMS | 286.8 mV RMS | 568.0 mV RMS |
| Nominal sensitivity | 61.9 mV/Pa | 286.8 mV/Pa | 568.0 mV/Pa |

`System sensitivity (V/Pa) = measured AC output RMS / reference pressure RMS`

Record actual sensitivity and ADC counts per pascal. Use the actual measured ADC voltage reference for voltage conversion.

### 8.7. Broadband and infrasonic acoustic calibration

Use a calibrated pressure source and reference sensor with verified response down to 6 Hz. Calibrate with the microphone installed in its final enclosure.

Examples of suitable calibration equipment:

- Low-frequency pressure chamber with a calibrated reference pressure sensor.
- Calibrated low-frequency pistonphone, which generates a known acoustic pressure without requiring a reference microphone.
- Subwoofer combined with a calibrated reference microphone, provided both support the frequencies under investigation.
- Standard 94 dB SPL acoustic calibrator for absolute sensitivity calibration at 1 kHz.

If calibration equipment is unavailable, you can use do-it-yourself methods, along with the manufacturer's frequency-response curve, to estimate frequency-dependent sensitivity.

Examples of do-it-yourself calibration methods:

- Generate sine waves: Generate WAV files at the calibration frequencies from 6 Hz to 20 kHz. Play them through a loudspeaker or subwoofer within its supported frequency range. (N.B. Most commercial speakers cannot reliably reproduce 6 Hz !)
- DIY sealed pressure chamber: Place the microphone and a small loudspeaker inside an airtight container to generate infrasonic pressure variations.
- DIY syringe-based pressure source: Use a syringe connected to a sealed chamber to generate periodic pressure variations at low frequencies.
- Low-cost function generator: Inject sinusoidal signals directly into the preamplifier to verify electrical gain and frequency response across 6 Hz–20 kHz.

Begin with 11× gain, 100 kΩ input bias resistance and 10 µF input coupling capacitance. Apply a reference sound pressure of 1 Pa RMS (approximately 94 dB SPL), where achievable, and measure the AC output at each frequency.

The preamplifier should provide approximately flat gain across 6 Hz–20 kHz. However, the microphone sensitivity is frequency-dependent, with nominal attenuation of 3 dB at 6 Hz and increased sensitivity at higher frequencies. Acoustic calibration establishes the frequency response of the complete recording system.

| Frequency | Approx. microphone response (dB) | Expected sensitivity (mV/Pa) | Reference pressure (Pa RMS) | Measured output (mV RMS) | Measured sensitivity (mV/Pa) |
|---:|---:|---:|---:|---:|---:|
| 6 Hz | −3.0 | 43.8 | — | — | — |
| 8 Hz | −2.0 | 49.1 | — | — | — |
| 10 Hz | −1.3 | 53.3 | — | — | — |
| 12 Hz | −1.0 | 55.2 | — | — | — |
| 15 Hz | −0.7 | 57.1 | — | — | — |
| 20 Hz | −0.5 | 58.4 | — | — | — |
| 25 Hz | −0.4 | 59.1 | — | — | — |
| 30 Hz | −0.3 | 59.8 | — | — | — |
| 50 Hz | −0.2 | 60.5 | — | — | — |
| 100 Hz | −0.1 | 61.2 | — | — | — |
| 1,000 Hz | 0.0 | 61.9 | — | — | — |
| 5,000 Hz | +0.5 | 65.6 | — | — | — |
| 10,000 Hz | +2.0 | 77.9 | — | — | — |
| 11,000 Hz | +3.0 | 87.4 | — | — | — |
| 20,000 Hz | +15.0 | 348.0 | — | — | — |

The expected sensitivities are illustrative estimates based on the typical microphone frequency response and nominal 11× gain. They are experimental reference values, not acceptance thresholds.

`Measured sensitivity (mV/Pa) = AC output (mV RMS) / reference pressure (Pa RMS)`

Use an appropriate broadband acoustic source for the higher frequencies. A 1 kHz calibrator alone cannot establish infrasonic sensitivity. Perform calibration for both target recording configurations: 6 Hz–11 kHz at 24 kHz sampling and 6 Hz–20 kHz at 48 kHz sampling.

#### Frequency-response compensation

Calculate frequency-dependent correction coefficients relative to the measured sensitivity at 1 kHz.

`Correction (dB) = 20 × log10(Sensitivity at 1 kHz / Sensitivity at frequency f)`

For example, a measured sensitivity of 43.8 mV/Pa at 6 Hz and 61.9 mV/Pa at 1 kHz requires approximately +3 dB of compensation at 6 Hz.

Apply compensation in software when a flat acoustic response is required. Derive correction coefficients from experimental measurements rather than nominal manufacturer values. Preserve the original recordings.

#### Noise and signal-to-noise ratio

Record background noise with the acoustic source inactive, maintaining the same gain, sampling rate, enclosure and mounting arrangement. Examine the noise spectrum for electrical interference, mechanical vibration and other artifacts.

Measure the signal-to-noise ratio at several reference sound pressure levels, particularly in the infrasonic range.

`SNR (dB) = 20 × log10(Vsignal,RMS / Vnoise,RMS)`

Measure signal and noise within the same frequency band, excluding the DC midpoint. Determine the minimum detectable sound pressure using a documented SNR threshold.

Repeat the calibration with alternative gain settings where necessary. Select the gain that provides sufficient ADC utilization and signal-to-noise ratio without clipping. Avoid excessive frequency-response compensation in frequency bands dominated by noise.

### 8.8. Gain selection and dynamic range

| Gain | Nominal sensitivity at 1 kHz | Estimated maximum SPL at 1 kHz | Application |
|---:|---:|---:|---|
| 11× | 61.9 mV/Pa | 118.1 dB SPL | General monitoring |
| 51× | 286.8 mV/Pa | 104.8 dB SPL | Moderate or distant vocalizations |
| 101× | 568.0 mV/Pa | 98.8 dB SPL | Faint vocalizations |

Maximum SPL estimates assume ±1.4 V peak output headroom around the midpoint and nominal microphone sensitivity. Measure actual clipping limits. Higher gain improves ADC utilization but does not improve the microphone's intrinsic signal-to-noise ratio. Select gain based on measured noise floor and maximum expected vocalization amplitude.

### 8.9. Final recording configuration

| Parameter | Setting |
|---|---|
| Sampling rate | 24 kHz or 48 kHz |
| Target recording bandwidth at 24 kHz | 6 Hz–11 kHz |
| Target recording bandwidth at 48 kHz | 6 Hz–20 kHz |
| Channels | Mono |
| Native ADC resolution | 12 bits |
| WAV storage | 16-bit PCM |
| Frequency weighting | None |
| Software high-pass | Disabled |
| Automatic gain control | Disabled |
| Normalization | Disabled |
| Calibration | Frequency-dependent sensitivity |
| Estimated Storage per hour at 24 kHz | 172.8 MB (decimal, excluding header) |
| Estimated Storage per hour at 48 kHz | 345.6 MB (decimal, excluding header) |

Preserve original recordings and calibration coefficients. Record component settings, sampling rate, ADC reference, enclosure, noise floor, clipping limit, calibration date and reference instrument information.

## 9. Recommendation

| Component | Initial setting |
|---|---|
| R1, R2 | 10 kΩ each |
| Rb | 100 kΩ |
| Rf | 10 kΩ |
| Rg | 1 kΩ |
| C1, C2, C3 | 10 µF each |
| Gain | 11× |
| Nominal coupling cutoff | 0.159 Hz |
| Target recording bandwidth | 6 Hz–11 kHz or 6 Hz–20 kHz |
| Recording sampling rate | 24 kHz or 48 kHz, respectively |

Use the existing TLV2462IP and a single acquisition channel. Evaluate alternative coupling and gain settings during calibration. Secure ceramic capacitors and wiring against mechanical vibration, particularly for animal-mounted recording.

The listed baseline components do not implement a dedicated anti-aliasing low-pass filter. Evaluate aliasing, ADC noise and recording artifacts at both sampling rates before field deployment. Where necessary, acquire at a higher internal sampling rate and apply digital low-pass filtering before downsampling to 24 kHz or 48 kHz. Software filtering cannot recover signals already distorted by aliasing during ADC acquisition. The circuit has not been physically tested or calibrated here; the specified values are construction and calibration targets.

**Recommendation:** Begin with 100 kΩ input bias, 10 µF coupling and 11× gain. Evaluate 51× and 101× using the same circuit architecture if calibration indicates that greater ADC utilization is required. Select the configuration providing sufficient infrasonic sensitivity and broadband dynamic range.
