#!/bin/sh
# Controller logic test (FR-02..FR-05). Pure logic, no hardware needed.
# Run from app/:  make test

echo "=== Controller: winter/summer rules + hysteresis (FR-02..FR-05) ==="
echo "Expect: all PASS, last line '14/14 passed'"
./build/test_controller || exit 1
echo