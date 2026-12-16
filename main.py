import serial, sys, time

port, cmd, path = sys.argv[1], sys.argv[2], sys.argv[3]  # write/verify file.bin
s = serial.Serial(port, 115200, timeout=2)
time.sleep(2)                      # Nano自動リセット待ち
s.reset_input_buffer()

data = open(path, "rb").read()
assert len(data) <= 8192

if cmd == "write":
    for a in range(0, len(data), 64):
        chunk = data[a:a+64]
        s.write(f"W {a:x} {len(chunk):x}\n".encode())
        s.write(chunk)
        r = s.readline().strip()
        if r != b"OK":
            sys.exit(f"error at {a:04x}: {r}")
    print("write done")

# verify
s.write(f"R 0 {len(data):x}\n".encode())
rd = bytearray()
while True:
    l = s.readline().strip()
    if l == b"DONE": break
    rd += bytes.fromhex(l.decode())
print("verify OK" if bytes(rd) == data else "verify MISMATCH")
