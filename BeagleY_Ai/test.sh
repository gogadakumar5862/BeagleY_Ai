#!/bin/bash
# Test UART1 loopback
stty -F /dev/ttyAMA0 115200
echo "TEST" > /dev/ttyAMA0
timeout 1 cat /dev/ttyAMA0 | grep "TEST" && echo "SUCCESS" || echo "FAILED"
