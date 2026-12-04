# LoRa radio – RFM95W and Raspberry Pi Pico 2 W

The goal of this guide is to assemble and validate the optional radio interface for the elephant acoustic biologger. No operational radio application is assumed. The microSD card remains the primary storage medium. Radio communication must not interrupt continuous acoustic recording or GNSS synchronization.

| Expected problem | Proposed solution |
|---|---|
| Radio and storage bus contention | Dedicated SPI1 for LoRa; SPI0 exclusively for microSD |
| Supply voltage dips during transmission | Verify the shared 3.3 V rail under simultaneous radio and SD activity |
| Radio-related acoustic artifacts | Compare recordings with radio asleep, receiving and transmitting |
| Body or enclosure attenuation | Measure packet delivery and signal quality with representative mounting |
| Blocking radio operations | Standalone tests only; later firmware must service radio independently of acquisition |

## 1. Component description

| Component | Quantity | Purpose |
|---|---:|---|
| Adafruit RFM95W LoRa breakout (3072; Mouser 485-3072) | 1 | Optional packet radio, SX1276 family |
| Raspberry Pi Pico 2 W | 1 | SPI control |
| Existing suitable wire or matched antenna | 1 | RF connection |
| Compatible second LoRa radio and controller | Optional, test equipment only | End-to-end packet reception |

The breakout has an onboard regulator and input level shifting. This guide uses 3.3 V power and logic. LoRa is a physical-layer modulation; LoRaWAN is a network protocol and is not required for these point-to-point tests. No gateway, cloud service or permanent additional controller is assumed.

## 2. Wiring diagram

![LoRa wiring](schemes/LoRA_radio/wiring.svg)

Green: supply. Gray: ground. Blue: SPI. Purple: control/interrupt. Orange: antenna. Logical connections, not physical header order.

## 3. Wiring table

| RFM95W breakout | Pico 2 W | Physical pin | Direction |
|---|---|---:|---|
| VIN | 3V3 OUT | 36 | Pico → breakout |
| GND | GND | 28 | Common |
| MISO | GP12 / SPI1 RX | 16 | Radio → Pico |
| CS | GP13 / GPIO | 17 | Pico → radio, active low |
| SCK | GP14 / SPI1 SCK | 19 | Pico → radio |
| MOSI | GP15 / SPI1 TX | 20 | Pico → radio |
| RST | GP20 | 26 | Pico → radio |
| G0 (DIO0) | GP21 | 27 | Radio → Pico |
| EN | Not connected | — | Onboard pull-up enables regulator |
| G1–G5 | Not connected | — | Not required |
| ANT | Matched antenna or wire | — | RF, not a Pico GPIO |

CS is controlled by software, not the hardware CS peripheral. G0 is reserved for later interrupt-driven operation; the bench tests poll status registers. The SX1276 reset is active low (the shared Adafruit RFM69/RFM9x pinout guide's reset wording is not applicable to the SX1276); release it high after the pulse, as in the RFM9x reference driver.

### 3.1. Peripheral allocation

![Separate SPI controllers](schemes/LoRA_radio/separate_spi.svg)

| Interface | GPIO allocation |
|---|---|
| GNSS UART0 + PPS | GP0, GP1, GP2; optional GP3 |
| Auxiliary I2C0 | GP4 SDA, GP5 SCL |
| BNO085 I2C1 fallback | GP6 SDA, GP7 SCL |
| BNO085 INT/RST | GP8, GP9 |
| Digital microphone PDM | GP10 CLK, GP11 DATA |
| LoRa SPI1 | GP12 MISO, GP13 CS, GP14 SCK, GP15 MOSI |
| microSD SPI0 | GP16 MISO, GP17 CS, GP18 SCK, GP19 MOSI |
| LoRa RST/G0 | GP20, GP21 |
| Alternative analog microphone | GP26 / ADC0; AGND pin 33 |
| Unallocated | GP22, GP27, GP28 |

Use the revised auxiliary sensor and digital microphone guides. The SD wiring and GPS wiring are unchanged. Only one microphone acquisition path is used at a time. Separate SPI controllers eliminate contention for the same SPI wires, not contention for CPU time, memory, DMA resources or supply current.

## 4. Interface specifications

| Parameter | Initial test setting |
|---|---|
| SPI | SPI1, mode 0, MSB first, 8 bits, 1 MHz |
| Supply | 3.3 V at VIN; verify at breakout under load |
| Radio band | 868/915 MHz variant; select locally authorized frequency |
| Example bench frequency | 868.1 MHz, only where authorized |
| Bandwidth | 125 kHz |
| Spreading factor | SF7 |
| Coding rate | 4/5 |
| Packet format | Explicit header, CRC enabled, preamble 8 symbols, normal IQ |
| Sync word | 0x12, raw LoRa test |
| Nominal TX output | +5 dBm, PA_BOOST, normal PA DAC |
| Packet payload | 8 bytes, test prefix and sequence number |
| Transmission interval | 10 s minimum in this test |

The manufacturer advises a supply capable of 150 mA peak for the breakout. Module receive current is of order 10–12 mA; transmit current depends strongly on power setting and can approach 120 mA at high output. Measure breakout input current including the regulator and level shifting. Do not treat module sleep current as whole-board consumption. The Pico rail must support the combined load, including its own wireless circuitry, GNSS and SD write peaks. If the rail is inadequate, stop testing; no additional power circuit is specified here.

### 4.1. Frequency and transmission restrictions

The 868/915 MHz hardware designation does not authorize either band everywhere. The test uses an example European SRD channel, 868.1 MHz; confirm the local allocation, power, antenna gain and duty-cycle conditions before enabling TX, including in the deployment country. For the common European 868.0–868.6 MHz non-specific SRD allocation, 25 mW ERP and a 1% duty-cycle option apply under the relevant conditions. Other sub-bands and countries differ. Check the national regulator; this is not a compliance determination. ERP includes antenna gain relative to a dipole and feeder loss. At the example settings, an 8-byte packet occupies approximately 36.1 ms; one per 10 s is about 0.36% airtime, excluding any other transmissions. Account for all transmissions in the applicable band and observation period. Do not enable automatic retries or continuous carrier tests.

## 5. Assembly

Disconnect power. Fit the antenna before any radio test. Connect VIN and GND, then SPI and control wires according to Section 3. Keep CS high when idle. Check continuity and absence of shorts. Keep the antenna and radio wiring away from the analog microphone input, amplifier and GNSS patch antenna. Use a digital ground return, not the microphone AGND pin. Verify the 3.3 V rail before enabling radio transmission.

### 5.1. Antenna

![Antenna connection](schemes/LoRA_radio/antenna.svg)

For an initial 868 MHz test, Adafruit recommends an approximately 8.2 cm wire soldered to ANT; for 915 MHz its guide specifies approximately 7.8 cm. Use one antenna connection only. A compatible matched antenna via the appropriate fitted connector is an alternative, not an additional requirement. A wire antenna depends on the board ground and surrounding materials; do not coil it around the battery or enclose it against metal. Never transmit without an antenna. Secure and insulate the wire in the final enclosure; confirm animal-safe mounting separately. These lengths are starting points, not measured tuning results.

## 6. MicroPython connection test (one radio)

The following standalone register test needs only MicroPython's built-in SPI and Pin support. It does not transmit. Run it before attempting any packet test. The register addresses follow the SX1276 data sheet. Save as `lora_test.py` if continuing to Section 8, or run independently. Do not install a CircuitPython driver in MicroPython.

```python
from machine import SPI, Pin
from time import sleep_ms, ticks_ms, ticks_diff

cs = Pin(13, Pin.OUT, value=1)
rst = Pin(20, Pin.OUT, value=1)
dio0 = Pin(21, Pin.IN)
spi = SPI(1, baudrate=1_000_000, polarity=0, phase=0,
          bits=8, firstbit=SPI.MSB, sck=Pin(14),
          mosi=Pin(15), miso=Pin(12))

def read(reg, n=1):
    cs.value(0)
    try:
        spi.write(bytes([reg & 0x7f]))
        return spi.read(n, 0x00)
    finally:
        cs.value(1)

def get(reg):
    return read(reg)[0]

def write(reg, data):
    cs.value(0)
    try:
        spi.write(bytes([reg | 0x80]))
        spi.write(data)
    finally:
        cs.value(1)

def put(reg, val):
    write(reg, bytes([val]))

rst.value(0)
sleep_ms(10)
rst.value(1)
sleep_ms(10)
version = get(0x42)
print('RegVersion:', hex(version))
assert version == 0x12, 'Check radio, power and SPI wiring'
put(0x01, 0x00)  # FSK sleep before changing modulation
put(0x01, 0x80)  # LoRa sleep, high-frequency band
sleep_ms(10)
assert get(0x01) == 0x80
print('SPI read/write OK; radio asleep')
```

## 7. Expected output

```text
RegVersion: 0x12
SPI read/write OK; radio asleep
```

Repeated 0x00 or 0xff suggests checking supply, CS, MISO, reset and SPI configuration. A correct version and mode readback establish register communication, not RF transmission, antenna tuning or reception. If only one radio is available, this is the initial acceptance test. Do not interpret a local TX-done flag as remote delivery.

## 8. Optional point-to-point packet test

![Packet test](schemes/LoRA_radio/signal_test.svg)

Use two compatible radios with matching modulation settings and antennas. Start a few metres apart with the receiver running first. The same setup code runs on both Picos. This is a finite bench test, not integrated recording firmware. It intentionally uses polling and a blocking TX wait; never run it in the acquisition loop. No third-party driver is required. The settings below assume the RFM95W PA_BOOST path and authorized 868.1 MHz operation.

Append the following functions to `lora_test.py` (after Section 6). No transmission occurs when the module is imported.

```python
def configure():
    put(0x01, 0x80)  # LoRa sleep
    frf = (868_100_000 << 19) // 32_000_000
    write(0x06, frf.to_bytes(3, 'big'))
    put(0x4d, 0x84)  # normal PA DAC
    put(0x09, 0x83)  # PA_BOOST, nominal +5 dBm
    put(0x0b, 0x2b)  # OCP enabled, 100 mA setting
    put(0x0c, 0x23)  # LNA boost, HF band
    put(0x1d, 0x72)  # BW125, CR4/5, explicit header
    put(0x1e, 0x74)  # SF7, CRC on
    put(0x26, 0x04)  # AGC on, low-data-rate optimization off
    put(0x20, 0x00)
    put(0x21, 0x08)  # preamble
    put(0x33, 0x27)  # normal IQ
    put(0x3b, 0x1d)
    put(0x39, 0x12)  # sync word
    put(0x0e, 0x00)  # TX FIFO base
    put(0x0f, 0x00)  # RX FIFO base
    put(0x11, 0x00)  # IRQs unmasked
    put(0x12, 0xff)  # clear IRQ flags
    put(0x01, 0x81)  # standby
    sleep_ms(10)

def send(payload):
    put(0x01, 0x81)
    put(0x40, 0x40)  # DIO0 = TxDone
    put(0x12, 0xff)
    put(0x0d, 0)
    write(0x00, payload)
    put(0x22, len(payload))
    put(0x01, 0x83)  # TX
    start = ticks_ms()
    try:
        while not (get(0x12) & 0x08):
            if ticks_diff(ticks_ms(), start) >= 1000:
                raise RuntimeError('TX timeout; stop test')
            sleep_ms(2)
    finally:
        put(0x01, 0x81)
        put(0x12, 0xff)

def listen():
    put(0x01, 0x81)
    put(0x40, 0x00)  # DIO0 = RxDone
    put(0x12, 0xff)
    put(0x01, 0x85)  # continuous RX

def receive():
    flags = get(0x12)
    if not flags & 0x40:
        return None
    if flags & 0x20:  # CRC error
        put(0x12, 0xff)
        return None
    put(0x0d, get(0x10))
    payload = read(0x00, get(0x13))
    raw_snr = get(0x19)
    snr = (raw_snr - 256 if raw_snr >= 128 else raw_snr) / 4
    rssi = get(0x1a) - 157 + min(snr, 0)  # approximate HF packet RSSI
    put(0x12, 0xff)
    return payload, rssi, snr

def sleep_radio():
    put(0x01, 0x80)
```

### 8.1. Receiver

Run in the receiver REPL. Stop with Ctrl-C. Record unique sequence numbers, RSSI and SNR. The simple RSSI expression is a diagnostic approximation, not calibrated RF power; strong signals may require the data sheet's correction.

```python
import lora_test as radio
from time import sleep_ms

radio.configure()
radio.listen()
seen = set()
try:
    while True:
        result = radio.receive()
        if result is not None:
            data, rssi, snr = result
            if len(data) == 8 and data[:4] == b'TEST':
                seq = int.from_bytes(data[4:], 'big')
                seen.add(seq)
                print(seq, rssi, snr, 'unique:', len(seen))
        sleep_ms(5)
finally:
    radio.sleep_radio()
```

### 8.2. Transmitter

Only run after confirming local frequency conditions, antenna connection and supply capability. This test sends 20 packets, with at least 10 seconds between starts. Stop on timeout; do not retry automatically. Use a separate run identifier in the test log and clear the receiver's sequence set before each run.

```python
import lora_test as radio
from time import sleep_ms

ALLOW_TX = False  # change only after the checks above
if ALLOW_TX:
    radio.configure()
    try:
        for seq in range(20):
            radio.send(b'TEST' + seq.to_bytes(4, 'big'))
            print('TX done:', seq)
            sleep_ms(10_000)
    finally:
        radio.sleep_radio()
```

Example receiver output (illustrative, not measured): `0 -68 9.0 unique: 1`. A missing sequence means a missing packet in this test; CRC errors are discarded. The test payload is unencrypted and contains no animal or location information.

## 9. Experimental validation

### 9.1. Signal quality and range

Repeat the finite test at measured separations, with unchanged radio settings. Record antenna type, orientation, enclosure, height, obstructions and environmental conditions. Start with unobstructed tests, then repeat with the final enclosure and a representative non-animal mounting fixture. Do not infer field range from manufacturer line-of-sight claims. If a body-equivalent test fixture is available, compare orientations; otherwise mark body attenuation unmeasured.

| Measurement | Definition |
|---|---|
| RSSI (dBm) | Approximate received packet power; less negative usually indicates stronger reception |
| SNR (dB) | Signal relative to noise; negative values can still be decodable |
| Packet delivery rate | 100 × unique valid packets received / packets actually sent |
| Range | Measured separation at a stated delivery criterion, not the farthest isolated packet |

Example: 18 of 20 packets gives 90% delivery. Twenty packets are a screening test, not a statistically precise reliability estimate. Repeat with larger sample sizes while respecting airtime limits. Report the full distribution of RSSI/SNR and missing packets, not only averages for successfully received packets.

### 9.2. Power and interference with storage

Use the existing storage and audio validation procedures. A separate SPI bus does not guarantee uninterrupted recording. With later integrated acquisition firmware, run comparable tests with LoRa omitted or asleep, in receive mode, and transmitting at the authorized test settings. Keep audio gain, sample rate, SD card, buffering and sensors unchanged.

| Test | Record / acceptance criterion |
|---|---|
| SPI isolation | SD read/write integrity and radio version readback; no SPI0 reinitialization by radio code |
| Supply | Measure VIN during overlapping SD write and TX; no brownouts or resets; verify rail meets device limits |
| Storage | Verify file integrity, maximum write latency, buffer occupancy, overrun and gap counters |
| Acoustic interference | Compare spectra, band-limited RMS and transient artifacts aligned to TX events, especially low frequencies |
| GNSS timing | Compare PPS continuity, validity and timing residuals with radio off/on |
| Motion and environment | Check missing/repeated reports and timing changes during radio activity |
| Energy | Measure average and peak current in sleep, RX and TX; include whole logger consumption |

Use an oscilloscope if available for brief supply dips; a multimeter may miss them. Test both microphone paths separately if both will be used. Record radio event times in the common monotonic timebase. Require no unexplained audio sample losses or file corruption and no unacceptable timing/noise degradation. The acceptable acoustic noise threshold must be established experimentally. If a test fails, disable radio and investigate wiring, placement, power or scheduling before increasing radio activity. Do not reduce storage priority to accommodate radio.

## 10. Recommendation

Keep LoRa optional and asleep by default, or leave it physically disconnected until needed. Sleep is not complete breakout power-off; EN is left at its default and no power switch is added. A future configuration can enable radio explicitly. Possible uses include low-rate logger status, position or measurement summaries; no use is selected. Continuous raw 24/48 kHz PCM transmission is not appropriate for this link. Keep microSD as the authoritative recording store. A later software guide must implement bounded/nonblocking radio servicing and explicit power/airtime policy if LoRa is adopted.

The GPIO allocation is compatible with the revised guides. The tests and radio settings have not been executed on physical hardware, and RF range, supply margin and simultaneous recording performance are not established.

## References

- [Adafruit 3072 product](https://www.adafruit.com/product/3072)
- [Adafruit breakout pinouts](https://learn.adafruit.com/adafruit-rfm69hcw-and-rfm96-rfm95-rfm98-lora-packet-padio-breakouts/pinouts)
- [Adafruit antenna assembly](https://learn.adafruit.com/adafruit-rfm69hcw-and-rfm96-rfm95-rfm98-lora-packet-padio-breakouts/assembly)
- [Semtech SX1276 product and data sheet](https://www.semtech.com/products/wireless-rf/lora-connect/sx1276)
- [Adafruit RFM9x reference driver (CircuitPython, reference only)](https://github.com/adafruit/Adafruit_CircuitPython_RFM9x)
- [Raspberry Pi Pico documentation](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html)
- [MicroPython RP2 quick reference](https://docs.micropython.org/en/latest/rp2/quickref.html)
- [EU short-range device spectrum decision, consolidated text](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX%3A02006D0771%2801%29-20250123)
- [The Things Network EU868 regional parameters](https://www.thethingsnetwork.org/docs/lorawan/regional-parameters/eu868/)
