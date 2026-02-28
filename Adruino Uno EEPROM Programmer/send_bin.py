import serial
import sys
import struct
import time

if len(sys.argv) != 3:
    print("Usage: py send_bin.py COMx file.bin")
    sys.exit(1)

port = sys.argv[1]
filename = sys.argv[2]

ser = serial.Serial(port, 115200, timeout=1)

time.sleep(2)  # Arduino Reset abwarten

# Startmeldung vom Arduino lesen
while ser.in_waiting:
    print(ser.readline().decode(errors="ignore").strip())

with open(filename, "rb") as f:
    data = f.read()

print("Sending", len(data), "bytes")

ser.write(struct.pack("<I", len(data)))
ser.write(data)

print("Waiting for Arduino...")

while True:
    line = ser.readline()
    if line:
        text = line.decode(errors="ignore").strip()
        print("Arduino:", text)
        if "DONE" in text:
            break

ser.close()
print("Finished.")
