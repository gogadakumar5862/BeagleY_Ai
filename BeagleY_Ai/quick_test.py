import serial
import time

ports = ['/dev/ttyS1', '/dev/ttyS3', '/dev/ttyS2']  # UART1 likely here
baud = 115200

print("Testing loopback (jumper pin8-pin10 must be connected)...")

for port in ports:
    try:
        ser = serial.Serial(port, baud, timeout=0.5)
        time.sleep(0.1)
        ser.write(b'A')
        echo = ser.read(1)
        ser.close()
        status = '✅ PASS' if echo == b'A' else f'❌ FAIL (got {echo})'
        print(f"{port}: {status}")
    except Exception as e:
        print(f"{port}: ERROR - {e}")

