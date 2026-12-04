# **Infineon IM69D129 – Digital MEMS microphone evaluation kit**

| Parameter              | Description                            |
| ---------------------- | -------------------------------------- |
| Mouser part number     | 726-KITIM69D129FV01F                   |
| Manufacturer           | Infineon Technologies                  |
| Component type         | Digital MEMS microphone evaluation kit |
| Measured quantity      | Acoustic pressure                      |
| Application            | Biologger acoustic monitoring          |
| Microcontroller        | Raspberry Pi Pico 2 W                  |
| Communication protocol | PDM (Pulse Density Modulation)         |

### **1. Component description**

Digital MEMS microphone with breadboard to acquire environmental and animal-generated acoustic signals.

The breadboard integrates:

- 5 pre-soldered MEMS microphones on individual flexible PCBs.
- 1 adapter board with ZIF connector.
- Integrated 100 nF bypass capacitors.

Flex PCB dimensions: 25 × 4.5 mm.

[Manufacturer documentation](https://www.infineon.com/evaluation-board/KIT-IM69D129FV01-FLEX)

Infineon Technologies+1

Use one microphone and the supplied adapter board for the single-channel acoustic acquisition system.

### **2. Wiring diagram**

![Description of image](sensors/schemes/Infineon_MEMS_microphone.svg)

Logical wiring diagram — not physical pin positions.

3.3 V supply

Ground

PDM clock

PDM data

### **3. Wiring table**

Disconnect the power supply before connecting the microphone.

| Microphone signal | Pico 2 W GPIO | Physical pin |
| ----------------- | ------------- | ------------ |
| VDD               | 3V3(OUT)      | 36           |
| GND               | GND           | 38           |
| CLK               | GP10         | 14            |
| DATA              | GP11           | 15            |
| L/R SELECT        | GND           | 38           |

Insert the flexible PCB into the supplied adapter board. Configure the L/R selection to GND for single-channel acquisition.

For the six-position flex connector, identify the following contacts:

| Flex contact | Signal        |
| ------------ | ------------- |
| 1            | Not connected |
| 2            | GND           |
| 3            | L/R SELECT    |
| 4            | CLK           |
| 5            | DATA          |
| 6            | VDD           |

Verify connector orientation and adapter-board markings before applying power. Do not confuse the flex connector numbering with the microphone chip or adapter header numbering.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://community.infineon.com\&sz=32)

Infineon Developer Community+2



### **4. Interface specifications**

| Parameter               | Specification                   |
| ----------------------- | ------------------------------- |
| Communication protocol  | PDM                             |
| Supply voltage range    | 1.62–3.60 V                     |
| Selected supply voltage | 3.3 V                           |
| Logic level             | 3.3 V                           |
| Selected PDM clock      | 1.536 MHz                       |
| Clock duty cycle        | 45–55%                          |
| Sensitivity             | −36 dBFS                        |
| Maximum SNR             | 69 dB(A)                        |
| Acoustic overload point | 129 dB SPL                      |
| Low-frequency roll-off  | 11 Hz                           |
| Directivity             | Omnidirectional                 |
| Microphone protection   | IP57                            |
| External ADC            | Not required                    |
| External amplifier      | Not required                    |
| Level shifter           | Not required                    |
| Pico 2 W compatibility  | Directly compatible through PIO |

[image](https://www.google.com/s2/favicons?domain=https://www.infineon.com\&sz=32)

infineon.com+2

#### **Power consumption**

### **Microphone current consumption**

Typical values at 1.8 V supply

Clock off (maximum)

1 µA

Standby

90 µA

Low power – 768 kHz

170 µA

Normal – 1.536 MHz

370 µA

High performance – 2.4 MHz

410 µA

High performance – 3.072 MHz

450 µA

[image](https://www.google.com/s2/favicons?domain=https://www.infineon.com\&sz=32)

infineon.com

Measure the actual current consumption at 3.3 V during biologger validation. Include the Pico 2 W processing and storage consumption separately in the power budget.

### **5. MicroPython connection test**

Use the RP2350 Programmable I/O (PIO) peripheral to generate the PDM clock and acquire the microphone bitstream.

Configure GP2 as the clock output and GP3 as the data input. Run the following standalone diagnostic script before integrating the microphone into the main biologger firmware.

```
from machine import Pin
import rp2
import time

PDM_CLK = 10 #2
PDM_DATA = 11 #3
PDM_FREQ = 1_536_000

@rp2.asm_pio(
    sideset_init=rp2.PIO.OUT_LOW,
    in_shiftdir=rp2.PIO.SHIFT_LEFT,
    autopush=True,
    push_thresh=32
)
def pdm_capture():
    wrap_target()
    nop().side(0)
    nop().side(0)
    in_(pins, 1).side(1)
    nop().side(1)
    wrap()

sm = rp2.StateMachine(
    0,
    pdm_capture,
    freq=PDM_FREQ * 4,
    in_base=Pin(PDM_DATA, Pin.IN),
    sideset_base=Pin(PDM_CLK)
)

sm.active(1)

try:
    while True:
        ones = 0
        words = 256

        for _ in range(words):
            value = sm.get()

            for bit in range(32):
                ones += (value >> bit) & 1

        density = ones / (words * 32)

        print("PDM density:", round(density, 4))

finally:
    sm.active(0)
    Pin(PDM_CLK, Pin.OUT, value=0)
```

### **6. Expected output**

Example output under quiet acoustic conditions:

```
PDM density: 0.4987
PDM density: 0.5012
PDM density: 0.5003
PDM density: 0.4991
```

Verify that the microphone produces a changing bitstream with a mean density approximately equal to 0.5 under quiet conditions.

| Observation                       | Interpretation                              |
| --------------------------------- | ------------------------------------------- |
| Density approximately 0.5         | Plausible microphone operation              |
| Density constantly 0              | Check power, clock and data connections     |
| Density constantly 1              | Check data connection and channel selection |
| Unstable or inconsistent readings | Check wiring, clock timing and power supply |

**Validation limitation:** Treat this script as an untested preliminary connectivity diagnostic. MicroPython FIFO processing may interrupt continuous clock generation. Confirm the clock and data timing with a logic analyser. Do not use this script for continuous audio recording.

### **7. Recommendation**

- Use the supplied adapter board during initial prototyping.
- Maintain GP2 and GP3 as the dedicated PDM interface.
- Keep clock and data wires short, preferably below 10 cm.
- Add a 1 µF ceramic bypass capacitor close to the microphone supply connection, as recommended in the microphone-specific datasheet.
- Add an approximately 100 Ω series termination resistor on DATA if ringing occurs.
- Implement continuous PDM acquisition using PIO and DMA.
- Apply low-pass filtering and decimation to convert PDM into PCM audio.
- Use a decimation factor of 64 at a 1.536 MHz PDM clock to obtain a 24 kHz PCM sampling rate.
- Stop the PDM clock between scheduled recordings to minimize microphone power consumption.
- Keep the acoustic port unobstructed by adhesive, resin or enclosure material.
- Provide suitable environmental protection for the complete assembly; the microphone's IP57 rating does not extend to the evaluation board.

**Recommended initial operating configuration**

| Parameter                     | Selected value |
| ----------------------------- | -------------- |
| Number of microphones         | 1              |
| Supply voltage                | 3.3 V          |
| PDM clock                     | 1.536 MHz      |
| PCM sampling rate             | 24,000 Hz      |
| PCM resolution                | 16-bit         |
| Audio channels                | Mono           |
| Uncompressed storage rate     | 48 kB/s        |
| Uncompressed storage per hour | 172.8 MB       |
| Acquisition method            | PIO + DMA      |
| Recording format              | WAV            |

Use this configuration as the initial design baseline for audible-frequency acoustic monitoring. Adjust the sampling rate according to the target species and acoustic frequency range.

### **Manufacturer documentation**

- [IM69D129FV01 microphone datasheet](https://www.infineon.com/assets/row/public/documents/30/49/infineon-im69d129f-datasheet-en.pdf?utm_source=chatgpt.com)
- [FLEX evaluation kit documentation](https://www.infineon.com/evaluation-board/KIT-IM69D129FV01-FLEX?utm_source=chatgpt.com)
- [Flex board and adapter pin configuration](https://community.infineon.com/t5/Knowledge-Base-Articles/FAQs-XENSIV-MEMS-microphone-flex-kit/ta-p/1213717?utm_source=chatgpt.com)
