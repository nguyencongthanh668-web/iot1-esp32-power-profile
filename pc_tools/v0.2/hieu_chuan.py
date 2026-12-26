"""
hieu_chuan.py v0.2 (Tuan 14) - uoc luong k va I0 tu cac file logger o tung muc tai tinh
Chay:  python hieu_chuan.py hotai.csv:0 r3k3.csv:0.998 r330.csv:9.97 r33.csv:99.6
       (so sau ':' la dong doc tren dong ho van nang, mA)
Mo hinh I_do = k * I_that + I0, binh phuong toi thieu; in phan du tung diem.
Ghi ket qua vao calib.json (phan_tich_v02.py va pc_tools v1.0 dung lai).
"""
import json, sys


def mean_i(path):
    s = n = 0
    for line in open(path, encoding="utf-8", errors="replace"):
        p = line.split(",")
        if p[0] == "S" and len(p) == 4:
            s += int(p[3]); n += 1
    return s / n * 2.5e-6 / 0.1, n


def main():
    xs, ys = [], []
    for arg in sys.argv[1:]:
        path, ref = arg.rsplit(":", 1)
        i, n = mean_i(path)
        xs.append(float(ref) / 1e3); ys.append(i)
        print(f"{path:30s} dong ho {float(ref):9.3f} mA   INA226 {i * 1e3:9.3f} mA   ({n} mau)")
    n = len(xs); mx = sum(xs) / n; my = sum(ys) / n
    k = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)
    i0 = my - k * mx
    for x, y in zip(xs, ys):
        print(f"  phan du tai {x * 1e3:8.3f} mA: {(y - (k * x + i0)) * 1e3:+.4f} mA")
    print(f"k = {k:.5f}, I0 = {i0 * 1e3:.4f} mA")
    json.dump({"cal_k": k, "cal_i0_a": i0}, open("calib.json", "w"), indent=2)
    print("Da ghi calib.json")


if __name__ == "__main__":
    main()
