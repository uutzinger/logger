#!/usr/bin/env bash
# Builds and runs the host tests in every supported build configuration.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
CXX="${CXX:-g++}"
status=0

# size is needed by the buffer-length check in the test
configs=(
  ""
  "-DLOGGER_ENABLE_DEBUG"
  "-DLOGGER_ENABLE_BINARY"
  "-DLOGGER_ENABLE_BINARY -DLOGGER_USE_FLASH_STRINGS=1"
  "-DLOGGER_USE_FLASH_STRINGS=1"
  "-DLOGGER_BUFFER_SIZE=64 -DLOGGER_ENABLE_BINARY"
)
for flags in "${configs[@]}"; do
  size=256
  [[ "$flags" == *LOGGER_BUFFER_SIZE=64* ]] && size=64
  echo "=== [${flags:-default}]"
  # shellcheck disable=SC2086
  "$CXX" -std=c++11 -Wall -Wextra -Werror $flags -DLOGGER_BUFFER_SIZE_FOR_TEST=$size \
      -I"$here/stub" -I"$root" "$here/test_logger.cpp" "$root/logger.cpp" -o "$out/t" || { status=1; continue; }
  "$out/t" || status=1
done
exit $status
