# GNSS and UTC time synchronization – SAM-M10Q and Raspberry Pi Pico 2 W

The goal of this guide is to assemble and configure the GNSS receiver for the elephant acoustic biologger, establishing a common UTC reference for continuous audio, motion, environmental measurements and geographic position. The default digital microphone (IM69D129FV01) and alternative analog microphone (ICS-40300 with TLV2462IP preamplifier) use the same synchronization architecture.

An elephant may emit a vocalization through its trunk, mouth or both. If the acoustic emission site is 2 m from the animal-mounted microphone, sound takes approximately 5.8 ms to arrive (343 m/s at 20 °C). If another biologger is 5 m from the same source, its recording arrives approximately 8.7 ms later than the first. Accurate synchronization can help compare arrival times and identify candidate callers, but the closest microphone is not necessarily on the vocalizing animal. Animal positions, trunk orientation, sound directionality, reflections and ambiguous low-frequency waveforms also influence attribution. Raw acceleration may reveal body vibrations associated with vocalizations, depending on mounting and sensitivity; it does not necessarily measure trunk movement.

![Acoustic propagation and timing](schemes/gps_time_sync/propagation.svg)

Other applications include associating vocalizations with movement, comparing calls across animals, and documenting environmental transitions such as bathing or mud wallowing.

| Expected problem | Consequence | Proposed solution |
|---|---|---|
| UTC clock drift | Absolute timestamps gradually diverge | GNSS PPS observations and correction of the local-to-UTC mapping |
| Audio sampling clock drift | Actual sample rate differs from the nominal rate | Associate cumulative sample positions with PPS; estimate actual rate and correct in post-processing |
| Serial GNSS message latency | Message receipt is not the UTC second boundary | Use PPS edges and validated time-pulse messages |
| Sensor conversion and fusion latency | Motion/environment data may refer to an earlier instant | Timestamp measurement epochs, characterize latency and retain sensor timestamps where available |
| GNSS signal loss | UTC uncertainty grows during outages | Continue local acquisition, record holdover and uncertainty |
| Clock resets or timer rollover | Discontinuous or ambiguous timestamps | Maintain an extended monotonic counter, separate UTC mapping and session identifier |
| SD card write stalls | Buffer overflow and missing audio or sensor samples | Hardware-timed acquisition, buffered block writes and explicit gap detection |
| Independent logger oscillators | Cross-animal recordings progressively misalign | Reference each logger independently to UTC and validate pairwise alignment |

**Scope:** This tutorial covers hardware assembly, receiver configuration, connection tests and experimental validation requirements. It specifies the intended timing and buffering architecture but does not implement the complete recording firmware, JSON parser, GNSS driver, DMA/PIO acquisition or post-processing. These belong in a separate software guide. A standalone connection test is included here.

## 1. Component description

| Component | Quantity | Purpose |
|---|---:|---|
| SparkFun SAM-M10Q GNSS breakout (GPS-21834; 474-GPS-21834) | 1 | Position, UTC time and pulse-per-second (PPS) |
| Raspberry Pi Pico 2 W | 1 | Common local timer and acquisition control |
| Infineon KITIM69D129FV01F (726-KITIM69D129FV01F) | 1, default | Digital PDM audio |
| ICS-40300 evaluation board (410-EV_ICS-40300-FX) and existing TLV2462IP circuit | Alternative | Analog audio via ADC0 |
| BME280 / optional SHT40 | Existing | Environmental conditions |
| BNO085 / optional LSM303AGR | Existing | Motion and magnetic measurements |
| Existing microSD interface and card | 1 | Audio, sensor and timing metadata |
| Existing jumper wires | As required | Power and signal connections |

The SAM-M10Q breakout already exposes PPS; no alternative receiver is required. Use one microphone acquisition path at a time.

## 2. Wiring diagram

![GNSS UART and PPS wiring](schemes/gps_time_sync/wiring.svg)

Green: 3.3 V. Dark gray: digital ground. Blue: serial data. Purple: PPS. Orange: optional control. Diagrams show logical connections, not physical header order.

UART is preferred for GNSS messages to avoid contention with environmental and motion I2C transactions. PPS uses a dedicated GPIO regardless of the GNSS communication interface.

## 3. Wiring table

| SAM-M10Q breakout terminal | Pico 2 W | Physical pin | Direction |
|---|---|---:|---|
| 3.3V | 3V3 OUT | 36 | Pico → receiver |
| GND | GND | 3 | Common ground |
| Receiver RX | GP0 / UART0 TX | 1 | Pico → receiver |
| Receiver TX | GP1 / UART0 RX | 2 | Receiver → Pico |
| PPS | GP2 | 4 | Receiver → Pico |
| INT (optional, later power management) | GP3 | 5 | Pico → receiver, only after configuring EXTINT |
| RST, SAFE | Not connected | — | Leave at default |
| SDA, SCL | Not connected in UART configuration | — | — |

Identify the **receiver-side** RX/TX signals using the SparkFun schematic and board labels; cross TX to RX. Do not connect any UART adapter simultaneously unless electrical contention is prevented. All logic is 3.3 V. Do not apply 5 V to the receiver or GPIO.

The following allocation preserves the assignments in the auxiliary sensor and analog microphone guides. Digital microphone and SD assignments are proposed reservations, not verified existing wiring; reconcile them with their own assembly guides before connecting.

| Interface | GPIO reservation | Physical pins |
|---|---|---|
| GNSS UART0 + PPS | GP0, GP1, GP2 | 1, 2, 4 |
| Optional GNSS EXTINT | GP3 | 5 |
| Auxiliary I2C0 | GP4 SDA, GP5 SCL | 6, 7 |
| BNO085 separate I2C1 (fallback) | GP6 SDA, GP7 SCL | 9, 10 |
| Digital microphone PDM (proposed) | GP10 CLK, GP11 DATA | 14, 15 |
| BNO085 INT, RST | GP14, GP15 | 19, 20 |
| microSD SPI0 (proposed) | GP16 RX/MISO, GP17 CS, GP18 SCK, GP19 TX/MOSI | 21, 22, 24, 25 |
| Analog microphone ADC0 | GP26 | 31 |
| Analog ground | AGND | 33 |

![Peripheral allocation](schemes/gps_time_sync/peripherals.svg)

Keep digital return currents away from the analog microphone ground connection. Verify power-rail capacity under GNSS acquisition and SD writing together; GPIO pins are not power supplies.

## 4. Interface specifications

| Parameter | Specification / initial setting |
|---|---|
| Receiver | u-blox SAM-M10Q, integrated patch antenna |
| Breakout supply and logic | 3.3 V |
| GNSS communication | UART0, initially 9600 baud, 8N1 |
| Alternative interface | I2C, 7-bit address 0x42 (not required here) |
| Navigation update | 1 Hz initially |
| Time pulse | 1 Hz, rising edge at UTC second boundary when valid |
| Time pulse width | 100 ms proposed, verify configuration |
| Manufacturer time-pulse accuracy | 30 ns RMS (receiver specification, not logger accuracy) |
| Receiver tracking power | 37 mW nominal module figure; breakout and acquisition power differ |
| Pico 2 W processor | RP2350, hardware timers, DMA, PIO, ADC, UART, I2C, SPI |
| Pico SRAM | 520 KiB (532,480 bytes total, not all available to the application) |
| Audio recording | Mono, 24 or 48 kHz, 16-bit PCM |

Sources: [SparkFun hardware overview][1], [SAM-M10Q data sheet][2], [Pico documentation][3].

## 5. Assembly and GNSS configuration

### 5.1. Connect the receiver

Disconnect power. Connect ground, 3.3 V, UART and PPS according to Section 3. Configure GP2 as a high-impedance input with no pull-down; the module's TIMEPULSE/SAFEBOOT function must not be pulled low at startup. Leave INT disconnected initially. Position the antenna toward the sky, away from metal, the battery, noisy wiring and the animal's body where practical. Validate reception inside the final enclosure. Do not connect PPS to the microphone clock pin.

Power the Pico and verify the receiver supply. Run Section 6 outdoors with clear sky. A blinking PPS LED alone does not establish valid UTC synchronization.

### 5.2. Configure time pulse and messages

Use u-blox u-center 2 with an existing 3.3 V USB–UART adapter, if available, or a temporary Pico USB-to-UART bridge. For a bridge, stop the logger application, forward binary bytes in both directions without text conversion, and use the same UART wiring. The bridge implementation belongs to the software guide; an adapter is not a required logger component. Check `UBX-MON-VER` first and select the interface description matching the installed M10 firmware. Use the configuration database (VALSET/VALGET), not legacy configuration commands without checking support.

Set the following parameters in the receiver configuration view (names follow M10 SPG 5.21; verify against the installed version). Start with RAM settings and read back each value; retain a configuration export. Save to a supported persistent layer such as battery-backed RAM if needed, and verify after a power cycle. Otherwise reapply settings at startup in the later firmware.

| Configuration item / group | Proposed value |
|---|---|
| CFG-UART1-BAUDRATE | 9600 for test; 38400 recommended if enabling multiple messages |
| CFG-UART1INPROT-UBX / OUTPROT-UBX | Enabled |
| CFG-RATE-MEAS | 1000 ms |
| CFG-RATE-NAV | 1 measurement cycle |
| CFG-TP-TP1_ENA | Enabled |
| CFG-TP-SYNC_GNSS_TP1 | Enabled |
| CFG-TP-ALIGN_TO_TOW_TP1 | Enabled |
| CFG-TP-TIMEGRID_TP1 | UTC |
| CFG-TP-POL_TP1 | Rising edge at time boundary |
| CFG-TP-PULSE_DEF | PERIOD |
| CFG-TP-PULSE_LENGTH_DEF | LENGTH |
| CFG-TP-PERIOD_TP1 / PERIOD_LOCK_TP1 | 1,000,000 µs each |
| CFG-TP-LEN_TP1 / LEN_LOCK_TP1 | 100,000 µs each |
| CFG-TP-USE_LOCKED_TP1 | Enabled |
| CFG-MSGOUT-UBX_NAV_PVT_UART1 | 1 per navigation epoch |
| CFG-MSGOUT-UBX_TIM_TP_UART1 | 1 per navigation epoch |
| CFG-MSGOUT-UBX_NAV_TIMEUTC_UART1 | Optional, 1 per epoch |
| NMEA output | Retain RMC/GGA for initial tests; disable unnecessary sentences for deployment |

If changing baud rate, reconnect at the new rate immediately and verify message reception. At 9600 baud, 8N1 allows at most about 960 bytes/s; restrict message output to avoid saturation. Leave receiver delay compensation at its documented default unless measured. Do not assume the same configuration keys or validity bits exist on every firmware revision.

![PPS and message association](schemes/gps_time_sync/pps_timing.svg)

PPS supplies an edge; the serial data identifies the corresponding time. In the cited M10 interface description `UBX-TIM-TP` describes the next pulse. Associate that message with its intended edge using receiver week/time-of-week, time-base and validity fields; do not simply assign the latest received NMEA timestamp to a pulse. Check `NAV-PVT` validDate, validTime, fullyResolved and time accuracy, and the TIM-TP UTC availability/time-base/lock fields where supported. Position fix and timing validity are separate. Handle leap seconds using receiver-provided UTC information rather than a hard-coded GPS–UTC offset. Reject ambiguous, missing or unlocked anchors. Verify message-to-edge association at the bench, including a minute/day rollover.

References: [SAM-M10Q integration manual][4], [M10 interface description, SPG 5.21][5], [SparkFun assembly guide][6], [u-center][7].

## 6. MicroPython connection test

Run this test separately before integrated recording. It displays serial data (factory NMEA output) and approximate intervals between rising PPS edges. After configuring UBX-only output, use u-center to inspect the binary messages, or retain NMEA during this test. Set `BAUD` to the configured value. The interrupt stores only a timestamp and counter; it does not print, allocate a buffer or write to storage. This is a connectivity test, not a precision timing implementation.

```python
from machine import UART, Pin, disable_irq, enable_irq
from time import ticks_us, ticks_diff, sleep_ms

BAUD = 9600
uart = UART(0, baudrate=BAUD, tx=Pin(0), rx=Pin(1), rxbuf=4096)
pps = Pin(2, Pin.IN)
last = 0
interval = 0
count = 0

def on_pps(pin):
    global last, interval, count
    now = ticks_us()
    if count:
        interval = ticks_diff(now, last)
    last = now
    count = (count + 1) & 0x3fffffff

pps.irq(trigger=Pin.IRQ_RISING, handler=on_pps, hard=True)
seen = 0
try:
    while True:
        if uart.any():
            data = uart.read()
            if data:
                print(data)  # raw bytes; sentence boundaries may span reads
        state = disable_irq()
        n, dt = count, interval
        enable_irq(state)
        if n != seen:
            print('PPS:', n, '| interval (us):', dt)
            seen = n
        sleep_ms(20)
finally:
    pps.irq(handler=None)
```

`ticks_us()` wraps; `ticks_diff()` is safe for these short intervals, not a substitute for a long-duration extended timer. Interrupt latency and printing overhead mean the displayed values are not proof of absolute UTC accuracy. The test has not been run on physical hardware.

## 7. Expected output

| Observation | Expected behaviour |
|---|---|
| Serial bytes | NMEA RMC/GGA or configured UBX messages |
| UTC | Valid date and time after receiver resolves UTC |
| Position | Valid latitude/longitude after navigation fix |
| PPS | Approximately one rising edge per second |
| PPS interval | Approximately 1,000,000 local microseconds; small deviations possible |
| Before valid time / during outage | Pulse may be absent or locally generated; do not treat it as a valid UTC anchor |

Example illustrative diagnostic: `PPS: 12 | interval (us): 1000018`. An interval of this size does not establish a stable 18 ppm error from one observation. Measure over many pulses.

## 8. Common timebase and UTC timestamping

![Common timebase for all sensors](schemes/gps_time_sync/common_timebase.svg)

Use the Pico's hardware monotonic timer (extended across wrap and with a new session ID after reboot). Capture each valid PPS edge in this timebase and attach its UTC second. A mapping between local time and UTC is updated using these anchors; it need not reset the RTC or change the timer during acquisition. The RTC may be initialized for human-readable filenames, but is not the precision timing reference.

Between two valid anchors `(L1,U1)` and `(L2,U2)`, where local and UTC times use consistent units:

`UTC(L) = U1 + (L - L1) × (U2 - U1) / (L2 - L1)`

This interpolation assumes approximately constant clock rate over the interval. Use extrapolation with an uncertainty estimate during outages; retain raw local timestamps so later observations can refine the mapping. Avoid interpolating across a reboot, missing-data discontinuity or unhandled leap second. Keep an unambiguous continuous time representation internally and convert to UTC with documented leap-second handling.

### 8.1. Independent acquisition rates and targets

| Measurement | Proposed initial acquisition | Timing accuracy target |
|---|---:|---:|
| Audio (between biologgers) | 24 or 48 kHz PCM | ≤100 µs pairwise; 1 ms fallback |
| Raw acceleration | 100–200 Hz, supported rate | ≤1 ms relative to audio |
| Gyroscope (BNO085) | 50–100 Hz | ≤1 ms relative to audio |
| Fused orientation (BNO085) | 25–50 Hz | 5–10 ms, after latency characterization |
| Magnetic field | 10–25 Hz | 10 ms |
| GNSS position | 1 Hz | 100 ms epoch assignment |
| Temperature, humidity, pressure | Every 5 s initially | 1 s |

These are engineering goals, not guaranteed performance. At 200 Hz, acceleration samples are 5 ms apart even if timestamp error is below 1 ms. Fused orientation (quaternion/attitude) is distinct from raw magnetic field. LSM303AGR lacks a gyroscope and is not equivalent to BNO085 fusion. Select supported output rates and verify actual intervals. BNO085 report timing, buffering and fusion latency must be characterized; use report timestamps/interrupts where available. For environmental forced measurements, record conversion start/end and use a defined representative epoch; for polled motion readings, account for output data age. Never timestamp only at SD write time.

Environmental sampling every 1–5 s is suitable for initial bathing and microhabitat tests. At 60 bytes per record, 5 s intervals require only 1.04 MB/day; 30 s requires 0.173 MB/day. Reduce the rate to 30 s or minutes only if measured response and power justify it. Use BME280 forced mode / SHT40 heater-off single shots; protect the sensor from immersion and condensation while allowing exposure to air. The enclosure and sensor response may limit the observed speed of humidity/temperature changes. Motion and environmental changes can support bathing detection but do not prove immersion.

## 9. Audio sampling clock and drift

![Alternative digital and analog audio paths](schemes/gps_time_sync/audio_paths.svg)

### 9.1. Default digital microphone

The IM69D129FV01 is a PDM microphone, not an I2S PCM microphone. Generate its clock using a hardware-timed interface (e.g. RP2350 PIO), capture PDM data using DMA, then low-pass filter and decimate to PCM. A 3.072 MHz PDM clock and decimation factor 64 yield nominal 48 kHz; factor 128 yields 24 kHz. Verify supported clock range and actual divider frequency, processing throughput and filter response. The microphone nominal low-frequency corner is 11 Hz; response at 6 Hz is not guaranteed flat. Refer to its own assembly guide for flex-board pad connections, supply and channel-select settings. Do not connect PPS to PDM CLK. [Infineon data sheet][8].

### 9.2. Alternative analog microphone

Use the existing ICS-40300/TLV2462IP circuit connected to GP26/ADC0. The RP2350 ADC hardware timer, FIFO and DMA determine acquisition, not Python loop timing. Direct 24/48 kHz acquisition or higher-rate acquisition followed by filtered decimation are alternatives; verify out-of-band aliasing as described in the analog microphone guide. Software cannot undo aliasing already present at the ADC. Keep the ADC clock configuration stable during each recording.

### 9.3. Measure sample timing for both paths

At each valid PPS edge, capture the local timer and corresponding cumulative sample position, including fractional sample phase or equivalent hardware timing where possible. For PDM, track raw clock/bit position and the decimation mapping, including filter group delay. For ADC, track conversion position and FIFO/DMA pipeline delay. Do not use the time when a DMA block completes or is written as the acquisition time of every sample. Maintain counters across WAV file boundaries; flag missing samples and start new timing segments when necessary. Use hardware capture or bounded-latency native handling; ordinary MicroPython callbacks are not a guarantee of 100 µs accuracy under load.

![Audio sample drift](schemes/gps_time_sync/sample_drift.svg)

| UTC (example) | Cumulative PCM sample position |
|---|---:|
| 12:00:00 | 0 |
| 12:00:01 | 48,001 |
| 12:00:02 | 96,002 |
| 12:00:03 | 144,003 |

`Actual sample rate = (N2 - N1) / (U2 - U1)`

`Drift (ppm) = (Actual rate / Nominal rate - 1) × 10^6`

The illustrative rate of 48,001 Hz is +20.83 ppm, or 1.8 s/day of nominal-timeline error. Estimate over multiple valid pulses; single-second integer counts quantize the estimate. The nominal sample periods are 41.67 µs at 24 kHz and 20.83 µs at 48 kHz. Measure path-dependent latency and retain metadata; correct timing via interpolation/resampling offline without changing original WAV files. Sample-rate stability, UTC accuracy and acoustic propagation are different quantities.

## 10. Synchronization modes

![Continuous and periodic synchronization](schemes/gps_time_sync/sync_modes.svg)

### 10.1. Continuous PPS – default

Keep GNSS active and capture valid PPS anchors throughout recording. Initialize UTC after valid timing is established and continuously update the UTC mapping and audio timing estimates. Do not repeatedly reset the Pico, GNSS receiver or microphone clocks. Continue uninterrupted acquisition when GNSS is temporarily invalid. This mode is the initial development and field-validation configuration, especially for comparison of calls across animals.

### 10.2. Periodic GNSS – energy-saving alternative

Use the same wiring, timebase and metadata. Obtain valid PPS anchors during synchronization windows; continue recording with local time between windows. Receiver power-saving control (supported M10 power mode or configured EXTINT host control) must be implemented and verified separately. Do not use GP3 to switch receiver supply or assume RST is a power switch. Leave INT disconnected until the host-control configuration, polarity and startup behaviour are verified. No additional power-switch hardware is assumed.

For residual oscillator error `d` in ppm and allowable holdover error `E` in µs:

`Maximum interval (s) = (E - initial uncertainty in µs) / |d|`

| Target error (single logger, ideal zero initial uncertainty) | 20 ppm | 1 ppm |
|---|---:|---:|
| 100 µs | 5 s | 100 s |
| 1 ms | 50 s | 1000 s |
| 10 ms | 500 s | 10,000 s |

Allow margin for temperature changes, initial error and GNSS reacquisition. Pairwise errors can add; a 100 µs pairwise target requires an appropriately smaller per-device budget. Periodic operation may save little power if the required interval is short. Use it only after measuring residual drift and energy consumption. Log holdover duration and uncertainty, flag periods exceeding target, and refine timestamps offline when a subsequent valid anchor is available.

### 10.3. AudioMoth reference

AudioMoth's standard GPS time-setting option corrects its real-time clock for scheduled recordings; AudioMoth GPS Sync instead retains timing observations throughout recording, producing WAV and CSV files for subsequent synchronization. Its documented precision is not a guarantee for this logger. Adopt the common-reference and metadata principles rather than resetting acquisition hardware periodically. [AudioMoth configuration guide][9], [GPS Sync][10].

## 11. SD card writing and Pico memory

![Double buffering and block writes](schemes/gps_time_sync/buffering.svg)

AudioMoth uses buffered SD writes (32 kB chunks are described by its developers [11]). Use a similar block-based approach, initially two 32 KiB PCM buffers, with hardware-timed acquisition and independent storage servicing. One fills while the other is written. DMA chaining/ring buffering, PDM conversion and scheduling belong in the software guide.

| Parameter | 24 kHz PCM | 48 kHz PCM |
|---|---:|---:|
| Data rate | 48,000 B/s | 96,000 B/s |
| Time represented by one 32 KiB buffer | 683 ms | 341 ms |
| Two 32 KiB buffers | 64 KiB | 64 KiB |
| Storage per hour | 172.8 MB | 345.6 MB |
| Storage per day | 4.1472 GB | 8.2944 GB |

Two PCM buffers consume 64/520 = 12.3% of total SRAM; 456 KiB remains theoretically before runtime, stacks, drivers, other buffers and allocation overhead. This is compatible in principle, not proof of available MicroPython heap. PDM raw packed data at 3.072 MHz is 384,000 B/s before decimation; raw buffers, filter state and possible packing overhead require additional RAM and timely processing. If ADC oversampling is used, budget its raw buffers too. Measure free heap and native memory requirements, allocate buffers at startup, and test worst-case card stalls, not only mean throughput. A two-buffer design has roughly one buffer interval to service a full buffer during steady acquisition, less overhead; use a larger ring if measured latency demands it. Never silently overwrite unread data.

Use block writes for audio and batched metadata, rotate WAV files (e.g. hourly, below filesystem/RIFF limits), preserve sample continuity across files and record overrun counts and gaps. Do not use SD write completion time for measurement timestamps. Avoid synchronous flushing on every sample; define a tested periodic flush and recovery policy. Record supply stability during writes. AudioMoth basic firmware source provides a reference for buffered recording [12].

## 12. Experimental validation

![Bench validation with a common acoustic source](schemes/gps_time_sync/validation.svg)

| Test | Procedure | Acceptance / record |
|---|---|---|
| Power and wiring | Verify rail and PPS waveform with oscilloscope or logic analyzer | 3.3 V logic, no unintended drive; correct UART direction |
| UTC association | Inspect TIM-TP and NAV-PVT with PPS across minute rollover | Correct UTC second, valid flags, no one-second offset |
| Clock drift | Capture valid PPS timer values for ≥1 h, then overnight at varying temperatures | Estimate ppm, residuals and timing uncertainty |
| Audio drift | Record continuously at both PCM rates and with each microphone path in separate trials | PPS-to-sample mapping; no unexplained gaps; actual sample rate |
| Pairwise alignment | Place two loggers equidistant from a common broadband click/chirp source; repeat at start/end and under load | Target ≤100 µs pairwise, fallback ≤1 ms; report measured offsets and spread |
| Propagation check | Repeat with a measured distance difference (e.g. 2 m) | Expected ~5.8 ms at 343 m/s; account for temperature and distance uncertainty |
| Motion timing | Apply a gentle repeatable tap to the test fixture, record audio and raw acceleration; repeat | Characterize relative offset, jitter, sample spacing and sensor latency; tap is not an absolute timing reference |
| GNSS loss | Temporarily obstruct reception without disturbing electronics, then restore | Continuous samples; invalid/holdover flags; measured drift and recovery |
| Storage stress | Record audio, GNSS, motion and environment simultaneously on the intended card for ≥24 h | No unreported loss; log maximum write latency, buffer occupancy, overrun and reset counters |
| Environmental transition | Test humidity/temperature changes around protected enclosure without immersing exposed boards | Determine useful sampling interval and response delay |

For acoustic alignment use broadband signals with identifiable transients; a 10 Hz periodic signal has a 100 ms period and can give ambiguous correlation peaks. For 100 µs validation, source-to-microphone distance mismatch should be well below 3.4 cm or independently corrected; microphone/filter delays also matter. Absolute UTC accuracy requires an independent calibrated timing reference; two loggers alone establish relative alignment. Record results for each hardware/firmware version. These full-system tests require the later recording software; the connection test in Section 6 does not implement them.

## 13. Intended software configuration (separate guide)

The application firmware may use MicroPython for configuration and scheduling, with hardware peripherals and native/PIO/DMA routines for time-critical acquisition. A JSON configuration file would expose microphone choice, PCM sample rate, sensor output rates, synchronization mode, accuracy targets, maximum holdover uncertainty, buffer size and file duration. The targets are acceptance criteria, not automatic guarantees. A proposed project structure is:

```text
biologger/
  config.json             # recording and timing targets
  main.py                 # initialization and scheduling
  gnss.py                 # receiver configuration, UTC validity
  synchronization.py      # PPS anchors, timer-to-UTC mapping
  audio.py                # common PCM acquisition interface
  audio_pdm.py            # digital microphone backend
  audio_adc.py            # analog microphone backend
  motion.py               # raw and fused measurements
  environment.py          # environmental measurements
  storage.py              # buffers, WAV rotation, metadata
  native/                 # timing-critical PIO/DMA/C if required
  postprocessing/         # UTC alignment, drift and latency correction
```

Proposed output: original WAV files; sensor records with local measurement time, sensor/device/session identifiers and quality flags; GNSS position records; synchronization records with UTC, local timer, cumulative sample position, phase, validity and uncertainty; gap/overrun logs and configuration/calibration metadata. Store timestamps with integer precision (e.g. microseconds or finer), not floating-point epoch seconds if precision is lost. Implement and validate these modules in the separate software guide.

## 14. Recommendation

| Parameter | Initial setting |
|---|---|
| GNSS interface | UART0 + dedicated PPS |
| Synchronization mode | Continuous PPS |
| Pairwise audio alignment target | ≤100 µs, fallback 1 ms |
| Motion timestamp alignment target | ≤1 ms for raw acceleration, measured latency accounted for |
| Environmental interval | 5 s initially; evaluate 1–30 s experimentally |
| Audio | Digital PDM or alternative ADC; 24/48 kHz PCM |
| PCM buffering | Two 32 KiB buffers initially; increase if measured stalls require |
| Clock correction | Local-to-UTC mapping and offline audio drift correction |

No new logger electronics are introduced. The proposed pin allocation, timing accuracy, RAM budget and acquisition/storage performance have not been physically validated. Confirm the full device pinout and run the experimental tests before field deployment.

## References

1. [SparkFun SAM-M10Q hardware overview][1]
2. [u-blox SAM-M10Q data sheet, UBX-22013293][2]
3. [Raspberry Pi Pico series documentation][3]
4. [SAM-M10Q integration manual, UBX-22020019][4]
5. [u-blox M10 SPG 5.21 interface description][5] (use installed firmware's version)
6. [SparkFun hardware assembly][6]
7. [u-blox u-center][7]
8. [Infineon IM69D129FV01 data sheet][8]
9. [AudioMoth configuration guide][9]
10. [AudioMoth GPS Sync][10]
11. [Open Acoustic Devices discussion of synchronization and 32 kB SD writes][11]
12. [AudioMoth basic firmware source][12]
13. [MicroPython RP2 quick reference](https://docs.micropython.org/en/latest/rp2/quickref.html)

[1]: https://docs.sparkfun.com/SparkFun_u-blox_SAM-M10Q/hardware_overview/
[2]: https://content.u-blox.com/sites/default/files/documents/SAM-M10Q_DataSheet_UBX-22013293.pdf
[3]: https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html
[4]: https://content.u-blox.com/sites/default/files/documents/SAM-M10Q_IntegrationManual_UBX-22020019.pdf
[5]: https://content.u-blox.com/sites/default/files/documents/u-blox-M10-SPG-5.21_InterfaceDescription_UBXDOC-304424225-20430.pdf
[6]: https://docs.sparkfun.com/SparkFun_u-blox_SAM-M10Q/hardware_assembly/
[7]: https://www.u-blox.com/en/product/u-center
[8]: https://www.infineon.com/assets/row/public/documents/30/49/infineon-im69d129f-datasheet-en.pdf
[9]: https://www.openacousticdevices.info/config-app-guide
[10]: https://www.openacousticdevices.info/gps-sync
[11]: https://www.openacousticdevices.info/group/support-forum/discussion/ceb2e58e-aa59-43a3-a2a5-9226fd289534
[12]: https://github.com/OpenAcousticDevices/AudioMoth-Firmware-Basic/blob/master/src/main.c
