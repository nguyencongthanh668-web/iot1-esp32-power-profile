"""
bai_test_pc.py - cac bai test cham tu file log cua IoT-1 (can iot1lib.py cung thu muc)

  python bai_test_pc.py tan-so data/<run_id>/logger.csv            tan so lay mau, mat mau, mat mau an
  python bai_test_pc.py lich-gui data/<run_id>/gateway.csv         chu ky gui 5 s, thoi gian ACK, timeout de xuat
  python bai_test_pc.py trich data/<run_id>/logger.csv --tu 10 --den 40 --ra doan.csv    cat mot doan ra CSV de mo bang Excel
  python bai_test_pc.py goi-loi                                    gui goi trung / goi sai toi Gateway (laptop noi Wi-Fi IOT1_GW)
  python bai_test_pc.py mo-phong                                   anh huong cua chu ky mau (gia lap, khong can mach)
"""
import argparse, os
import numpy as np
import iot1lib as L

T_DD = {"0x4125": 1100.0, "0x4325": 4400.0}


def tan_so(path, T_dd=None, ve=True):
    g = L.read_logger(path)
    t, idx = g["t_us"], g["idx"]
    if len(t) < 100:
        raise SystemExit("File co qua it mau")
    T_dd = T_dd or T_DD.get(g["hdr"].get("cfg", "0x4125"), 1100.0)
    dt = np.diff(t).astype(float)
    med = float(np.median(dt))
    # chi tin trung vi khi no gan danh dinh; neu doc khong kip, trung vi se thanh 2T
    T = med if abs(med / T_dd - 1) <= 0.15 else T_dd
    cua_so = np.maximum(np.rint(dt / T), 1)
    didx = np.diff(idx)
    mat_idx = int(np.sum(didx[didx > 1] - 1))
    mat_tong = int(np.sum(cua_so - 1))
    don = dt[cua_so == 1]
    r = {"n": len(t), "thoi_luong_s": (t[-1] - t[0]) * 1e-6, "T_trung_vi_us": med, "f_danh_dinh_Hz": 1e6 / T_dd,
         "f_thuc_Hz": 1e6 * len(dt) / (t[-1] - t[0]), "jitter_sigma_us": float(np.std(don)),
         "dt_min_us": float(dt.min()), "dt_max_us": float(dt.max()),
         "mat_theo_idx": mat_idx, "mat_theo_dt": mat_tong, "mat_an": mat_tong - mat_idx}
    # datasheet INA226: chu ky toi da = 1,1 lan danh dinh; phia nhanh lay cung bien 10 %
    ok = {"chu_ky_trong_10pct": abs(med / T_dd - 1) <= 0.10, "dt_max_duoi_10ms": dt.max() <= 10_000,
          "khong_mat_mau": mat_tong == 0}
    for k, v in r.items():
        print(f"{k:18s} {v:.3f}" if isinstance(v, float) else f"{k:18s} {v}")
    for k, v in ok.items():
        print(f"{'DAT' if v else 'KHONG DAT':10s} {k}")
    if ve:
        import matplotlib; matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        fig, ax = plt.subplots(figsize=(8, 3.6))
        ax.hist(dt, bins=120, color="#2f6f9f"); ax.set_yscale("log")
        ax.axvline(1.5 * T, color="#b03030", lw=1, ls="--", label="ngưỡng mất mẫu 1,5T")
        ax.set_xlabel("Khoảng cách giữa hai mẫu (µs)"); ax.set_ylabel("Số lần"); ax.legend(frameon=False)
        out = os.path.splitext(path)[0] + "_tan_so.png"
        fig.tight_layout(); fig.savefig(out, dpi=150); plt.close(fig); print("Bieu do:", out)
    r["ok"] = ok
    return r


def lich_gui(path, T_ms=5000):
    log = L.read_gateway(path)["log"]
    tx = {e["seq"]: e["t_us"] for e in log if L.EV[e["event"]] == "TX_START"}
    ack = {e["seq"]: e["t_us"] for e in log if L.EV[e["event"]] == "ACK_RX"}
    n_to = sum(L.EV[e["event"]] == "TIMEOUT" for e in log)
    if len(tx) < 3:
        raise SystemExit("Khong du su kien TX_START")
    s = np.array(sorted(tx)); t = np.array([tx[k] for k in s], float)
    han = t[0] + (s - s[0]) * T_ms * 1000.0
    lech = t - han
    print(f"So lan gui {len(s)}, chu ky trung binh {np.mean(np.diff(t)) / 1000:.3f} ms")
    print(f"Lech so voi han ly tuong: max {np.max(np.abs(lech)) / 1000:.3f} ms, troi cuoi luot {lech[-1] / 1000:.3f} ms")
    rtt = np.array([ack[k] - tx[k] for k in s if k in ack], float) / 1000
    if len(rtt):
        p = np.percentile(rtt, [50, 95, 99])
        print(f"Thoi gian cho ACK (ms): trung vi {p[0]:.2f}, p95 {p[1]:.2f}, p99 {p[2]:.2f}, max {rtt.max():.2f}, TIMEOUT {n_to}")
        print(f"Timeout de xuat = 2 x max = {2 * rtt.max():.0f} ms (dang dung 1000 ms)")
    return lech, rtt


def trich(path, tu=0.0, den=None, ra="doan.csv", calib=None, gop_ms=0.0, vn=False):
    """Ghi t_s, I_mA, S0, S1, GW_RX. gop_ms > 0: lay trung binh moi gop_ms de file nho lai."""
    import csv, json
    g = L.read_logger(path)
    meta = json.load(open(calib, encoding="utf-8")) if calib else {}
    t = (g["t_us"] - g["t_us"][0]) * 1e-6
    i = L.current_a(g["raw"], meta) * 1e3
    m = (t >= tu) & (t <= (den if den is not None else t[-1]))
    t, i, tu_us = t[m], i[m], g["t_us"][m]
    if not len(t):
        raise SystemExit("Khong co mau nao trong khoang nay")
    muc = []
    for pin in (L.PIN_S0, L.PIN_S1, L.PIN_GWRX):
        e = g["edges"].get(pin, [])
        te = np.array([x for x, _ in e], dtype=np.int64); lv = np.array([0] + [y for _, y in e])
        muc.append(lv[np.searchsorted(te, tu_us, side="right")])
    if gop_ms > 0:
        k = ((t - t[0]) / (gop_ms / 1000)).astype(int); n = np.bincount(k); co = n > 0
        tb = lambda x: np.bincount(k, x)[co] / n[co]
        t, i = tb(t), tb(i); muc = [np.maximum.reduceat(x, np.r_[0, np.flatnonzero(np.diff(k)) + 1]) for x in muc]
    f_so = (lambda x, d: f"{x:.{d}f}".replace(".", ",")) if vn else (lambda x, d: f"{x:.{d}f}")
    with open(ra, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f, delimiter=";" if vn else ",")
        w.writerow(["t_s", "I_mA", "S0", "S1", "GW_RX"])
        for r in zip(t, i, *muc):
            w.writerow([f_so(r[0], 6), f_so(r[1], 4), *map(int, r[2:])])
    print(f"Da ghi {len(t)} dong vao {ra}; I trung binh {np.mean(i):.4f} mA, min {i.min():.4f}, max {i.max():.4f}")
    if len(t) > 1_048_575:
        print("CANH BAO: Excel chi mo duoc 1 048 576 dong. Dung --tu/--den hoac --gop-ms.")


def goi_loi(ip="192.168.4.1", port=5005):
    """Gui 1 goi dung, gui lai y het, roi goi sai magic va goi thieu byte. Goi trung van phai duoc ACK,
    goi sai thi khong. Dong G,... tren Gateway phai ghi dup=0 roi dup=1."""
    import random, socket, struct
    run = random.getrandbits(32); MAGIC = 0x31544F49
    goi = lambda m, seq: struct.pack("<IBBHIIq40x", m, 1, 99, 0, run, seq, 0)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(1.0)
    ca = [("goi dung seq 7", goi(MAGIC, 7), True), ("gui lai seq 7 (trung)", goi(MAGIC, 7), True),
          ("sai magic", goi(0x12345678, 8), False), ("thieu 4 byte", goi(MAGIC, 9)[:-4], False),
          ("goi dung seq 10", goi(MAGIC, 10), True)]
    dat = True
    for ten, b, mong in ca:
        s.sendto(b, (ip, port))
        try:
            m, ty, _, _, r, q = struct.unpack("<IBBHII", s.recv(64)[:16])
            co = m == MAGIC and ty == 2 and r == run and q == struct.unpack("<I", b[12:16])[0]
        except socket.timeout:
            co = False
        dat &= co == mong
        print(f"{'DAT' if co == mong else 'KHONG DAT':10s} {ten}: {'co ACK' if co else 'khong co ACK'}")
    print(f"run_id = {run}; tren Gateway: rx_unique = 2, rx_dup = 1, rx_bad tang 2")
    return dat


def mo_phong():
    """Dong DUT GIA DINH: nen 3 mA; 102,4 ms thuc day nghe beacon 3 ms x 95 mA; 5 s gui tin 30 ms x 95 mA,
    trong do co 4 xung phat 200 us x 230 mA. So hai cach lay mau o cung chu ky."""
    h = 10                                             # buoc luoi 10 us
    n = 60_000_000 // h; t = np.arange(n) * h
    i = np.full(n, 3.0); i[(t % 102_400) < 3000] = 95.0
    s0 = ((t - 2_500_000) % 5_000_000) < 30_000; i[s0] = 95.0
    for k in range(4):
        i[((t - 2_500_000 - 4000 - 6000 * k) % 5_000_000) < 200] = 230.0
    c = np.concatenate([[0], np.cumsum(i)]); q_true = i.mean(); q_s0 = i[s0].sum()
    cs0 = np.concatenate([[0], np.cumsum(s0)])
    rows = []
    for T in [140, 204, 332, 588, 1100, 2116, 4156, 8244, 20_000, 50_000]:
        e_tt, e_ph = [], []
        for ph in np.linspace(0, 1, 20, endpoint=False):       # 20 pha bat dau khac nhau
            k = ((np.arange(int((n * h - T) // T)) + ph) * T / h).astype(int)
            e_tt.append(i[k].mean() / q_true - 1)              # lay tuc thoi
            m = (c[k[1:]] - c[k[:-1]]) / (k[1:] - k[:-1])      # trung binh ca cua so (nhu INA226)
            w = cs0[k[1:]] - cs0[k[:-1]]                       # chia pha theo ti le thoi gian
            e_ph.append((m * w).sum() / q_s0 - 1)
        e_tb = [(c[k[-1]] - c[k[0]]) / (k[-1] - k[0]) / q_true - 1]
        rows.append((T, 100 * np.max(np.abs(e_tt)), 100 * abs(e_tb[0]), 100 * np.max(np.abs(e_ph))))
    print("T_us  tuc_thoi_max_%  trung_binh_%  trung_binh_pha_gui_max_%")
    for r in rows:
        print(f"{r[0]:6d}  {r[1]:8.2f}  {r[2]:8.3f}  {r[3]:8.2f}")
    return rows


if __name__ == "__main__":
    ap = argparse.ArgumentParser(); sp = ap.add_subparsers(dest="c", required=True)
    a = sp.add_parser("tan-so"); a.add_argument("file"); a.add_argument("--T", type=float, help="chu ky danh dinh (us)")
    b = sp.add_parser("lich-gui"); b.add_argument("file"); b.add_argument("--chu-ky-ms", type=float, default=5000)
    e = sp.add_parser("trich"); e.add_argument("file"); e.add_argument("--tu", type=float, default=0.0)
    e.add_argument("--den", type=float); e.add_argument("--ra", default="doan.csv"); e.add_argument("--calib")
    e.add_argument("--gop-ms", type=float, default=0.0); e.add_argument("--vn", action="store_true", help="dau phay thap phan, cot cach bang ;")
    d = sp.add_parser("goi-loi"); d.add_argument("--ip", default="192.168.4.1")
    sp.add_parser("mo-phong")
    x = ap.parse_args()
    if x.c == "tan-so": tan_so(x.file, x.T)
    elif x.c == "lich-gui": lich_gui(x.file, x.chu_ky_ms)
    elif x.c == "trich": trich(x.file, x.tu, x.den, x.ra, x.calib, x.gop_ms, x.vn)
    elif x.c == "goi-loi": goi_loi(x.ip)
    else: mo_phong()
