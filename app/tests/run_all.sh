#!/bin/sh
# Run every component test file (tests/test_*.sh), one after another.
# Run from app/:  make test

for t in tests/test_*.sh; do
    echo "########## $t ##########"
    sh "$t" || exit 1
done
echo "########## All tests done ##########"