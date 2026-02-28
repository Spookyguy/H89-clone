import serial
import struct
import sys
import time

def open_port(port):
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(2)  # Arduino Reset abwarten
    ser.reset_input_buffer()

    # Auf READY warten
    print("Waiting for READY...")
    while True:
        line = ser.readline()
        if not line:
            continue
        text = line.decode(errors="ignore").strip()
        if text == "READY":
            break
    print("Arduino ready.")
    return ser

# ----------------------------
# EEPROM schreiben + Verify
# ----------------------------
def write_eeprom(ser, data):
    size = len(data)
    print(f"Writing {size} bytes")
    ser.write(b'W')
    ser.write(struct.pack("<I", size))
    for b in data:
        ser.write(bytes([b]))

    # Auf Arduino WRITE_OK warten
    while True:
        line = ser.readline()
        if not line:
            continue
        text = line.decode(errors="ignore").strip()
        if text == "WRITE_OK":
            break
    print("Write complete. Verifying...")

    # Verify – Arduino sendet Rohdaten zurück
    verify_data = bytearray()
    while len(verify_data) < size:
        chunk = ser.read(size - len(verify_data))
        if not chunk:
            continue
        verify_data.extend(chunk)

    # Auf VERIFY_DONE warten
    while True:
        line = ser.readline()
        if not line:
            continue
        if b"VERIFY_DONE" in line:
            break

    # Vergleich
    errors = 0
    for i in range(size):
        if verify_data[i] != data[i]:
            print(f"VERIFY FAILED at {i}: Expected {data[i]}, Read {verify_data[i]}")
            errors += 1

    if errors == 0:
        print("VERIFY OK")
    else:
        print(f"{errors} bytes did not verify")

# ----------------------------
# EEPROM lesen mit Fortschritt
# ----------------------------
def read_eeprom(ser, size, outfile):
    print(f"Reading {size} bytes")
    ser.reset_input_buffer()
    ser.write(b'R')
    ser.write(struct.pack("<I", size))

    data = bytearray()
    last_pct = -1

    while len(data) < size:
        chunk = ser.read(min(1024, size - len(data)))  # kleine Chunks
        if not chunk:
            continue
        data.extend(chunk)

        # Fortschrittsanzeige
        pct = int(len(data) / size * 100)
        if pct != last_pct and pct % 5 == 0:
            print(f"\rReading: {pct}%", end="", flush=True)
            last_pct = pct

    print("\rReading: 100% ✓")

    # Datei direkt schreiben – kein Warten auf "READ_DONE"
    with open(outfile, "wb") as f:
        f.write(data)

    print(f"Done! EEPROM dumped to {outfile}")



# ----------------------------
# Hauptprogramm
# ----------------------------
def main():
    if len(sys.argv) < 4:
        print("Usage:")
        print("  python eeprom_tool.py COMx write <file.bin>")
        print("  python eeprom_tool.py COMx read <size> <file.bin>")
        sys.exit(1)

    port = sys.argv[1]
    cmd = sys.argv[2]

    ser = open_port(port)

    if cmd == "write":
        infile = sys.argv[3]
        with open(infile, "rb") as f:
            data = f.read()
        write_eeprom(ser, data)

    elif cmd == "read":
        if len(sys.argv) < 5:
            print("Read command requires size and output file")
            sys.exit(1)
        size = int(sys.argv[3])
        outfile = sys.argv[4]
        read_eeprom(ser, size, outfile)

    else:
        print("Unknown command:", cmd)
        sys.exit(1)

    ser.close()

if __name__ == "__main__":
    main()
