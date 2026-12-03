"""
phan_tich_v02.py v0.2 (Tuan 14) - phan tich file logger co hieu chuan, dong nen, marker
Them so voi v0.1:
  - Hieu chuan: I_that = (I_do - I0) / k  (lay tu calib.json).
  - Tru dong nen cua kit: I_esp = I_that - I_nen (tuy chon --i-nen-ma).
  - Dien ap tai DUT: V_DUT = V0 - I x R_shunt (khong coi V0 la hang so nua).
  - Dem canh S0, S1, GW_RX (dong E,pin,level,t_us cua logger v0.3) de kiem tra marker.
  - Dong trung binh theo tung cua so 60 s de thay do troi.
Chua co: dong bo voi log cua DUT, nang luong theo pha, chi so mang (co o v1.0).
Chay:  python phan_tich_v02.py logger.csv --calib calib.json --v0 3.30 --i-nen-ma 1.77
"""
import argparse, json


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file"); ap.add_argument("--calib")
    ap.add_argument("--v0", type=float, default=3.3); ap.add_argument("--i-nen-ma", type=float, default=0.0)
    a = ap.parse_args()
    k, i0 = 1.0, 0.0
    if a.calib:
        c = json.load(open(a.calib)); k, i0 = c.get("cal_k", 1.0), c.get("cal_i0_a", 0.0)
    idx, t, it = [], [], []
    edges = {}
    for line in open(a.file, encoding="utf-8", errors="replace"):
        p = line.strip().split(",")
        try:
            if p[0] == "S" and len(p) == 4:
                idx.append(int(p[1])); t.append(int(p[2])); it.append((int(p[3]) * 2.5e-6 / 0.1 - i0) / k)
            elif p[0] == "E" and len(p) == 4:
                edges.setdefault(int(p[1]), [0, 0])[int(p[2])] += 1
        except ValueError:
            pass
    i_nen = a.i_nen_ma / 1e3
    E = q = 0.0
    gap_max = missing = 0
    win, win_q, win_t0 = [], 0.0, t[0]
    for n in range(1, len(t)):
        dt = (t[n] - t[n - 1]) * 1e-6
        i_esp = ((it[n] - i_nen) + (it[n - 1] - i_nen)) / 2
        v = a.v0 - (it[n] + it[n - 1]) / 2 * 0.1
        E += v * i_esp * dt; q += i_esp * dt; win_q += i_esp * dt
        gap_max = max(gap_max, t[n] - t[n - 1]); missing += max(0, idx[n] - idx[n - 1] - 1)
        if t[n] - win_t0 >= 60e6:
            win.append(win_q / ((t[n] - win_t0) * 1e-6) * 1e3); win_q, win_t0 = 0.0, t[n]
    T = (t[-1] - t[0]) * 1e-6
    print(f"Thoi luong {T:.1f} s, {len(t)} mau; khoang mau lon nhat {gap_max / 1000:.3f} ms; mau thieu {missing}")
    print(f"I_esp trung binh = {q / T * 1e3:.4f} mA (da tru nen {a.i_nen_ma} mA); E = {E:.4f} J")
    if win:
        print("I trung binh tung 60 s (mA):", ", ".join(f"{w:.3f}" for w in win))
    for pin, name in [(32, "S0"), (33, "S1"), (19, "GW_RX")]:
        if pin in edges:
            print(f"Canh {name}: len {edges[pin][1]}, xuong {edges[pin][0]}")


if __name__ == "__main__":
    main()
