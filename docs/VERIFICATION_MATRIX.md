# Sensor Validation - Verification Matrix

## Purpose

Map the embedded sensor lab requirements to implementation components and verification tests.

This is an educational embedded-software project, not a certified medical device.

## Requirements traceability

| ID | Requirement | Implementation | Verification |
|---|---|---|---|
| REQ-01 | Device responds to connectivity requests | Application: app_main.c | test_connectivity |
| REQ-02 | Device reports model and firmware identity | Application: app_main.c | test_identity |
| REQ-03 | Device reports sensor readiness | Application and Service | test_sensor_status |
| REQ-04 | Device acquires temperature | Sensor HAL and Service | test_temperature |
| REQ-05 | Device acquires pressure | Sensor HAL and Service | test_pressure |
| REQ-06 | Timeout errors must not expose stale measurements | Service: sensor_service.c | test_timeout_reports_no_stale_sample; native tests |
| REQ-07 | Invalid sensor measurements must be rejected | Service: sensor_service.c | Native range-validation tests |
| REQ-08 | A subsequent successful read must recover after timeout | Service: sensor_service.c | test_recovery_after_timeout; native tests |
| REQ-09 | Partial driver failures must not publish partial samples | Service: sensor_service.c | Native partial-write fault test |
| REQ-10 | Native and simulator regression tests run automatically | GitHub Actions workflow | Sensor Validation CI |

## Implementation components

| Component | Source location |
|---|---|
| Application | firmware/main/app_main.c |
| Service | firmware/components/service/sensor_service.c |
| Service API | firmware/components/service/include/sensor_service.h |
| Sensor HAL | firmware/components/sensor_hal/bmp280.c |
| Sensor HAL API | firmware/components/sensor_hal/include/bmp280.h |
| Native tests | tests/native/ |
| Python validation | tests/validation/ |
| Continuous integration | .github/workflows/sensor-validation-ci.yml |

## Verification levels

### Native unit testing

- Executes on the host without ESP32 hardware.
- Uses a mocked BMP280 driver.
- Tests error handling and measurement validation.
- Compiles the real sensor-service implementation.

### Simulator validation

- Uses the Python device abstraction.
- Tests the command-level interface without hardware.
- Executes the same seven validation tests used for serial hardware validation.

### Hardware-in-the-loop validation

- Executes against a physical ESP32 and BMP280.
- Verifies UART communication and actual sensor acquisition.
- Exercises command-level fault injection.
- Verifies recovery after an injected timeout.

### Continuous integration

- Runs native C tests and simulator validation.
- Uses GitHub Actions on Ubuntu.
- Hardware tests remain manually executed.

## Latest regression evidence

Date: 17 December 2026

| Verification activity | Result |
|---|---|
| Firmware component compilation and linking | PASS |
| ESP32 firmware deployment | PASS |
| BMP280 sensor identification | PASS |
| BMP280 initialization | PASS |
| Native C unit tests | PASS |
| Simulator validation | 7/7 PASS |
| Hardware-in-the-loop validation | 7/7 PASS |
| Git whitespace validation | PASS |

### Python validation results

| Test | Simulator | HIL |
|---|---|---|
| test_connectivity | PASS | PASS |
| test_identity | PASS | PASS |
| test_sensor_status | PASS | PASS |
| test_temperature | PASS | PASS |
| test_pressure | PASS | PASS |
| test_timeout_reports_no_stale_sample | PASS | PASS |
| test_recovery_after_timeout | PASS | PASS |

Execution times:

- Simulator: 0.02 seconds
- Hardware-in-the-loop: 14.30 seconds

### Test environment

- ESP32 development board
- BMP280 sensor at I2C address 0x76
- BMP280 chip ID 0x58
- I2C bus frequency: 100 kHz
- UART baud rate: 115200
- Serial port: COM3
- ESP-IDF 5.5.5
- Python 3.14.7
- pytest 9.1.1
- pyserial 3.5
- Windows host

### Architectural change traceability

| Commit | Description |
|---|---|
| f57b559 | Improve firmware source readability and documentation |
| b2f5069 | Refactor firmware into application, service and HAL components |
| 9869074 | Add BMP280 initialization diagnostic logging |

The architectural refactoring preserves the existing source implementation while introducing explicit component directories and build dependencies.

Diagnostic instrumentation is maintained as a separate commit.

### Hardware troubleshooting evidence

| Observation | Result |
|---|---|
| Initial sensor startup | SENSOR=NOT_READY |
| I2C peripheral configuration | Successful |
| I2C driver installation | Successful |
| Initial address probing | Failed at 0x76 and 0x77 |
| Root cause | SDA and SCL connections interchanged |
| Corrective action | Corrected physical wiring |
| Sensor detection after correction | Address 0x76, chip ID 0x58 |
| Sensor initialization after correction | SENSOR=READY |
| Subsequent HIL validation | 7/7 PASS |

### CI verification

GitHub Actions Workflow #1 passed on the earlier project baseline.

CI verification of the layered firmware revision remains pending until the branch is pushed to GitHub.

## Limitations

- No automated hardware-in-the-loop CI runner.
- No medical-device certification or formal safety assessment.
- No long-duration reliability or environmental testing.
- No formal timing or worst-case execution-time verification.
- Fault injection is deterministic and does not reproduce every possible physical I2C failure.
- Passing the existing regression suite does not establish exhaustive hardware or software correctness.
