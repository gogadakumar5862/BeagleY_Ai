import serial
import time

# Open UART port (replace with your port if different)
ser = serial.Serial(
    port='/dev/ttyS3',       # Change this to your UART device
    baudrate=115200,
    timeout=1,
    rtscts=False             # Disable hardware flow control
)

# Flush any existing input
ser.flushInput()

# Data to send
data_to_send = b'Hello UART loopback!\n'

print("Sending data...")
ser.write(data_to_send)

# Wait briefly for the data to loop back
time.sleep(0.1)

print("Reading back...")
received_data = ser.read(len(data_to_send))

if received_data:
    print("Received:", received_data.decode(errors="ignore"))
else:
    print("No data received.")

# Clean up
ser.close()

