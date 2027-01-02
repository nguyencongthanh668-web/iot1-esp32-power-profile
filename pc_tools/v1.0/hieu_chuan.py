"""
hieu_chuan.py v1.0 - uoc luong he so k va offset I0 tu cac muc tai tinh (tuan 14, buoc I3)

Moi muc tai ghi 60 s bang: thu_log.py --chi-logger --phut 1 ... , doc dong ho van nang cung luc.
Chay:  python hieu_chuan.py --muc data/<run_hotai>:0 --muc data/<run_3k3>:0.998 \
                            --muc data/<run_330>:9.97 --muc data/<run_33>:99.6 --out calib.json
       (so sau dau ':' la dong doc tren dong ho, don vi mA)
Mo hinh: I_do = k * I_that + I0  (binh phuong toi thieu). Ghi calib.json de thu_log.py dua vao meta.
"""
import argparse, json, os
import numpy as np
import iot1lib as L


def mean_current(folder):
    log = L.read_logger(os.path.join(folder, "logger.csv"))
    return float(np.mean(log["raw"]) * L.LSB_V / 0.1), len(log["raw"])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--muc", action="append", required=True, help="thu_muc:I_dong_ho_mA")
    ap.add_argument("--out", default="calib.json")
    a = ap.parse_args()
    x, y = [], []
    print(f"{'muc':40s} {'I_dong_ho (mA)':>15s} {'I_INA (mA)':>12s} {'so mau':>8s}")
    for m in a.muc:
        folder, i_ref = m.rsplit(":", 1)
        i_ina, n = mean_current(folder)
        x.append(float(i_ref) / 1e3); y.append(i_ina)
        print(f"{folder:40s} {float(i_ref):15.3f} {i_ina * 1e3:12.3f} {n:8d}")
    k, i0 = np.polyfit(x, y, 1)
    res = np.array(y) - (k * np.array(x) + i0)
    out = {"cal_k": float(k), "cal_i0_a": float(i0), "cal_phan_du_mA": [float(r * 1e3) for r in res]}
    print(f"\nk = {k:.5f}, I0 = {i0 * 1e3:.4f} mA, phan du lon nhat = {np.max(np.abs(res)) * 1e3:.4f} mA")
    old = {}
    if os.path.exists(a.out):
        with open(a.out, encoding="utf-8") as f: old = json.load(f)
    old.update(out)
    with open(a.out, "w", encoding="utf-8") as f: json.dump(old, f, indent=2)
    print("Da ghi", a.out)


if __name__ == "__main__":
    main()
