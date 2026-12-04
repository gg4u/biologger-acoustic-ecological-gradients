# Auxiliary sensors – ecological gradients and motion

The goal of this guide is to assemble and validate auxiliary sensors for the Raspberry Pi Pico 2 W elephant acoustic biologger. Environmental sensors measures the conditions around the logger.
Motion sensors measures animal movement and spatial orientation, and they can also help detect who's the emitter. 

## 1. Component description

| Component | Quantity | Purpose |
|---|---:|---|
| Adafruit BME280 (2652) | 1 | Temperature, relative humidity and atmospheric pressure |
| Adafruit SHT40 (4885) | Optional | Alternative temperature and humidity measurement; no pressure |
| Adafruit BNO085 (4754) | 1 | Acceleration, angular velocity, magnetic field and fused orientation |
| Adafruit LSM303AGR (4413) | Optional | Alternative accelerometer and magnetometer; no gyroscope |
| Raspberry Pi Pico 2 W | 1 | Sensor acquisition |
| Existing jumper wires or STEMMA QT cables | As required | Power and signal connections |

The optional sensors can also be used alongside the primary sensors for comparison. Their addresses do not conflict. The LSM303AGR is a candidate for lower-power monitoring; actual breakout-board current depends on settings and must be measured.

## 2. Wiring diagram

![Shared I2C bus](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_shared.svg)

Green: 3.3 V supply. Dark gray: digital ground. Blue: SDA. Orange: SCL. Purple: interrupt and reset. The diagrams are logical connections, not physical board layouts.

## 3. Wiring table

| Breakout terminal | Pico 2 W | Physical pin |
|---|---|---:|
| VIN (all boards) | 3V3 OUT | 36 |
| GND (all boards) | GND | 8 |
| SDA (BME280: SDI) | GP4 / I2C0 SDA | 6 |
| SCL (BME280: SCK) | GP5 / I2C0 SCL | 7 |
| BNO085 INT | GP14 | 19 |
| BNO085 RST | GP15 | 20 |

These are proposed GPIO assignments; verify against the complete logger pin allocation before assembly. GP26 / ADC0 (pin 31) remains reserved for the microphone. Keep sensor return currents away from the microphone AGND connection. Do not connect breakout VIN to VBUS or VSYS in this configuration, or connect 3Vo outputs together.

## 4. Interface specifications

| Parameter | Specification |
|---|---|
| Interface | I2C, 7-bit addresses |
| Supply and logic | 3.3 V |
| Initial environmental bus speed | 100 kHz |
| BNO085 test bus speed | 400 kHz; validate experimentally |
| BME280 address | 0x77 default; 0x76 alternate |
| SHT40 address | 0x44 |
| BNO085 address | 0x4A default; 0x4B alternate |
| LSM303AGR addresses | 0x19 accelerometer; 0x1E magnetometer |

| Sensor | Nominal chip specifications |
|---|---|
| BME280 | −40 to +85 °C; 0–100 %RH; 300–1100 hPa |
| SHT40 | −40 to +125 °C; 0–100 %RH |
| BNO085 | 3-axis acceleration, angular velocity, magnetic field; onboard sensor fusion |
| LSM303AGR | Acceleration ranges ±2/4/8/16 g; magnetic field range ±50 gauss (±5000 µT) |

Operating ranges are not accuracy guarantees. Consult manufacturer accuracy curves and validate the installed sensors. I2C clock frequency is not the sensor sampling frequency.

## 5. Instructions for assembling the sensors

### 5.1. Shared power and I2C

Disconnect power before wiring. Connect one sensor at a time using Section 3, then test it before adding another. SDA and SCL are shared in parallel. The breakouts include pull-ups; do not add resistors initially. Parallel pull-ups reduce effective resistance; check signal rise time and low-level voltage if communication is unreliable. Keep wires short and away from analog microphone wiring.

### 5.2. BME280 – environmental conditions

![BME280 wiring](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_BME280.svg)

Connect VIN, GND, SDI and SCK. Leave CS and SDO at their default I2C settings. The default address is 0x77; the address jumper can select 0x76. Mount the board with exposure to ambient air, away from battery and processor heating, and protect the sensing opening from liquid water without sealing it from the atmosphere.

### 5.3. SHT40 – optional temperature and humidity

![SHT40 wiring](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_SHT40.svg)

Connect VIN, GND, SDA and SCL. Use the normal unheated measurement mode for ecological monitoring. The heater changes local temperature and humidity; if used to recover from condensation, flag affected measurements and allow recovery before logging.

### 5.4. BNO085 – movement and orientation

![BNO085 wiring](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_BNO085.svg)

Connect the four I2C/power wires and INT and RST as shown. Leave PS0 and PS1 at their default I2C selection (both low). Leave DI at its default address selection. Mount rigidly and record the board's axes relative to the logger and animal attachment orientation.

The BNO085 uses non-standard I2C clock stretching. An address scan alone does not establish reliable operation. Test this sensor independently at 400 kHz before sharing the bus. If it stalls other sensors, use the separate I2C controller described in Section 5.6.

### 5.5. LSM303AGR – optional motion sensor

![LSM303AGR wiring](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_LSM303AGR.svg)

Connect VIN, GND, SDA and SCL. Leave CSA and CSM at their default I2C settings; leave interrupt outputs unconnected for polling. Both internal I2C addresses should appear. Use the accelerometer for motion and the magnetometer for magnetic heading estimates; without a gyroscope, dynamic orientation estimates are more limited.

### 5.6. Alternative bus allocation

![Separate motion and environmental I2C buses](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_split.svg)

If the BNO085 disrupts shared communication, move only its SDA and SCL wires to GP6 (physical pin 9) and GP7 (physical pin 10), respectively, and use I2C1. Keep power, ground, INT and RST unchanged. The other sensors remain on I2C0. This isolates bus transactions, but does not itself resolve a BNO085 protocol incompatibility. If errors persist, evaluate the manufacturer's SPI interface with a suitable driver and a separate verified pin allocation, or use the LSM303AGR for the measurements it supports.

## 6. MicroPython connection tests

Run tests independently from the REPL before integrating acquisition. External drivers must match MicroPython, not CircuitPython. Copy the indicated driver modules to the Pico filesystem and retain their version information. The code below has not been executed on physical hardware.

### 6.1. I2C address scan

```
from machine import I2C, Pin

bus = I2C(0, sda=Pin(4), scl=Pin(5), freq=100_000)
print([hex(a) for a in bus.scan()])
```

For the BNO085-only test, use 400_000 Hz. For the split bus, use `I2C(1, sda=Pin(6), scl=Pin(7), freq=400_000)` for the BNO085. Do not create two bus objects on the same pins with competing configurations.

### 6.2. BME280

Install `bme280_float.py` from [robert-hh/BME280](https://github.com/robert-hh/BME280). This driver returns compensated temperature (°C), pressure (Pa) and humidity (%RH).

```
from machine import I2C, Pin
from time import sleep_ms
from bme280_float import BME280

bus = I2C(0, sda=Pin(4), scl=Pin(5), freq=100_000)
assert bus.readfrom_mem(0x77, 0xD0, 1) == b'\x60'
bme = BME280(i2c=bus, address=0x77)
while True:
    t, p, rh = bme.read_compensated_data()
    print('T: %.2f C | P: %.2f hPa | RH: %.2f %%' % (t, p/100, rh))
    sleep_ms(1000)
```

If the address jumper selects 0x76, change both address references.

### 6.3. SHT40

The following direct I2C test uses the high-precision, heater-off command and validates both CRC bytes.

```
from machine import I2C, Pin
from time import sleep_ms

bus = I2C(0, sda=Pin(4), scl=Pin(5), freq=100_000)

def crc8(data):
    crc = 0xff
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = ((crc << 1) ^ 0x31) & 0xff if crc & 0x80 else (crc << 1) & 0xff
    return crc

while True:
    bus.writeto(0x44, b'\xfd')
    sleep_ms(10)
    d = bus.readfrom(0x44, 6)
    if crc8(d[:2]) != d[2] or crc8(d[3:5]) != d[5]:
        print('CRC error')
    else:
        t = -45 + 175 * int.from_bytes(d[:2], 'big') / 65535
        rh = -6 + 125 * int.from_bytes(d[3:5], 'big') / 65535
        print('T: %.2f C | RH: %.2f %%' % (t, max(0, min(100, rh))))
    sleep_ms(1000)
```

### 6.4. BNO085

Use [bradcar/bno08x_i2c_spi_MicroPython](https://github.com/bradcar/bno08x_i2c_spi_MicroPython), API version 1.1 family. Follow its installation instructions for `bno08x` and `i2c` modules. The driver requires INT and RST. Its author reports testing on Pico 2 W with BNO086; the BNO085 configuration below still requires verification.

```
from machine import I2C, Pin
from bno08x import *
from i2c import BNO08X_I2C
from time import ticks_ms, ticks_diff

bus = I2C(0, sda=Pin(4), scl=Pin(5), freq=400_000)
bno = BNO08X_I2C(bus, address=0x4a,
                 int_pin=Pin(14, Pin.IN, Pin.PULL_UP),
                 reset_pin=Pin(15, Pin.OUT))
bno.acceleration.enable(20)
bno.gyro.enable(20)
bno.magnetic.enable(10)
bno.quaternion.enable(20)
last = ticks_ms()
while True:
    bno.update_sensors()
    if ticks_diff(ticks_ms(), last) >= 500:
        last = ticks_ms()
        print('A:', tuple(bno.acceleration))
        print('G:', tuple(bno.gyro))
        print('M:', tuple(bno.magnetic))
        print('Q:', tuple(bno.quaternion))
```

Allow the reports to initialize. Acceleration includes gravity (m/s²); gyro is rad/s; magnetic field is µT; quaternion is dimensionless, scalar-first in this driver's tuple API. For logging, retain fresh reports (`.updated`, `.full`) and the sensor timestamps, rather than repeatedly storing cached values. Do not sleep for long periods in the packet servicing loop.

### 6.5. LSM303AGR

Direct register test: accelerometer 50 Hz, ±2 g, high-resolution mode; magnetometer 10 Hz, continuous mode. Block data update is enabled on both devices.

```
from machine import I2C, Pin
from time import sleep_ms
from struct import unpack

bus = I2C(0, sda=Pin(4), scl=Pin(5), freq=100_000)
a, m = 0x19, 0x1e
assert bus.readfrom_mem(a, 0x0f, 1) == b'\x33'
assert bus.readfrom_mem(m, 0x4f, 1) == b'\x40'
bus.writeto_mem(a, 0x20, b'\x47')
bus.writeto_mem(a, 0x23, b'\x88')
bus.writeto_mem(m, 0x62, b'\x10')
bus.writeto_mem(m, 0x60, b'\x00')
sleep_ms(200)
while True:
    if bus.readfrom_mem(a, 0x27, 1)[0] & 8:
        raw = unpack('<hhh', bus.readfrom_mem(a, 0x28 | 0x80, 6))
        acc = tuple((v >> 4) * 0.001 * 9.80665 for v in raw)
        print('A (m/s2):', acc)
    if bus.readfrom_mem(m, 0x67, 1)[0] & 8:
        raw = unpack('<hhh', bus.readfrom_mem(m, 0x68, 6))
        print('M (uT):', tuple(v * 0.15 for v in raw))
    sleep_ms(200)
```

The scaling applies to the specified modes only. The slow print loop is for connection testing, not full-rate acquisition.

## 7. Expected output

| Test | Illustrative result | Expected behavior |
|---|---|---|
| I2C scan, primary boards | `['0x4a', '0x77']` | Both addresses detected |
| I2C scan, all boards | `['0x19', '0x1e', '0x44', '0x4a', '0x77']` | Five addresses detected |
| BME280 | 23.50 °C, 1008.20 hPa, 48.00 %RH | Plausible ambient conditions |
| SHT40 | 23.60 °C, 48.30 %RH | Similar conditions when colocated |
| Acceleration | (0.02, −0.03, 9.81) m/s² | Norm approximately 9.81 at rest |
| Gyroscope | (0.01, 0.00, −0.01) rad/s | Near zero at rest |
| Magnetometer | (20, 5, 40) µT | Changes with rotation; magnitude reasonably stable away from interference |
| Quaternion | (1, 0, 0, 0) in reference pose | Norm approximately 1; changes with rotation |

Values are examples, not measured results or acceptance thresholds. Quaternion components depend on actual orientation and reference frame.

## 8. Calibration and experimental validation

### 8.1. Equipment

| Equipment | Purpose |
|---|---|
| Reference thermometer and hygrometer | Environmental comparison |
| Local station-pressure reference or reference barometer | Pressure comparison |
| Stable flat surface, square block and angle markings | Accelerometer and orientation checks |
| Nonmagnetic support and known heading | Magnetometer checks |
| Multimeter and existing audio recording setup | Power and interference tests |

### 8.2. Temperature, humidity and pressure

The environmental chips provide factory-compensated measurements. Validate the installed boards before applying additional correction. Place the reference and sensors together, shaded and ventilated, and wait until measurements stabilize. Repeat across the expected deployment conditions, with the logger powered and recording. Avoid condensation and direct contact with water.

| Quantity | Example reference | Example sensor | Example error (sensor − reference) |
|---|---:|---:|---:|
| Temperature | 23.00 °C | 23.40 °C | +0.40 °C |
| Humidity | 50.0 %RH | 52.0 %RH | +2.0 percentage points |
| Pressure | 1005.0 hPa | 1006.2 hPa | +1.2 hPa |

`Corrected value = measured value − measured bias`

Use a constant offset only if repeat tests show a stable bias. Otherwise retain measured values and characterize condition-dependent errors. For humidity, a sealed container with saturated salt solution can provide a low-cost reference (e.g. sodium chloride approximately 75 %RH near 25 °C); allow equilibration, use a temperature-specific reference value, and keep electronics away from salt or liquid. Use station pressure, not sea-level-corrected weather pressure. Without a calibrated reference, comparison is a functional check, not traceable calibration.

### 8.3. Accelerometer calibration

Use the acceleration report including gravity. Rest the mounted logger in six orientations, aligning each sensor axis successively with and against gravity. Record 10–30 s per position, allowing settling first.

![Six-position accelerometer test](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_accel_calibration.svg)

| Position | Expected X (m/s²) | Expected Y (m/s²) | Expected Z (m/s²) | Measured mean |
|---|---:|---:|---:|---|
| +X | 9.81 | 0 | 0 | — |
| −X | −9.81 | 0 | 0 | — |
| +Y | 0 | 9.81 | 0 | — |
| −Y | 0 | −9.81 | 0 | — |
| +Z | 0 | 0 | 9.81 | — |
| −Z | 0 | 0 | −9.81 | — |

For each axis, let `a+` and `a−` be the measured means in its positive and negative positions.

`Bias = (a+ + a−) / 2`

`Scale = 2 × 9.80665 / (a+ − a−)`

`Corrected acceleration = Scale × (measured acceleration − Bias)`

Example: +9.95 and −9.75 m/s² give a bias of +0.10 m/s² and a scale of approximately 0.996. Validate against fresh measurements. For the BNO085, first use its onboard calibration and only apply additional correction if justified; do not assume correcting a host-side acceleration stream changes onboard fusion. A six-position test does not fully characterize cross-axis sensitivity. Test movement and clipping with representative mounting conditions; increase LSM303AGR range if necessary and update conversion factors.

### 8.4. Gyroscope calibration (BNO085)

Keep the logger motionless for 30–60 s after warm-up. Measure the mean and standard deviation of each angular velocity axis. Repeat after rotating and replacing the logger. Use the onboard dynamic calibration and verify residual bias rather than automatically applying a second correction.

For a functional scale check, rotate the logger through a known 90° angle about one axis, integrate angular velocity over time, and compare the angle with the reference. Repeat in both directions. Use sensor timestamps, not assumed loop intervals.

`Angle (rad) ≈ Σ angular velocity (rad/s) × time interval (s)`

### 8.5. Magnetometer and orientation calibration

Calibrate with the sensor mounted in the final logger, away from external metal and magnetic fields. Rotate slowly through many orientations in three dimensions. Repeat while audio acquisition, storage and wireless activity are running to identify magnetic disturbances.

![Magnetometer calibration concept](schemes/auxiliary_ethology_ecology/auxiliary_ethology_ecology_mag_calibration.svg)

For the BNO085, allow its onboard calibration to converge; monitor report accuracy status and use the driver's calibration save procedure where supported. Verify after power cycling. For the LSM303AGR, record magnetic vectors and estimate hard-iron offsets; a simple per-axis correction is:

`Offset = (maximum + minimum) / 2`

`Corrected field = measured field − Offset`

For more accurate heading, fit a 3D ellipsoid to correct soft-iron distortions and validate on independent rotations. Check that the corrected field magnitude is stable and that known rotations produce consistent orientation. Local field strength and magnetic declination depend on location; do not assume a universal heading or field magnitude. Record the axis convention, quaternion ordering and mounting orientation. The BNO085 game rotation vector avoids magnetic heading disturbances but can drift in yaw. The LSM303AGR can estimate tilt and tilt-compensated magnetic heading under suitable motion conditions but lacks gyro-based dynamic fusion.

### 8.6. Integrated noise, timing and power tests

Record audio with auxiliary sensors disabled, then enabled, keeping microphone gain and recording conditions unchanged. Compare spectra and band-limited RMS noise, particularly at low frequencies; look for lines associated with bus transactions, polling and wireless activity. Secure wiring and avoid mechanical coupling to the microphone. Repeat with representative movement to distinguish motion-correlated artifacts from stationary electrical noise. Preserve original recordings.

Run the selected sensors alongside continuous audio and storage for a representative interval. Log I2C errors, CRC failures, resets, missing or repeated reports, measured report intervals, audio buffer overruns and file gaps. A successful scan does not prove reliability. Measure current with the final configuration; compare idle and acquisition current and verify that the power supply remains stable. Timestamp sensor measurements with a monotonic logger clock and retain the sensor's own timestamps where available. UTC synchronization belongs to the GNSS guide.

## 9. Recommendation

| Parameter | Initial experimental setting |
|---|---|
| Environmental sensor | BME280; SHT40 optional |
| Motion sensor | BNO085; LSM303AGR optional |
| Environmental logging | 1 sample/s initially; evaluate 0.1–1 Hz for long deployments |
| Accelerometer and gyroscope | 20–50 Hz initially, increase if required by movement bandwidth |
| Magnetometer | 10 Hz initially |
| Orientation | 20 Hz initially |
| I2C | Shared bus only after validation; isolate BNO085 if necessary |
| Data | Timestamped measurements in physical units; preserve calibration metadata |

These rates are starting points, not established requirements for elephant behavior. Verify achieved rates, motion bandwidth, power, storage and absence of audio losses. For example, 20 Hz logging of ten float32 motion values plus an 8-byte timestamp requires about 3.46 MB/h before format overhead. Record gain/range, sensor configuration, firmware/driver version, mounting orientation, calibration date and reference equipment. The circuit and tests have not been physically validated here.

## References

- [Raspberry Pi Pico 2 W pinout](https://pip-assets.raspberrypi.com/categories/1088-raspberry-pi-pico-2-w/documents/RP-008305-DS-1-pico-2-w-pinout.pdf?disposition=inline)
- [Adafruit BME280 guide](https://learn.adafruit.com/adafruit-bme280-humidity-barometric-pressure-temperature-sensor-breakout)
- [Adafruit SHT40 guide](https://learn.adafruit.com/adafruit-sht40-temperature-humidity-sensor)
- [Sensirion SHT4x](https://sensirion.com/products/catalog/SHT40)
- [Adafruit BNO085 guide](https://learn.adafruit.com/adafruit-9-dof-orientation-imu-fusion-breakout-bno085)
- [Adafruit LSM303AGR pinouts](https://learn.adafruit.com/lsm303-accelerometer-slash-compass-breakout/pinouts)
- [ST LSM303AGR product and datasheet](https://www.st.com/en/mems-and-sensors/lsm303agr.html)
- [MicroPython BME280 driver](https://github.com/robert-hh/BME280)
- [MicroPython BNO08x driver](https://github.com/bradcar/bno08x_i2c_spi_MicroPython)
