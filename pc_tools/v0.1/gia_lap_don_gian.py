"""
gia_lap_don_gian.py v0.1 (Tuan 13) - tao file logger.csv gia lap: dong nen + xung moi 5 s
Dung de kiem tra cong thuc tich phan TRUOC khi co phan cung.
Chay:  python gia_lap_don_gian.py sim.csv --giay 60
Dap an in ra man hinh de so voi phan_tich_v01.py.
"""
import argparse
import random

LSB_V, R = 2.5e-6, 0.1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out"); ap.add_argument("--giay", type=float, default=60)
    ap.add_argument("--i-nen-ma", type=float, default=20.0)
    ap.add_argument("--i-xung-ma", type=float, default=120.0)
    ap.add_argument("--t-xung-ms", type=float, default=30.0)
    ap.add_argument("--v0", type=float, default=3.3)
    a = ap.parse_args()
    random.seed(1)
    dt, t, n = 1100, 0, 0
    with open(a.out, "w") as f:
        while t <= a.giay * 1e6:
            in_pulse = (t % 5_000_000) < a.t_xung_ms * 1000
            i = (a.i_xung_ma if in_pulse else a.i_nen_ma) / 1e3
            f.write(f"S,{n},{t},{round(i * R / LSB_V)}\n")
            n += 1; t += dt + random.randint(-20, 20)
    n_xung = int(a.giay // 5) + 1
    i_tb = a.i_nen_ma + (a.i_xung_ma - a.i_nen_ma) * n_xung * a.t_xung_ms / 1000 / a.giay
    print(f"Dap an gan dung: I_tb = {i_tb:.3f} mA, E = {a.v0 * i_tb / 1e3 * a.giay:.4f} J (V0 = {a.v0} V)")


if __name__ == "__main__":
    main()
