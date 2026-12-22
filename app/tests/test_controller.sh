#!/bin/sh
# Controller logic test (FR-02..FR-05). Pure logic, no hardware needed.
# Run from app/:  make test

echo "=== Controller: modes, rain, buttons, sensor failure (FR-01..FR-17) ==="
echo "Expect: all PASS, last line '46/46 passed'"
./build/test_controller || exit 1
echo