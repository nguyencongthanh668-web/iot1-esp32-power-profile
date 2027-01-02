"""
thu_log.py v1.0 - thu du lieu mot luot do tu logger (U1) va Gateway (U4) qua USB

Can: pip install pyserial
Vi du:
  # luot do chinh (logger + Gateway), cau hinh C2, toi da 35 phut
  python thu_log.py --logger COM5 --gateway COM6 --cau-hinh C2 --calib calib.json --v0 3.30 --phut 35
  # chi logger: do nen / hieu chuan / tai xung (khong can Gateway)
  python thu_log.py --logger COM5 --chi-logger --phut 1 --ghi-chu "nen EN=GND"
  python thu_log.py --logger COM5 --chi-logger --phut 5 --tai-xung 10 --v-tai 3.28 --r-tai 33.1

Ket qua: data/<run_id>/logger.csv, gateway.csv, meta.json. Luot chinh tu dung khi Gateway
bao #LOG_END (DUT gui xong log) hoac het --phut.
"""
import argparse, json, os, subprocess, threading, time
from datetime import datetime
import serial

BAUD = 921600


def git_commit():
    try:
        return subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return None


def reader(port, path, stop, flags, name):
    with serial.Serial(port, BAUD, timeout=0.2) as s, open(path, "w", encoding="utf-8") as f:
        try:
            s.set_buffer_size(rx_size=1 << 20)      # Windows mac dinh 4096 byte, day sau khoang 0,15 s
        except Exception:
            pass
        flags[name + "_ser"] = s
        buf = b""
        while not stop.is_set():
            buf += s.read(65536)
            *lines, buf = buf.split(b"\n")
            t_pc = time.perf_counter()
            mau = [x for x in lines if x.startswith(b"S,") and x.count(b",") == 3]
            if mau and name == "logger":            # bai C3: gio cua U1 so voi gio may tinh, lay o mau dau va mau cuoi
                try:
                    moc = (t_pc, int(mau[-1].split(b",")[2]))
                    flags.setdefault("moc_dau", moc); flags["moc_cuoi"] = moc
                except ValueError:
                    pass
            for ln in lines:
                txt = ln.decode("utf-8", "replace").rstrip("\r")
                f.write(txt + "\n")
                if txt.startswith("#LOG_END"):
                    flags["log_end"] = txt
                elif txt.startswith("#END"):
                    flags["end"] = True
                elif txt.startswith(("#PONG", "#BOOT", "#OK", "#ERR", "#HDR", "#GW_HDR")):
                    print(f"[{name}] {txt}")
                elif txt.startswith(("#STAT", "#GSTAT")):
                    print(f"[{name}] {txt}")


def send(flags, cmd):
    s = flags.get("logger_ser")
    if s:
        s.write((cmd + "\n").encode()); s.flush(); time.sleep(0.3)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--logger", required=True)
    ap.add_argument("--gateway")
    ap.add_argument("--chi-logger", action="store_true")
    ap.add_argument("--cau-hinh", default="")
    ap.add_argument("--phut", type=float, default=35)
    ap.add_argument("--calib", help="calib.json tu hieu_chuan.py va do_nen.py")
    ap.add_argument("--v0", type=float, default=3.30, help="V0 do bang dong ho tai chan 3V3 cua DUT")
    ap.add_argument("--r-day", type=float, default=0.0)
    ap.add_argument("--cfg", type=int, default=1, choices=[1, 4], help="1: 0x4125, 4: du phong 0x4325")
    ap.add_argument("--tai-xung", type=int, default=0, choices=[0, 1, 10])
    ap.add_argument("--v-tai", type=float); ap.add_argument("--r-tai", type=float)
    ap.add_argument("--ghi-chu", default="")
    a = ap.parse_args()

    run_id = datetime.now().strftime("%Y%m%d_%H%M%S") + (f"_{a.cau_hinh}" if a.cau_hinh else "")
    folder = os.path.join("data", run_id); os.makedirs(folder, exist_ok=True)
    stop, flags = threading.Event(), {}
    th = [threading.Thread(target=reader, args=(a.logger, os.path.join(folder, "logger.csv"), stop, flags, "logger"), daemon=True)]
    if not a.chi_logger:
        th.append(threading.Thread(target=reader, args=(a.gateway, os.path.join(folder, "gateway.csv"), stop, flags, "gateway"), daemon=True))
    for t in th: t.start()
    time.sleep(1.0)
    send(flags, "PING")
    send(flags, f"CFG {a.cfg}")
    send(flags, f"PULSE {a.tai_xung}")
    t_start = time.time()
    send(flags, "START " + "".join(c for c in run_id if c.isdigit())[:9])
    print(f"Dang ghi {folder} ... (Ctrl+C de dung som)")
    try:
        while time.time() - t_start < a.phut * 60:
            if "log_end" in flags:
                time.sleep(2); break
            time.sleep(0.5)
    except KeyboardInterrupt:
        print("Dung theo yeu cau.")
    send(flags, "STOP"); send(flags, "PULSE 0")
    time.sleep(1.0); stop.set()
    for t in th: t.join(timeout=2)

    meta = {"run_id": run_id, "cau_hinh": a.cau_hinh, "bat_dau": datetime.fromtimestamp(t_start).isoformat(),
            "thoi_luong_ghi_s": round(time.time() - t_start, 1), "v0_v": a.v0, "r_shunt_ohm": 0.1, "r_day_ohm": a.r_day,
            "ina_cfg": "0x4125" if a.cfg == 1 else "0x4325", "max_gap_us": 10000, "ghi_chu": a.ghi_chu,
            "git_commit": git_commit()}
    if a.calib:
        with open(a.calib, encoding="utf-8") as f:
            meta.update(json.load(f))
    if a.tai_xung:
        meta.update({"pulse_pct": a.tai_xung, "v_tai_v": a.v_tai, "r_tai_ohm": a.r_tai})
    if "moc_dau" in flags:
        t_pc = flags["moc_cuoi"][0] - flags["moc_dau"][0]
        t_u1 = (flags["moc_cuoi"][1] - flags["moc_dau"][1]) * 1e-6
        meta["so_dong_ho"] = {"t_may_tinh_s": round(t_pc, 3), "t_u1_s": round(t_u1, 3), "lech_s": round(t_u1 - t_pc, 3)}
        print(f"C3: may tinh {t_pc:.3f} s, U1 {t_u1:.3f} s, lech {t_u1 - t_pc:+.3f} s")
    if "log_end" in flags:
        meta["dut_run_id"] = int(flags["log_end"].split(",")[1])
    with open(os.path.join(folder, "meta.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, ensure_ascii=False, indent=2)
    print("Da luu", folder)


if __name__ == "__main__":
    main()
