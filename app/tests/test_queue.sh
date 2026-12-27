#!/bin/sh
# Event queue test. No hardware needed.
# Run from app/:  make test-queue

echo "=== Queue: order, full, empty, two threads ==="
echo "Expect: one 'Queue is full' line, all PASS, last line '5/5 passed'"
# A bug can make the test sleep forever: stop it after 20 s
timeout 20 ./build/test_queue || { echo "FAIL: queue test failed or got stuck"; exit 1; }
echo