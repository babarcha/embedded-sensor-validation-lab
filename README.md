# Embedded Sensor Validation Lab - ESP32 Firmware, Fault Injection and Automated Testing

A compact embedded software development and validation lab demonstrating ESP32 sensor firmware, layered software architecture, BMP280 I2C integration, defensive error handling, diagnostic instrumentation, deterministic fault injection, native C unit testing, Python-based simulation, hardware-in-the-loop validation, and GitHub Actions CI.

The project illustrates a component-based approach to embedded sensor software development, from firmware implementation to automated verification.

## Project objectives

- Develop an ESP32 firmware interface for a BMP280 sensor.
- Separate application logic, sensor services and hardware access.
- Establish explicit component dependencies using ESP-IDF and CMake.
- Verify sensor behavior using native unit tests.
- Support simulator and physical hardware testing.
- Exercise timeout handling, invalid measurements and recovery.
- Improve firmware observability through diagnostic logging.
- Automate regression testing through GitHub Actions.

This is an educational engineering project and is not a medical device or certified medical software.

## System architecture

```
          Python / Pytest validation
                     |
                     v
            Device API abstraction
              /             \
             v               v
         Simulator      Serial adapter
                             |
                       UART / USB
                             |
    +-----------------------------------------+
    |              ESP32 Firmware             |
    |                                         |
    |   Application Layer                     |
    |   app_main.c                            |
    |          |                              |
    |          v                              |
    |   Service Layer                         |
    |   sensor_service.c / .h                 |
    |          |                              |
    |          v                              |
    |   Hardware Abstraction Layer            |
    |   bmp280.c / .h                         |
    |          |                              |
    |          v                              |
    |   ESP-IDF I2C Driver                    |
    +----------|------------------------------+
               |
           I2C Bus
               |
               v
          BMP280 Sensor
```

Native C unit tests compile the real sensor-service implementation against a mocked BMP280 driver.

## Firmware architecture

### Directory structure

```
firmware/
|-- CMakeLists.txt
|-- sdkconfig
|-- sdkconfig.defaults
|
|-- main/
|   |-- CMakeLists.txt
|   `-- app_main.c
|
`-- components/
    |-- service/
    |   |-- CMakeLists.txt
    |   |-- sensor_service.c
    |   `-- include/
    |       `-- sensor_service.h
    |
    `-- sensor_hal/
        |-- CMakeLists.txt
        |-- bmp280.c
        `-- include/
            `-- bmp280.h
```

### Layer responsibilities

| Layer | Responsibility |
|---|---|
| Application | Firmware entry point, UART command processing, response formatting and application control flow |
| Service | Sensor initialization, measurement acquisition, range validation, deterministic fault injection and error propagation |
| Sensor HAL | I2C communication, sensor identification, calibration, register configuration, measurement compensation and diagnostic logging |

### Component dependencies

```
main
  |
  v
service
  |
  v
sensor_hal
  |
  v
ESP-IDF I2C driver
```

The application accesses the sensor through the service API rather than directly performing I2C transactions.

The service component exposes the sensor HAL dependency because its public context structure contains a BMP280 driver context.

Each firmware component has its own CMakeLists.txt and is compiled into a component library before being linked into the final firmware image.

The custom hardware abstraction component is named `sensor_hal` to avoid a naming conflict with the internal ESP-IDF `hal` component.

## Firmware startup sequence

```
Power-on / Reset
       |
       v
ESP32 ROM bootloader
       |
       v
Second-stage bootloader
       |
       v
ESP-IDF runtime initialization
       |
       v
FreeRTOS main task
       |
       v
app_main()
       |
       v
sensor_service_init()
       |
       v
bmp280_init()
       |
       v
I2C configuration and driver installation
       |
       v
Sensor identification and calibration
       |
       v
BOOT;SENSOR=READY
       |
       v
UART command processing loop
```

If sensor initialization fails, the application reports `BOOT;SENSOR=NOT_READY`.

## Hardware

- ESP32 development board
- BMP280 pressure and temperature sensor
- USB cable
- Breadboard and jumper wires

### I2C connections

| BMP280 | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

I2C configuration:

- Controller: I2C_NUM_0
- Bus frequency: 100 kHz
- Supported sensor addresses: 0x76 and 0x77
- Expected BMP280 chip ID: 0x58
- Transaction timeout: 100 ms, converted to FreeRTOS ticks

Use the appropriate I2C mode configuration for the specific sensor breakout board.

**Important:** Physical pin order can differ between BMP280 breakout boards. Always follow the printed SDA and SCL labels rather than assuming a standard pin arrangement.

## Build and flash

From an ESP-IDF-enabled terminal:

```bash
cd firmware
idf.py build
idf.py -p COM3 flash
```

To monitor firmware output:

```bash
idf.py -p COM3 monitor
```

Replace COM3 with the appropriate serial port.

Exit the serial monitor before running automated hardware validation.

## Diagnostic instrumentation

The BMP280 driver provides initialization logs covering:

- I2C peripheral configuration
- I2C driver installation
- Sensor address probing
- Chip identification
- Calibration coefficient acquisition
- Measurement configuration
- Initialization errors and successful completion

Example successful initialization:

```
BMP280: Starting BMP280 initialization
BMP280: I2C configuration successful
BMP280: I2C driver status: ESP_OK
BMP280: Probing address 0x76
BMP280: Address 0x76 returned chip ID 0x58
BMP280: BMP280 detected at 0x76
BMP280: Calibration: t1=28865, p1=35123
BMP280: Measurement mode configured
BMP280: BMP280 initialization successful
BOOT;SENSOR=READY
```

Calibration values depend on the individual sensor.

During hardware integration, diagnostic instrumentation identified failed I2C transactions at both supported sensor addresses. The root cause was interchanged SDA and SCL connections. Correcting the wiring restored successful initialization and sensor communication.

## UART commands

```
PING
GET_INFO
GET_STATUS
READ_TEMP
READ_PRESSURE
INJECT_FAULT=TIMEOUT
CLEAR_FAULT
```

Example responses:

```
PONG
MODEL=ESP32-SENSOR;FW=1.0.0
SENSOR=READY;FAULT=NONE
TEMP_C=21.24;STATUS=OK
PRESSURE_HPA=997.67;STATUS=OK
```

The measurements above are examples, not fixed values.

## Native C unit testing

On Windows:

```powershell
powershell -ExecutionPolicy Bypass -File .\tests\native\run_native.ps1
```

On Linux:

```bash
bash tests/native/run_native.sh
```

Native tests use a mocked BMP280 driver to verify:

- Initialization and argument validation
- Successful sensor acquisition
- Injected timeout behavior
- Driver-level failures
- Invalid temperature and pressure values
- Partial sensor read failures
- Recovery after transient errors
- Prevention of stale measurement publication

## Python simulator validation

Install dependencies:

```bash
python -m pip install -r requirements.txt
```

Run:

```bash
python -m pytest tests/validation --device simulator -v
```

On Windows, if the ESP-IDF Python environment is active, explicitly select the regular Python installation:

```powershell
py -3.14 -m pytest tests/validation --device simulator -v
```

The selected interpreter must have pytest and pyserial installed.

## ESP32 hardware validation

Connect the ESP32 and BMP280.

Build and flash the firmware, then run:

```bash
python -m pytest tests/validation --device serial --port COM3 -v
```

On Windows, using the regular Python 3.14 installation:

```powershell
py -3.14 -m pytest tests/validation --device serial --port COM3 -v
```

Ensure no other application is using the serial port.

## Continuous integration

GitHub Actions automatically runs:

1. Native C unit tests on Ubuntu.
2. Python simulator validation using pytest.

The physical ESP32 tests are performed locally.

## Verification

Latest local regression results:

| Verification activity | Result |
|---|---|
| ESP-IDF firmware build | PASS |
| ESP32 firmware flash | PASS |
| BMP280 initialization | PASS |
| Native C unit tests | PASS |
| Python simulator validation | 7/7 PASS |
| Hardware-in-the-loop validation | 7/7 PASS |
| Simulator execution time | 0.02 seconds |
| HIL execution time | 14.30 seconds |

GitHub Actions Sensor Validation CI #7 passed successfully on the layered firmware branch at commit 36e5a9f, with an execution time of 14 seconds.

See `docs/VERIFICATION_MATRIX.md` for the requirements-to-test mapping.

## Engineering practices demonstrated

- Embedded C development
- Component-based software architecture
- Explicit build dependencies
- Hardware abstraction and mocking
- Deterministic fault injection
- Defensive programming
- Diagnostic instrumentation
- Cross-layer troubleshooting
- Unit testing and HIL validation
- Automated regression testing
- Requirements traceability
- Git version control and CI

## Limitations

- No formal medical-device certification
- No automated physical hardware CI runner
- No long-duration environmental or reliability testing
- No complete hardware fault coverage
- No formal real-time performance verification
- No claim of production medical-device readiness

## Technology stack

- ESP32
- ESP-IDF 5.5.5
- FreeRTOS
- C11
- CMake and Ninja
- GCC
- Python 3.14.7 (local validation)
- Python 3.11 (CI configuration)
- pytest
- pyserial
- GitHub Actions