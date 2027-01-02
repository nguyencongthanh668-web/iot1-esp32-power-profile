"""
doc_serial.py v0.2 (Tuan 14) - ghi nguyen van du lieu tu mot cong USB ra file
Dung voi logger v0.2 / v0.3 (chua co lenh START/STOP) va Gateway v0.1.
Can: pip install pyserial
Chay:  python doc_serial.py COM5 logger_33ohm.csv --baud 921600 --giay 60
       (logger v0.2 dung --baud 115200). Ctrl+C de dung som.
"""
import argparse, time
import serial


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port"); ap.add_argument("out")
    ap.add_argument("--baud", type=int, default=921600)
    ap.add_argument("--giay", type=float, default=60)
    a = ap.parse_args()
    n, t0, buf = 0, time.time(), b""
    with serial.Serial(a.port, a.baud, timeout=0.2) as s, open(a.out, "w", encoding="utf-8") as f:
        s.reset_input_buffer()
        try:
            while time.time() - t0 < a.giay:
                buf += s.read(65536)
                *lines, buf = buf.split(b"\n")
                for ln in lines:
                    txt = ln.decode("utf-8", "replace").rstrip("\r")
                    f.write(txt + "\n"); n += 1
                    if txt.startswith("#"):
                        print(txt)
        except KeyboardInterrupt:
            pass
    print(f"Da ghi {n} dong vao {a.out} trong {time.time() - t0:.1f} s")


if __name__ == "__main__":
    main()
