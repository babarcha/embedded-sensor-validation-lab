
#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

SRC="$ROOT/firmware/components/service/sensor_service.c"
TEST="$ROOT/tests/native/test_sensor_service.c"
STUBS="$ROOT/tests/native/stubs"

SERVICE_INCLUDE="$ROOT/firmware/components/service/include"
HAL_INCLUDE="$ROOT/firmware/components/sensor_hal/include"

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

echo "Building native sensor-service tests..."

gcc \
    -std=c11 \
    -Wall -Wextra -Werror \
    -I "$STUBS" \
    -I "$SERVICE_INCLUDE" \
    -I "$HAL_INCLUDE" \
    "$SRC" \
    "$TEST" \
    -o "$BUILD_DIR/test_sensor_service"

echo "Running native tests..."

"$BUILD_DIR/test_sensor_service"

echo "Native test execution completed."
