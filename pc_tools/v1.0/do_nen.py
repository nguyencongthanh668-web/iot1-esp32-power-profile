"""
do_nen.py v1.0 - tinh dong nen cua kit DUT (EN noi GND) va ghi vao calib.json (buoc I5)

Ghi 60 s bang thu_log.py --chi-logger khi EN cua DUT noi GND; doc dong qua day EN-GND bang
dong ho thang uA (I_EN). Chay:
  python do_nen.py data/<run_nen_dau> [data/<run_nen_cuoi>] --i-en-ua 330 --calib calib.json
I_nen = I_do(EN=GND) - I_EN. Neu do dau va cuoi luot lech > 5 % thi canh bao (xem nhat ky Tuan 13).
"""
import argparse, json, os
import numpy as np
import iot1lib as L


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("folders", nargs="+")
    ap.add_argument("--i-en-ua", type=float, required=True)
    ap.add_argument("--calib", default="calib.json")
    a = ap.parse_args()
    meta = {}
    if os.path.exists(a.calib):
        with open(a.calib, encoding="utf-8") as f: meta = json.load(f)
    vals = []
    for d in a.folders:
        log = L.read_logger(os.path.join(d, "logger.csv"))
        i = float(np.mean(L.current_a(log["raw"], meta)))
        vals.append(i); print(f"{d}: I_do(EN=GND) = {i * 1e3:.4f} mA")
    i_m = float(np.mean(vals))
    if len(vals) > 1 and abs(vals[-1] - vals[0]) / i_m > 0.05:
        print("CANH BAO: dong nen thay doi > 5 % giua cac lan do")
    meta.update({"i_nen_en_gnd_a": i_m, "i_en_a": a.i_en_ua * 1e-6})
    print(f"I_nen = {i_m * 1e3:.4f} - {a.i_en_ua / 1e3:.4f} = {(i_m - a.i_en_ua * 1e-6) * 1e3:.4f} mA")
    with open(a.calib, "w", encoding="utf-8") as f: json.dump(meta, f, indent=2)


if __name__ == "__main__":
    main()
