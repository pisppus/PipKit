import argparse
import os
import struct
import sys
import time

MAGICS = (b"PTAP", b"PBEG", b"PEND")


class Canvas:
    def __init__(self, w: int, h: int):
        self.w, self.h = w, h
        self.px = bytearray(w * h * 2)

    def blit(self, x: int, y: int, w: int, h: int, data: bytes):
        for r in range(h):
            yy = y + r
            if yy < 0 or yy >= self.h:
                continue
            x0, x1 = max(x, 0), min(x + w, self.w)
            if x1 <= x0:
                continue
            src = data[(r * w + (x0 - x)) * 2:(r * w + (x1 - x)) * 2]
            dst = (yy * self.w + x0) * 2
            self.px[dst:dst + len(src)] = src

    def save(self, path: str, scale: int):
        from PIL import Image

        rgb = bytearray(self.w * self.h * 3)
        for i in range(self.w * self.h):
            v = (self.px[2 * i] << 8) | self.px[2 * i + 1]
            r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
            rgb[3 * i] = (r << 3) | (r >> 2)
            rgb[3 * i + 1] = (g << 2) | (g >> 4)
            rgb[3 * i + 2] = (b << 3) | (b >> 2)
        img = Image.frombytes("RGB", (self.w, self.h), bytes(rgb))
        if scale > 1:
            img = img.resize((self.w * scale, self.h * scale), resample=Image.NEAREST)
        img.save(path)


def parse(stream: bytes, canvas: Canvas, out_dir: str, scale: int, names: dict, start: int = 0) -> tuple[int, int]:
    pos, saved = start, 0
    while True:
        hits = [(stream.find(m, pos), m) for m in MAGICS]
        hits = [(i, m) for i, m in hits if i >= 0]
        if not hits:
            return max(pos, len(stream) - 3), saved
        i, m = min(hits)
        if m == b"PTAP":
            if i + 12 > len(stream):
                return i, saved
            x, y, w, h = struct.unpack("<hhhh", stream[i + 4:i + 12])
            n = w * h * 2
            if w <= 0 or h <= 0 or w > 4096 or h > 4096:
                pos = i + 4
                continue
            if i + 12 + n > len(stream):
                return i, saved
            canvas.blit(x, y, w, h, stream[i + 12:i + 12 + n])
            pos = i + 12 + n
        else:
            if i + 5 > len(stream):
                return i, saved
            sid = stream[i + 4]
            if m == b"PEND":
                name = names.get(sid, f"screen{sid:02d}")
                path = os.path.join(out_dir, f"{sid:02d}_{name}.png")
                canvas.save(path, scale)
                print(f"[tour] saved {path}")
                saved += 1
            pos = i + 5


def screen_names() -> dict:
    ids = os.path.join(os.path.dirname(__file__), "..", "..", "..", "main", "Screens", "ids.hpp")
    out = {}
    try:
        for line in open(ids, encoding="utf-8"):
            line = line.strip().rstrip(",")
            if line.startswith("Screen") and "=" in line:
                k, v = (t.strip() for t in line.split("=", 1))
                out[int(v)] = k[len("Screen"):]
    except OSError:
        pass
    return out


def main():
    ap = argparse.ArgumentParser(description="Receive the PipKit screenshot tour")
    ap.add_argument("--port", default="/dev/ttyACM0")
    ap.add_argument("--baud", type=int, default=921600)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "Captures", "tour"))
    ap.add_argument("--size", default="480x320", help="panel size in the GUI's rotation")
    ap.add_argument("--scale", type=int, default=1)
    ap.add_argument("--seconds", type=float, default=600, help="stop after this long")
    ap.add_argument("--last", type=int, default=70, help="stop after this screen id is saved")
    ap.add_argument("--raw", default=None, help="also save the raw stream here")
    ap.add_argument("--replay", default=None, help="decode a raw stream file instead of the port")
    ap.add_argument("--reset", action="store_true", help="pulse RTS to reset the board first")
    args = ap.parse_args()

    w, h = (int(v) for v in args.size.lower().split("x"))
    canvas = Canvas(w, h)
    os.makedirs(args.out, exist_ok=True)
    names = screen_names()

    if args.replay:
        data = open(args.replay, "rb").read()
        _, saved = parse(data, canvas, args.out, args.scale, names)
        print(f"[tour] {saved} snapshot(s)")
        return

    import serial

    ser = serial.Serial()
    ser.port, ser.baudrate, ser.timeout = args.port, args.baud, 0.2
    ser.dtr = False
    ser.rts = False
    ser.open()
    if args.reset:
        ser.rts = True
        time.sleep(0.1)
        ser.rts = False
    raw = open(args.raw, "wb") if args.raw else None
    buf = bytearray()
    pos, total = 0, 0
    t0 = time.time()
    try:
        while time.time() - t0 < args.seconds:
            chunk = ser.read(65536)
            if not chunk:
                continue
            if raw:
                raw.write(chunk)
            buf += chunk
            pos, saved = parse(bytes(buf), canvas, args.out, args.scale, names, pos)
            total += saved
            if pos > 1 << 20:
                del buf[:pos]
                pos = 0
            if saved and os.path.exists(os.path.join(args.out, f"{args.last:02d}_{names.get(args.last, f'screen{args.last:02d}')}.png")):
                break
    finally:
        ser.close()
        if raw:
            raw.close()
    print(f"[tour] {total} snapshot(s) in {time.time() - t0:.0f}s")


if __name__ == "__main__":
    sys.exit(main())
