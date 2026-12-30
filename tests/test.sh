#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for test in tests/test_*.c; do
    cc -std=c11 -Wall -Wextra -Werror -Icommon "$test" -o "$tmp/test"
    "$tmp/test"
done
cc -std=c11 -Wall -Wextra -Werror -Wno-unused-parameter -DCONFIG_IDF_TARGET_ESP32S3=1 \
    -Itests/monitor -Icommon -Igateway_node/main tests/monitor/gateway.c \
    gateway_node/main/level_monitor.c -o "$tmp/gateway"
"$tmp/gateway"
