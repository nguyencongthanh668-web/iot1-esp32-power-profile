"""h4.py - lenh ngan cho ngay do H4 (goi lai thu_log.py, do_nen.py, phan_tich_nang_luong.py)

  python h4.py r6           kiem tra hieu chuan, dang noi day tam duoi R6 xuong GND
  python h4.py ien          do I_EN voi con dien tro dang cam o EN (1k hoac 330)
  python h4.py 1 dau        luot 1: do nen dau  (1k DANG CAM o EN, HW-131 BAT)
  python h4.py 1 chay       luot 1: chay 30 phut (1k DA RUT, HW-131 TAT, bat sau khi thay "Dang ghi")
  python h4.py 1 cuoi       luot 1: do nen cuoi (1k DANG CAM o EN, HW-131 BAT)
  python h4.py 1 chup       luot 1: chup man hinh
Thu tu 5 luot: 1=C0  2=C1  3=C2  4=C0  5=C1
"""
import json, os, subprocess, sys
from datetime import datetime

CC = os.path.dirname(os.path.abspath(__file__))
PC = os.path.join(os.path.dirname(os.path.dirname(CC)), "pc_tools", "v1.0")
os.chdir(PC); sys.path[:0] = [PC, CC]
LUOT = {1: "C0", 2: "C1", 3: "C2", 4: "C0", 5: "C1"}
SO = os.path.join(CC, "h4_so_luot.json")          # nho thu muc cua tung luot
NGAY = f"{datetime.now():%d-%m}"
R6 = 35.93


def hoi(chu, lo, hi):
    while True:
        try:
            x = float(input(chu).strip().replace(",", "."))
            if lo <= x <= hi: return x
        except ValueError:
            pass
        print(f"  So phai trong khoang {lo} den {hi}. Go lai.")


def cong(can_u4):
    import serial
    from serial.tools import list_ports
    from do_iot1 import mo_cong, Dong, cho
    ds = [x.device for x in list_ports.comports() if "CP210" in (x.description or "")]
    u1, khac = None, []
    for c in ds:
        s = mo_cong(c, 921600); d = Dong(s)
        cho(d, lambda x: x.startswith("#BOOT"), 2)
        s.write(b"\nPING\n"); s.flush()
        ok = cho(d, lambda x: x.startswith("#PONG"), 2); s.close()
        if ok: u1 = c
        else: khac.append(c)
    if not u1: sys.exit("KHONG THAY U1. Kiem tra cap USB cua U1, nhan nut EN tren U1 roi chay lai.")
    if can_u4 and len(khac) != 1:
        sys.exit(f"Can dung 2 kit cam USB (U1 va U4), dang thay: {', '.join(ds)}. U3 KHONG duoc cam USB.")
    print(f"U1 = {u1}" + (f", U4 = {khac[0]}" if can_u4 else ""))
    return u1, khac[0] if khac else None


def chay(lenh):
    if subprocess.call([sys.executable, *lenh]): sys.exit("LENH BI LOI. Chup man hinh gui cho Claude.")


def thu(them, duoi=""):
    truoc = set(os.listdir("data"))
    chay(["thu_log.py", *them, "--calib", "calib.json"])
    moi = sorted(x for x in set(os.listdir("data")) - truoc if x.endswith(duoi))
    if not moi: sys.exit("Khong thay thu muc moi trong data.")
    return "data/" + moi[-1]


def tb_ma(d):
    import numpy as np, iot1lib as L
    log = L.read_logger(os.path.join(d, "logger.csv"))
    if len(log["raw"]) < 1000: sys.exit("GAN NHU KHONG CO DU LIEU. Chay lai lenh nay.")
    with open("calib.json", encoding="utf-8") as f: return 1e3 * float(np.mean(L.current_a(log["raw"], json.load(f))))


def doc():
    if not os.path.exists(SO): return {}
    with open(SO, encoding="utf-8") as f: return json.load(f)


def ghi(k, v):
    x = doc(); x[k] = v
    with open(SO, "w", encoding="utf-8") as f: json.dump(x, f, indent=2)


def ien_ua():
    with open("calib.json", encoding="utf-8") as f: return json.load(f)["i_en_a"] * 1e6


def chup(ten):
    import do_iot1 as D
    D.chup(D.ten_file("Buoc 11", ten))


def r6():
    input("Day tam T33 DA CAM, HW-131 DANG BAT, U1 DA CAM USB? Roi thi nhan Enter... ")
    u1, _ = cong(False)
    v = hoi("Doc ap hai dau R6 NGAY BAY GIO (V), vi du 3.150: ", 2.5, 3.6)
    print("Giu nguyen, KHONG tat nguon, KHONG rut T33. Dang ghi 20 giay...")
    d = thu(["--logger", u1, "--chi-logger", "--phut", "0.35", "--ghi-chu", "kiem tra R6"])
    i, that = tb_ma(d), v / R6 * 1e3
    if i < 60:
        print(f"\nLogger chi thay {i:.2f} mA: KHONG CO DONG QUA R6 luc ghi. Kiem tra T33 va HW-131 roi chay lai."); chup("kiem_tra_R6_khong_dong"); return
    lech = 100 * abs(i - that) / that
    print(f"\nLogger {i:.2f} mA, tinh tu dong ho {that:.2f} mA, lech {lech:.2f} %  -> {'DAT' if lech < 1.5 else 'KHONG DAT, DUNG LAI, nhan Claude'}")
    ghi("r6", [d, v, i, lech]); chup("kiem_tra_R6")


def ien():
    import shutil
    r = hoi("Dien tro do roi (ohm), vi du 995: ", 100, 2000)
    v = hoi("Ap hai dau con do luc dang bat nguon (V), vi du 1.21: ", 0.05, 3.4)
    ua = v / r * 1e6
    print(f"I_EN = {ua:.0f} uA"); u1, _ = cong(False)
    d = thu(["--logger", u1, "--chi-logger", "--phut", "1", "--ghi-chu", f"nen EN qua {r:.0f} ohm"])
    shutil.copy("calib.json", "calib_thu.json")
    chay(["do_nen.py", d, "--i-en-ua", f"{ua:.1f}", "--calib", "calib_thu.json"])
    i = tb_ma(d) - ua / 1e3
    x = doc().get("ien", []) + [[d, r, v, ua, i]]; ghi("ien", x)
    for _, a, b, c, e in x: print(f"  R={a:.0f} ohm  V={b:.3f} V  I_EN={c:.0f} uA  I_nen={e:.4f} mA")
    chup(f"I_EN_{r:.0f}ohm")


def nen(n, khi):
    ch = LUOT[n]; k = f"{n}_{ch}"; x = doc()
    if khi == "cuoi" and f"{k}_dau" not in x: sys.exit("Chua co nen dau cua luot nay.")
    u1, _ = cong(False)
    d = thu(["--logger", u1, "--chi-logger", "--phut", "1", "--ghi-chu", f"nen {khi} H4 luot {n} {ch}"])
    i = tb_ma(d)
    if not 5.9 < i < 6.55:
        print(f"\nDong = {i:.2f} mA, PHAI khoang 6.2 mA. KHONG luu so nen nay.")
        sys.exit("Khoang 6.8 mA la dang cam NHAM con 330 ohm.\nKiem tra: 1k da cam tu EN xuong GND chua? HW-131 da bat chua? JP1 da noi chua? Sua xong chay lai.")
    ghi(f"{k}_{khi}", d)
    ds = [d] if khi == "dau" else [x[f"{k}_dau"], d]
    chay(["do_nen.py", *ds, "--i-en-ua", f"{ien_ua():.1f}", "--calib", "calib.json"])
    print(f"\nOK, nen {khi} luot {n} ({ch}): {i:.3f} mA"); chup(f"H4_{k}_nen_{khi}")


def luot(n):
    ch = LUOT[n]; k = f"{n}_{ch}"
    if f"{k}_dau" not in doc(): sys.exit(f"Chua do nen dau. Chay: python h4.py {n} dau")
    print(f"LUOT {n}: U3 phai dang nap ban {ch} 30 phut")
    v0 = hoi("V0 vua do tai IN+ (V), vi du 3.28: ", 3.1, 3.5)
    input("HW-131 DA TAT va 1k DA RUT khoi EN chua? Roi thi nhan Enter... ")
    u1, u4 = cong(True)
    print("\n>>> Doi hien 'Dang ghi ...' ROI MOI BAT HW-131. Sau do khong cham vao mach.\n")
    d = thu(["--logger", u1, "--gateway", u4, "--cau-hinh", ch, "--v0", str(v0), "--phut", "35",
             "--ghi-chu", f"H4 {ch} luot {n} {NGAY}"], "_" + ch)
    ghi(f"{k}_chay", d); kiem(n)


def kiem(n):
    ch = LUOT[n]; k = f"{n}_{ch}"; d = doc()[f"{k}_chay"]
    chay(["phan_tich_nang_luong.py", d])
    with open(d + "/summary.json", encoding="utf-8") as f: s = json.load(f)
    m = s["mang"]; I = s["I_tb_mA"]
    lo, hi = {"C0": (80, 120), "C1": (20, 40), "C2": (7, 15)}[ch]
    ds = [("So tin U3 gui = 359", m["N_TX_CREATED"] == 359, m["N_TX_CREATED"]),
          ("So tin U4 nhan >= 356", m["RX_UNIQUE"] >= 356, m["RX_UNIQUE"]),
          ("Thoi gian khoang 1800 s", 1790 < s["cua_so_s"] < 1810, round(s["cua_so_s"], 1)),
          ("Xung GW_RX khop", bool(s["kiem_tra_GW_RX"]["khop"]), s["kiem_tra_GW_RX"]["khop"]),
          ("Lech dong bo < 1122 us", s["dong_bo"]["phan_du_max_us"] < 1122, round(s["dong_bo"]["phan_du_max_us"])),
          ("Mat duoi 100 mau", s["chat_luong"]["mat_theo_dt"] < 100, s["chat_luong"]["mat_theo_dt"]),
          (f"Dong dung kieu {ch} ({lo}-{hi} mA)", lo < I < hi, f"{I:.2f} mA")]
    print(f"\n===== LUOT {n} {ch} =====")
    for t, ok, g in ds: print(f"  {'OK ' if ok else '???'}  {t}: {g}")
    print(f"  RSSI trung binh {m['rssi_tb_dbm']:.1f} dBm")
    print("DUNG DUOC." if all(x[1] for x in ds) else "CO DONG ???: chup lai va nhan Claude truoc khi lam tiep.")
    print(f"\nNHO CHUP:  python {os.path.join(CC, 'h4.py')} {n} chup")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["r6"]: r6()
    elif a == ["ien"]: ien()
    elif len(a) == 2 and a[0] in "12345" and a[1] in ("dau", "cuoi", "chay", "chup", "kiem"):
        n = int(a[0])
        {"dau": lambda: nen(n, "dau"), "cuoi": lambda: nen(n, "cuoi"), "chay": lambda: luot(n),
         "kiem": lambda: kiem(n), "chup": lambda: chup(f"H4_{n}_{LUOT[n]}")}[a[1]]()
    else: print(__doc__)
