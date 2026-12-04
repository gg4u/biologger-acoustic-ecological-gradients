# microSD storage – Adafruit 4682 and Raspberry Pi Pico 2 W

The biologger must continuously record audio and retain synchronized motion, ecological and GNSS measurements. Storage must not determine the sampling clock or delay acquisition timestamps. This guide covers assembly, card preparation and storage validation; integrated acquisition, DMA management and recovery software are reserved for the implementation guide.

| Expected problem | Consequence | Design response |
|---|---|---|
| Variable card write latency | Audio buffer overflow despite adequate average speed | Buffered block writing; measure latency tails |
| Concurrent sensor logging | Bus or CPU contention | Independent acquisition and queued storage |
| Power supply transients | Reset, corrupted files or analog noise | Short wiring, shared ground, measure supply under load |
| Unexpected power loss | Incomplete WAV header or filesystem corruption | Segmented files, periodic synchronization to disk, recovery tests |
| Timestamping at write time | Incorrect alignment with motion and GNSS | Timestamp acquisition, preserve sample counts |
| Card capacity and file limits | Interrupted deployment | Budget all streams; rotate WAV files |

## 1. Component description

| Component | Quantity | Purpose |
|---|---:|---|
| Adafruit 4682 (Mouser 485-4682) | 1 | microSD SPI/SDIO breakout |
| Compatible microSD card | 1 | Removable data storage |
| Raspberry Pi Pico 2 W | 1 | Hardware SPI controller and acquisition |

Use hardware SPI initially. The breakout supports SDIO, but the Pico 2 W has no dedicated SDIO controller; a PIO-based implementation would add complexity. The intended PCM throughput is modest, and SPI should be evaluated before considering SDIO.

## 2. Wiring diagram

![SPI wiring](schemes/microSD_storage/wiring.svg)

Green: 3.3 V; dark gray: ground; blue: SPI signals. The diagram is logical, not a physical board layout.

## 3. Wiring table

| Adafruit 4682 terminal | Pico 2 W | Physical pin | Direction |
|---|---|---:|---|
| 3V | 3V3 OUT | 36 | Supply |
| GND | GND | 23 | Common ground |
| SO (D0) | GP16 / SPI0 RX (MISO) | 21 | Card → Pico |
| CS (D3) | GP17 / GPIO | 22 | Pico → card |
| CLK | GP18 / SPI0 SCK | 24 | Pico → card |
| SI (CMD) | GP19 / SPI0 TX (MOSI) | 25 | Pico → card |
| D1, DAT2, DET | Not connected | — | Not required |

The breakout has onboard pull-ups. DET is optional and is high when a card is inserted; leave it disconnected in this configuration. CS is active low and is managed by the SPI card driver as a GPIO.

![Peripheral allocation](schemes/microSD_storage/peripherals.svg)

| Interface | GPIO allocation |
|---|---|
| GNSS UART0 and PPS | GP0, GP1, GP2; optional GP3 |
| Auxiliary I2C0 | GP4, GP5 |
| BNO085 I2C1 fallback | GP6, GP7 |
| BNO085 INT/RST | GP8, GP9 |
| Digital microphone PDM | GP10, GP11 |
| Optional LoRa SPI1 | GP12–GP15 |
| microSD SPI0 | GP16–GP19 |
| LoRa RST/DIO0 | GP20, GP21 |
| Alternative analog microphone ADC0 | GP26 |

Note: SPI0 is dedicated to microSD storage, while SPI1 is reserved for optional LoRa communication. 
Verify the proposed PDM allocation against the final digital microphone guide; only one microphone acquisition path is assumed.

## 4. Interface specifications

| Parameter | Specification |
|---|---|
| Supply and logic | 3.3 V only |
| Interface | SPI, mode 0 (CPOL=0, CPHA=0) |
| Initialization clock | 100 kHz in the referenced MicroPython driver |
| Initial operating SPI clock | 4 MHz (experimental starting point) |
| Alternative operating clocks | 1.32, 8, 12 MHz, subject to validation |
| Card sector size | 512 bytes (logical blocks) |
| Filesystem | FAT32 initially; verify firmware support |
| Audio format | Mono, 16-bit PCM WAV |
| Pico 2 W SRAM | 520 KiB total |

The nominal SPI bit rate is not the sustained file-writing throughput. Command overhead, FAT updates and internal card operations reduce effective speed.

## 5. Assembly and card preparation

1. Disconnect power. Solder headers if required, and inspect for shorts or cold joints.
2. Connect 3V and GND, then SO, CS, CLK and SI according to Section 3. Never connect 5 V, VBUS or VSYS to the breakout's 3V pin.
3. Keep SPI wires short and away from the analog microphone input and GNSS antenna. Return card currents through digital GND, not the microphone AGND wiring. Grounds remain electrically common through the Pico.
4. Insert the card before power-on. Start with a known-good card. Back up existing files before formatting.
5. Prepare a single FAT32 partition using a computer. SDXC cards (64 GB and above) are normally supplied as exFAT; stock MicroPython FAT support must not be assumed to mount exFAT. A compatible FAT32 formatter may be needed. Use a conventional MBR partition layout for the initial test. Do not format automatically on a mount error.
6. Power the Pico and measure the 3.3 V supply during card activity. The Pico documentation recommends keeping external load on 3V3 OUT below 300 mA; available margin depends on the system and supply. Check the combined GNSS, microphone, sensors and card load including transients. An oscilloscope can reveal dips missed by a multimeter.

Secure the card and wiring against vibration. Test enclosure protection against moisture before deployment; the breakout is not waterproof.

## 6. MicroPython connection test

Install `sdcard.py` from [MicroPython's SPI SD card driver](https://github.com/micropython/micropython-lib/blob/master/micropython/drivers/storage/sdcard/sdcard.py) in `/lib` on the Pico internal flash. This is the MicroPython driver, not the CircuitPython `adafruit_sdcard` library. The referenced driver accepts the `baudrate` argument and initializes the card at low speed before switching to the requested operating speed.

Run the following test from the REPL or a script. It creates a new file without overwriting existing data and checks the contents after writing.

```python
from machine import Pin, SPI
import os
import sdcard
try:
    import vfs
except ImportError:
    import os as vfs

spi = SPI(0, baudrate=100_000, polarity=0, phase=0,
          sck=Pin(18), mosi=Pin(19), miso=Pin(16))
cs = Pin(17, Pin.OUT, value=1)
sd = sdcard.SDCard(spi, cs, baudrate=4_000_000)
vfs.mount(vfs.VfsFat(sd), '/sd')

path = '/sd/connection_test.txt'
if 'connection_test.txt' in os.listdir('/sd'):
    raise RuntimeError('Test file exists; rename or remove it first.')
message = b'Biologger SD test\n'
with open(path, 'wb') as f:
    if f.write(message) != len(message):
        raise OSError('Short write')
    f.flush()
os.sync()
with open(path, 'rb') as f:
    assert f.read() == message, 'Read-back mismatch'
print('SD mounted; read-back OK')
info = os.statvfs('/sd')
print('Free bytes:', info[1] * info[4])
```

Leave the card mounted for Section 8. When finished, close all files, call `os.sync()` and `vfs.umount('/sd')`, then power down before removing the card. If a particular MicroPython build lacks `os.sync`, verify its filesystem synchronization API before continuing.

## 7. Expected output

```text
SD mounted; read-back OK
Free bytes: <actual free capacity>
```

| Symptom | Check |
|---|---|
| `no SD card` or initialization error | Supply, card seating, CS, CLK and SO/SI wiring |
| Mount error after card initialization | Filesystem, partition layout, firmware compatibility |
| Intermittent I/O errors | Wiring length, SPI speed, supply dips, card condition |
| Read-back mismatch | Reject the current configuration; investigate card and electrical integrity |

A successful mount alone does not establish suitability for continuous recording.

## 8. Storage performance validation

![Storage test sequence](schemes/microSD_storage/validation.svg)

Use 32 KiB blocks, as proposed in the GPS guide. The test measures block-write latency, periodic flush latency, file close and filesystem synchronization, then verifies each block. It uses synthetic data rather than live acquisition. Run it after Section 6 with sufficient free space. A 256-block test writes 8 MiB; repeat with larger counts and different cards, SPI clocks and remaining capacities.

```python
import time
import os
import gc
import struct

BLOCK = 32 * 1024
N = 256
FLUSH_EVERY = 32
path = '/sd/latency_test.bin'
if 'latency_test.bin' in os.listdir('/sd'):
    raise RuntimeError('Test file exists; rename or remove it first.')
info = os.statvfs('/sd')
if info[1] * info[4] < N * BLOCK + 1024 * 1024:
    raise OSError('Insufficient free space for test')

pattern = bytearray(BLOCK)
for j in range(4, BLOCK):
    pattern[j] = (j * 17 + 3) & 255
lat = [0] * N
flush_max = 0
max_iteration = 0
gc.collect()
print('Free heap before test:', gc.mem_free())
start = time.ticks_ms()
f = open(path, 'wb')
try:
    for i in range(N):
        iteration = time.ticks_us()
        struct.pack_into('<I', pattern, 0, i)
        t = time.ticks_us()
        if f.write(pattern) != BLOCK:
            raise OSError('Short write')
        lat[i] = time.ticks_diff(time.ticks_us(), t)
        if (i + 1) % FLUSH_EVERY == 0:
            t = time.ticks_us()
            f.flush()
            os.sync()
            flush_max = max(flush_max, time.ticks_diff(time.ticks_us(), t))
        max_iteration = max(max_iteration,
                            time.ticks_diff(time.ticks_us(), iteration))
finally:
    t = time.ticks_us()
    f.close()
    os.sync()
    close_us = time.ticks_diff(time.ticks_us(), t)
elapsed = time.ticks_diff(time.ticks_ms(), start)
lat.sort()
p99 = lat[(99 * N + 99) // 100 - 1]
print('Throughput kB/s:', N * BLOCK / max(elapsed, 1))
print('Write p99 ms:', p99 / 1000)
print('Max write ms:', lat[-1] / 1000)
print('Max flush+sync ms:', flush_max / 1000)
print('Max iteration ms:', max_iteration / 1000)
print('Close+sync ms:', close_us / 1000)

readbuf = bytearray(BLOCK)
with open(path, 'rb') as f:
    for i in range(N):
        struct.pack_into('<I', pattern, 0, i)
        if f.readinto(readbuf) != BLOCK or readbuf != pattern:
            raise OSError('Data mismatch at block %d' % i)
    assert not f.read(1), 'Unexpected trailing data'
print('All blocks verified')
```

The throughput calculation uses decimal kB/s. The benchmark includes flush and close time in average throughput but reports their individual delays separately. The repeated byte pattern is a basic integrity test, not a full card-capacity or authenticity test. After unmounting and power cycling, verify the saved file on a computer or repeat read-back before deleting test files.

Illustrative output (not measured):

| Metric | Example | Interpretation |
|---|---:|---|
| Sustained throughput | 300 kB/s | Above the audio-only requirement at 48 kHz |
| 99th percentile block write | 110 ms | Typical upper-tail latency |
| Maximum block write | 190 ms | Compare with remaining buffer capacity |
| Maximum iteration including flush | 280 ms | Less than one 32 KiB buffer duration at 48 kHz, but limited margin |
| Close + sync | 350 ms | May exceed one buffer duration; test file rotation under acquisition |
| Data integrity | All blocks verified | Required |

Do not treat these examples as acceptance thresholds. Target sustained throughput with margin (initially at least twice the measured combined data rate), no corrupt or missing records, and buffer occupancy below capacity during the worst observed stalls. Repeat for hours, with the card partially filled and while all peripherals operate. The standalone benchmark does not prove that the integrated recorder can withstand the observed delays.

## 9. Continuous recording strategy

![Double buffering](schemes/microSD_storage/buffering.svg)

Use hardware-timed acquisition (PDM/PIO and DMA for the digital microphone, ADC FIFO and DMA for the analog alternative). Convert digital microphone PDM to PCM before WAV storage. AudioMoth provides a useful precedent for block-based card writing and separate GPS synchronization metadata. Its developers describe continuous writing in 32 KB chunks; the exact buffer configuration here is a proposed Pico implementation, not a direct port.

| Parameter | 24 kHz | 48 kHz |
|---|---:|---:|
| Mono PCM rate | 48,000 B/s | 96,000 B/s |
| 32 KiB PCM buffer duration | 682.7 ms | 341.3 ms |
| Two 32 KiB PCM buffers | 64 KiB | 64 KiB |

Two buffers occupy 12.3% of the Pico's 520 KiB total SRAM, leaving 456 KiB before runtime, stacks, DMA/PDM conversion, filesystem, sensor queues and other allocations. Available MicroPython heap is smaller; measure it under the final workload. Preallocate buffers and avoid allocating memory in timing-critical paths. A 32 KiB chunk is 64 logical card sectors, but a filesystem write is not necessarily a single card transaction.

While one buffer is written, the other receives samples. With simple ping-pong buffering, the available time to release a full buffer is approximately one buffer duration, not two. Auxiliary streams and filesystem work consume part of this margin. If measured stalls exceed the available slack, use a larger ring buffer if memory permits or improve the storage path. Faster SPI alone may not eliminate internal card stalls.

| Independent problem | Required response |
|---|---|
| UTC clock drift | GNSS PPS anchors and local time-to-UTC mapping |
| Audio sampling drift | Sample indices and PPS timing; offline correction if required |
| Storage stalls | Buffered writes, monitoring and explicit overflow reporting |

Never reset the sampling clock to accommodate a card write. Do not timestamp audio or sensor readings at write time. Keep cumulative sample indices, acquisition timestamps, dropped-sample counters and file boundary metadata. Actual implementation is reserved for the recording software guide.

## 10. Storage capacity and file organization

For uncompressed mono 16-bit PCM, `bytes = sampling rate × 2 × duration in seconds`.

| Duration | 24 kHz | 48 kHz |
|---|---:|---:|
| 1 hour | 172.8 MB | 345.6 MB |
| 24 hours | 4.1472 GB | 8.2944 GB |
| 7 days | 29.0304 GB | 58.0608 GB |
| 30 days | 124.416 GB | 248.832 GB |

| Nominal card capacity | 24 kHz audio only | 48 kHz audio only |
|---:|---:|---:|
| 64 GB | 15.4 days | 7.7 days |
| 128 GB | 30.9 days | 15.4 days |
| 256 GB | 61.7 days | 30.9 days |
| 512 GB | 123.5 days | 61.7 days |

Decimal units; these are theoretical upper bounds. Verify the chosen card capacity with the actual driver and filesystem. Allow reserve space for filesystem overhead, sensor data, metadata and safe file rotation. Do not deploy based on nominal capacity alone.

Example auxiliary storage budget (illustrative record lengths, decimal units):

| Stream | Rate | Bytes per record | MB/day |
|---|---:|---:|---:|
| Raw acceleration | 200 Hz | 40 | 691.2 |
| Gyroscope | 100 Hz | 40 | 345.6 |
| Orientation | 50 Hz | 48 | 207.36 |
| Magnetometer | 25 Hz | 40 | 86.4 |
| Environment | Every 5 s | 60 | 1.0368 |
| GNSS position | 1 Hz | 80 | 6.912 |
| PPS metadata | 1 Hz | 80 | 6.912 |
| Total | — | — | 1,345.4208 |

Actual CSV lengths and enabled reports determine the budget. This example adds about 1.35 GB/day and 15.57 kB/s, yielding combined rates of about 63.6 or 111.6 kB/s at 24 or 48 kHz. Compact binary motion records can reduce storage while preserving accuracy. Environmental logging every 5 s is inexpensive and supports observation of rapid habitat transitions; do not assume sensors can detect immersion without enclosure validation.

![Storage organization](schemes/microSD_storage/storage_architecture.svg)

Suggested layout (not implemented here):

```text
/deployment_001/
  config.json
  audio/
    000001.wav
    000002.wav
  motion.csv
  environment.csv
  gnss.csv
  timing.csv
  events.csv
  calibration.json
  manifest.csv
```

Use device and deployment identifiers, file sequence, actual acquisition start time and cumulative sample range in the manifest. Record UTC validity and timing uncertainty, missing samples, calibration coefficients and configuration. Store original WAVs and timing metadata separately. Prefer local monotonic timestamps plus UTC anchors; derive corrected UTC consistently in post-processing. The planned software can read a JSON configuration, but this guide does not implement it.

FAT32 limits individual files to 4 GiB minus one byte; ordinary RIFF WAV also uses 32-bit size fields. Segment recordings into consecutive files (e.g. 30 or 60 minutes), without stopping acquisition or resetting cumulative sample indices. At 48 kHz, a one-hour WAV is about 345.6 MB. File close, header updates, flush and opening the next file must be included in the latency budget.

## 11. Experimental validation

| Test | Procedure | Acceptance |
|---|---|---|
| Card integrity | Read back indexed blocks, verify on computer after power cycle | No mismatch |
| Sustained throughput | Repeat Section 8 at selected SPI speed and card fill levels | Margin over combined data rate |
| Worst-case latency | Log write, flush, close and rotation delays | No buffer overflow under integrated load |
| Concurrent recording | Run audio, GNSS, motion and environment with storage for hours | No unexplained sample or record loss |
| Audio continuity | Record stable test tone and inspect sample counts, waveform and timing | No unexplained gaps or discontinuities |
| Synchronization | Monitor PPS capture during writes and compare audio/sensor timing | Meet GPS guide targets or explicitly flag degraded accuracy |
| Analog interference | Compare quiet recordings and spectra with card idle and writing, same gain and enclosure | No unacceptable added noise or periodic artifacts |
| Power integrity | Observe 3.3 V rail and current during concurrent writes and GNSS activity | No resets, unacceptable dips or excess current |
| Power interruption | On a spare backed-up test card, interrupt power during a test recording; inspect filesystem and recovery | Quantify loss and recovery; no silent corruption accepted |

For analog audio compare noise in the infrasonic band as well as broadband spectra. For both microphone paths check continuous sample counts and buffer overflow events. Use the same card type, capacity, enclosure and power supply intended for deployment. Power interruption can corrupt data or the filesystem; do not perform this test on field data. Periodic flushing reduces the exposure window but does not guarantee persistence through power loss. Full recovery and WAV header repair belong in the software guide.

## 12. Recommendation

| Parameter | Initial setting |
|---|---|
| Storage interface | SPI0 |
| GPIO | GP16 MISO, GP17 CS, GP18 SCK, GP19 MOSI |
| Operating SPI clock | 4 MHz, adjust after testing |
| Filesystem | FAT32, verified on actual card |
| PCM block size | 32 KiB |
| Audio buffers | Two blocks initially; expand if measured stalls require |
| WAV segmentation | 30–60 minutes initially |
| Environmental interval | 5 s initially |
| Timing | Acquisition timestamps and PPS metadata, independent of writes |

Use the existing Adafruit 4682. Select the card and buffer capacity based on sustained throughput, latency tails, power stability and data integrity rather than advertised speed. The assembly and tests have not been physically validated; all performance examples are illustrative. No additional logger electronics are introduced.

### References

- [Adafruit 4682 product and pinout](https://learn.adafruit.com/adafruit-microsd-spi-sdio/pinouts)
- [Raspberry Pi Pico series specifications](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html)
- [Pico 2 W datasheet](https://datasheets.raspberrypi.com/picow/pico-2-w-datasheet.pdf)
- [MicroPython SPI SD driver](https://github.com/micropython/micropython-lib/blob/master/micropython/drivers/storage/sdcard/sdcard.py)
- [MicroPython filesystem interface](https://docs.micropython.org/en/latest/library/vfs.html)
- [MicroPython OS services](https://docs.micropython.org/en/latest/library/os.html)
- [AudioMoth GPS Sync](https://www.openacousticdevices.info/gps-sync)
- [AudioMoth developer discussion of block writing](https://www.openacousticdevices.info/group/support-forum/discussion/ceb2e58e-aa59-43a3-a2a5-9226fd289534)
