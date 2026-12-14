# /// script
# requires-python = ">=3.10"
# dependencies = [
#   "pyserial>=3.5",
# ]
# ///

"""
Receive JPEG frames from the ESP32 over Serial and save them as .jpg files.

Usage (uv installs pyserial automatically in an isolated environment):
    uv run capture_jpg.py COM9

IMPORTANT: close the Arduino IDE Serial Monitor first - Windows only lets
one program use a COM port at a time. Start this script, then reset the ESP32
(EN button) so the stream begins cleanly. Press Ctrl+C to stop.
"""

import sys
from pathlib import Path

try:
    import serial
except ImportError:
    sys.exit("pyserial is required:  uv run capture_jpg.py COM9")

PORT = sys.argv[1] if len(sys.argv) > 1 else "COM9"
BAUD = 115200
OUT_DIR = Path("captured")


def read_exact(ser, size):
    """Read exactly `size` bytes, even if the serial port returns short chunks."""
    buf = bytearray()
    while len(buf) < size:
        chunk = ser.read(size - len(buf))
        if not chunk:
            raise TimeoutError("timed out waiting for image bytes")
        buf.extend(chunk)
    return bytes(buf)


def main():
    OUT_DIR.mkdir(exist_ok=True)
    count = 0

    with serial.Serial(PORT, BAUD, timeout=5) as ser:
        print(f"Listening on {PORT} at {BAUD} baud. Press Ctrl+C to stop.")
        print(f"Images will be saved to: {OUT_DIR.resolve()}\n")

        while True:
            line = ser.readline().decode("ascii", errors="ignore").strip()

            # Ignore everything that is not a frame header (startup text, errors).
            if not line.startswith("JPEG:"):
                if line:
                    print("  >", line)
                continue

            try:
                size = int(line.split(":", 1)[1])
            except ValueError:
                continue

            data = read_exact(ser, size)

            # Sanity check: real JPEGs start with FFD8 and end with FFD9.
            if not (data.startswith(b"\xff\xd8") and data.endswith(b"\xff\xd9")):
                print(f"  ! skipped bad frame ({len(data)} bytes, not a JPEG)")
                continue

            count += 1
            path = OUT_DIR / f"frame_{count:04d}.jpg"
            path.write_bytes(data)
            print(f"  saved {path.name}  ({len(data)} bytes)")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nStopped.")
    except serial.SerialException as exc:
        print(f"Serial error: {exc}")
        print(f"Check that {PORT} is correct and the Serial Monitor is closed.")
