"""
phan_tich_v01.py v0.1 (Tuan 13) - phan tich toi thieu mot file logger
- Doc dong S,idx,t_us,raw (logger v0.2 / v0.3 / v1.0 deu dung dinh dang nay).
- Doi raw -> dong: I = raw x 2,5 uV / 0,1 ohm.  Cong suat P = V0 x I (V0 co dinh).
- Tich phan hinh thang theo timestamp that; dong trung binh co trong so thoi gian.
- Kiem tra: khoang mau lon nhat (<= 10 ms), so mau thieu (sample_index nhay coc).
Chua co: hieu chuan, tru dong nen, phan pha theo marker, chi so mang (co o v0.2, v1.0).
Chay:  python phan_tich_v01.py sim.csv --v0 3.3
"""
import argparse


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file"); ap.add_argument("--v0", type=float, default=3.3)
    a = ap.parse_args()
    idx, t, i = [], [], []
    for line in open(a.file, encoding="utf-8", errors="replace"):
        p = line.strip().split(",")
        if p[0] == "S" and len(p) == 4:
            idx.append(int(p[1])); t.append(int(p[2])); i.append(int(p[3]) * 2.5e-6 / 0.1)
    E = q = 0.0
    gap_max = missing = 0
    for k in range(1, len(t)):
        dt = (t[k] - t[k - 1]) * 1e-6
        E += a.v0 * (i[k] + i[k - 1]) / 2 * dt      # J
        q += (i[k] + i[k - 1]) / 2 * dt             # C
        gap_max = max(gap_max, t[k] - t[k - 1])
        missing += max(0, idx[k] - idx[k - 1] - 1)
    T = (t[-1] - t[0]) * 1e-6
    print(f"So mau: {len(t)}, thoi luong: {T:.3f} s")
    print(f"I_tb = {q / T * 1e3:.3f} mA, E = {E:.4f} J, P_tb = {E / T * 1e3:.2f} mW")
    print(f"Khoang mau lon nhat = {gap_max / 1000:.3f} ms, mau thieu = {missing}")
    print("DAT" if gap_max <= 10000 and missing == 0 else "CHUA DAT: khoang mau > 10 ms hoac mat mau")


if __name__ == "__main__":
    main()
