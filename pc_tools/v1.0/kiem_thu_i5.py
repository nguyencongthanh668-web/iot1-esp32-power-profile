"""I5: tao log 2 phut, bo 1 trong 500 mau roi danh lai idx cho lien, xem quality() co phat hien khong."""
import os
import gia_lap
import iot1lib as L

gia_lap.make("data/i5", 2.0)
with open("data/i5/logger.csv") as f:
    dong = f.read().splitlines()
ra, k, idx, bo = [], 0, 0, 0
for d in dong:
    if d.startswith("S,"):
        k += 1
        if k % 500 == 0:
            bo += 1
            continue
        p = d.split(","); p[1] = str(idx); idx += 1; d = ",".join(p)
    ra.append(d)
os.makedirs("data/i5_mat", exist_ok=True)
with open("data/i5_mat/logger.csv", "w") as f:
    f.write("\n".join(ra) + "\n")
print(f"Da bo {bo} mau, danh lai idx lien tuc tu 0 den {idx - 1}")
q = L.quality(L.read_logger("data/i5_mat/logger.csv"))
print("quality():", {x: q[x] for x in ("n", "thieu_mau", "mat_theo_dt", "mat_an", "khoang_mau_max_us", "ok") if x in q})
print("=> quality()", "phat hien dung" if bo in (q["thieu_mau"], q.get("mat_an")) and not q["ok"] else "KHONG phat hien duoc")
