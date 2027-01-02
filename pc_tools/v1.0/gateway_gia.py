"""Gateway gia tren PC cho bai I7: nhan UDP cong 5005, kiem tra goi nhu Gateway that va tra ACK."""
import socket, struct, subprocess, sys, threading, time

MAGIC = 0x31544F49


def chay(dung):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("127.0.0.1", 5005)); s.settimeout(0.3)
    thay, dup, bad = set(), 0, 0
    while not dung.is_set():
        try:
            b, nguon = s.recvfrom(256)
        except socket.timeout:
            continue
        if len(b) != 64 or struct.unpack("<IB", b[:5]) != (MAGIC, 1):
            bad += 1; continue
        run, seq = struct.unpack("<II", b[8:16])
        trung = (run, seq) in thay; dup += trung; thay.add((run, seq))
        s.sendto(struct.pack("<IBBHII", MAGIC, 2, 0, 0, run, seq), nguon)
    print(f"Gateway gia dem duoc: rx_unique = {len(thay)}, rx_dup = {dup}, rx_bad = {bad}")


dung = threading.Event(); th = threading.Thread(target=chay, args=(dung,)); th.start(); time.sleep(0.5)
subprocess.run([sys.executable, "bai_test_pc.py", "goi-loi", "--ip", "127.0.0.1"]); sys.stdout.flush()
dung.set(); th.join()
