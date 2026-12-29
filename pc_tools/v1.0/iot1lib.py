"""
iot1lib.py - thu vien phan tich dung chung cho pc_tools v1.0 (IoT-1, Nhom 3)

Doc log cua logger (S/E), Gateway (G/L) va meta.json; doi raw INA226 ra dong dien;
dong bo dong ho DUT -> logger; tich phan nang luong theo pha; tinh cac chi so cua de bai.
Chi dung thu vien chuan + numpy.
"""
import json
import numpy as np

LSB_V = 2.5e-6          # buoc dien ap shunt cua INA226 (V/bit)
PIN_S0, PIN_S1, PIN_GWRX = 32, 33, 19   # chan logger
EV = {0: "BOOT", 1: "RUN_START", 2: "CONNECT_START", 3: "GOT_IP", 4: "DISCONNECT",
      5: "TX_START", 6: "ACK_RX", 7: "TIMEOUT", 8: "SEND_ERR", 9: "TX_END", 10: "RUN_END",
      11: "TAO"}          # TAO: DUT v1.1 tao mot ban tin (co the chua gui, dang gom)
PHASES = {0: "cho", 1: "giao_tiep", 2: "ket_noi", 3: "du_phong"}


# ---------------------------------------------------------------- doc file
def read_logger(path):
    """Tra ve dict: idx, t_us, raw (numpy), edges {pin: [(t_us, level)]}, hdr, end."""
    idx, t, raw, edges, hdr, end, stats = [], [], [], {}, {}, {}, []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            p = line.strip().split(",")
            if not p or not p[0]:
                continue
            try:
                if p[0] == "S" and len(p) == 4:
                    idx.append(int(p[1])); t.append(int(p[2])); raw.append(int(p[3]))
                elif p[0] == "E" and len(p) == 4:
                    edges.setdefault(int(p[1]), []).append((int(p[3]), int(p[2])))
                elif p[0] in ("#HDR", "#END"):
                    d = hdr if p[0] == "#HDR" else end
                    d.update(kv.split("=", 1) for kv in p[1:] if "=" in kv)
                elif p[0] == "#STAT":
                    stats.append([int(x) for x in p[1:4]])
            except ValueError:
                continue    # dong hong (vd. mat byte tren UART) -> bo qua, da dem qua sample_index
    return {"idx": np.array(idx, dtype=np.int64), "t_us": np.array(t, dtype=np.int64),
            "raw": np.array(raw, dtype=np.int64), "edges": edges, "hdr": hdr, "end": end, "stats": stats}


def read_gateway(path, run_id=None):
    """G: goi DATA Gateway nhan; L: log RAM cua DUT. Tra ve dict."""
    rx, log, hdr = [], [], {}
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            p = line.strip().split(",")
            try:
                if p[0] == "G" and len(p) == 6:
                    rx.append({"t_us": int(p[1]), "run_id": int(p[2]), "seq": int(p[3]), "rssi": int(p[4]), "dup": int(p[5])})
                elif p[0] == "L" and len(p) == 5:
                    log.append({"run_id": int(p[1]), "t_us": int(p[2]), "seq": int(p[3]), "event": int(p[4])})
                elif p[0] == "#GW_HDR":
                    hdr.update(kv.split("=", 1) for kv in p[2:] if "=" in kv)
            except ValueError:
                continue
    if run_id is None and log:
        run_id = log[-1]["run_id"]
    if run_id is not None:
        rx = [r for r in rx if r["run_id"] == run_id]
        log = [e for e in log if e["run_id"] == run_id]
    # log co the bi lap (DUT gui LOG_END 3 lan, goi LOG co the lap) -> loai trung
    seen, ulog = set(), []
    for e in log:
        k = (e["t_us"], e["seq"], e["event"])
        if k not in seen:
            seen.add(k); ulog.append(e)
    ulog.sort(key=lambda e: e["t_us"])
    return {"rx": rx, "log": ulog, "hdr": hdr, "run_id": run_id}


def read_meta(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


# ---------------------------------------------------------------- dong dien, cong suat
def current_a(raw, meta):
    """Dong qua shunt (A) sau hieu chuan: I_that = (I_do - I0) / k."""
    r = meta.get("r_shunt_ohm", 0.1)
    i_meas = raw * LSB_V / r
    k = meta.get("cal_k", 1.0)
    i0 = meta.get("cal_i0_a", 0.0)
    return (i_meas - i0) / k


def baseline_a(meta):
    """Dong nen cua kit: I_nen = I_do(EN=GND) - I_EN (dong qua day EN-GND)."""
    return meta.get("i_nen_en_gnd_a", 0.0) - meta.get("i_en_a", 0.0)


def power_w(i_total, i_esp, meta):
    """Cong suat cua ESP32: V_DUT * I_esp, voi V_DUT = V0 - I_total * (R_shunt + R_day)."""
    v0 = meta.get("v0_v", 3.3)
    r = meta.get("r_shunt_ohm", 0.1) + meta.get("r_day_ohm", 0.0)
    return (v0 - i_total * r) * i_esp


# ---------------------------------------------------------------- chat luong du lieu
T_DANH_DINH_US = {"0x4125": 1100.0, "0x4325": 4400.0}


def mat_theo_thoi_gian(t_us, cfg="0x4125"):
    """So mau mat tinh theo khoang thoi gian, thay ca khi sample_index van lien (bai I5)."""
    dt = np.diff(np.asarray(t_us)).astype(float)
    dt = dt[dt > 0]
    if len(dt) == 0:
        return 0
    T_dd = T_DANH_DINH_US.get(cfg, 1100.0)
    med = float(np.median(dt))
    T = med if abs(med / T_dd - 1) <= 0.15 else T_dd      # trung vi lech xa danh dinh: khong tin
    return int(np.sum(np.maximum(np.rint(dt / T), 1) - 1))


def quality(log, max_gap_us=10_000):
    idx, t = log["idx"], log["t_us"]
    if len(t) < 2:
        return {"n": int(len(t)), "ok": False, "ly_do": "khong du mau"}
    d_idx = np.diff(idx)
    d_t = np.diff(t)
    missing = int(np.sum(d_idx[d_idx > 1] - 1))
    mat_dt = mat_theo_thoi_gian(t, log["hdr"].get("cfg", "0x4125"))
    q = {"n": int(len(t)), "thieu_mau": missing, "mat_theo_dt": mat_dt, "mat_an": max(mat_dt - missing, 0),
         "khoang_mau_tb_us": float(np.mean(d_t)),
         "khoang_mau_max_us": int(np.max(d_t)), "drop_logger": int(log["end"].get("drop", 0) or 0)}
    q["ok"] = bool(missing == 0 and mat_dt == 0 and q["khoang_mau_max_us"] <= max_gap_us and q["drop_logger"] == 0
                   and np.all(d_t > 0))
    return q


# ---------------------------------------------------------------- dong bo
def edge_times(log, pin, level=None):
    e = log["edges"].get(pin, [])
    return np.array([t for t, lv in e if level is None or lv == level], dtype=np.int64)


def noi_suy_dong_ho(t_dut, t_log, q, m=12):
    """Doi gio DUT -> logger theo tung doan giua hai canh S0 lien tiep.
    Ngoai khoang co canh thi keo dai theo do doc cua m khoang gan nhat."""
    x = np.asarray(t_dut, dtype=float); y = np.asarray(t_log, dtype=float); q = np.asarray(q, dtype=float)
    m = min(m, len(x) - 1)
    a0 = (y[m] - y[0]) / (x[m] - x[0]); a1 = (y[-1] - y[-1 - m]) / (x[-1] - x[-1 - m])
    r = np.interp(q, x, y)
    r = np.where(q < x[0], y[0] + a0 * (q - x[0]), r)
    return np.where(q > x[-1], y[-1] + a1 * (q - x[-1]), r)


def fit_sync(t_dut, t_log):
    """Dong bo dong ho DUT -> logger. Khop tren cap chan, kiem tra phan du tren cap le.
    phan_du_max_us, phan_du_rms_us: cach dang dung, noi suy theo tung doan.
    tuyen_tinh_*: mot duong thang t_log = a * t_dut + b cho ca luot (cach cu, giu de so sanh).
    Khi DUT light-sleep (C2), dong ho cua no chay khong deu nen mot duong thang khong du."""
    n = min(len(t_dut), len(t_log))
    if n < 4:
        raise ValueError("can it nhat 4 cap canh de dong bo")
    x = np.asarray(t_dut[:n], dtype=float); y = np.asarray(t_log[:n], dtype=float)
    fit, chk = slice(0, n, 2), slice(1, n, 2)
    a, b = np.polyfit(x[fit], y[fit], 1)
    tt = y[chk] - (a * x[chk] + b)
    res = y[chk] - noi_suy_dong_ho(x[fit], y[fit], x[chk])
    return {"a": float(a), "b": float(b), "n_cap": int(n), "cach": "noi_suy_tung_doan",
            "phan_du_max_us": float(np.max(np.abs(res))), "phan_du_rms_us": float(np.sqrt(np.mean(res ** 2))),
            "tuyen_tinh_max_us": float(np.max(np.abs(tt))), "tuyen_tinh_rms_us": float(np.sqrt(np.mean(tt ** 2)))}


def ghep_canh(t_dut, t_canh):
    """Bo cac canh nhieu tren S0 luc DUT khoi dong (chan chua duoc cau hinh) truoc khi dong bo.
    Thu tung do doi k, chon k cho phan du nho nhat. Tra ve (cac canh da ghep, so canh bo o dau)."""
    n, m = len(t_dut), len(t_canh)
    if n < 4 or m <= n:
        return t_canh, 0
    x = np.asarray(t_dut, dtype=float); y = np.asarray(t_canh, dtype=float)
    x0 = x - x.mean(); sxx = np.sum(x0 ** 2)
    tot, k_tot = np.inf, 0
    for k in range(m - n + 1):
        yy = y[k:k + n] - y[k:k + n].mean()
        a = np.sum(x0 * yy) / sxx
        rms = np.sqrt(np.mean((yy - a * x0) ** 2)) if abs(a - 1) < 0.01 else np.inf
        if rms < tot:
            tot, k_tot = rms, k
    return t_canh[k_tot:k_tot + n], k_tot


# ---------------------------------------------------------------- pha va tich phan
def phase_signal(log, t0, t1):
    """Danh sach (t, ma_pha) tu t0 va tai moi canh S0/S1 trong [t0, t1]; ma = S1*2 + S0."""
    ev = [(t, PIN_S0, lv) for t, lv in log["edges"].get(PIN_S0, [])] + \
         [(t, PIN_S1, lv) for t, lv in log["edges"].get(PIN_S1, [])]
    ev.sort()
    s0 = s1 = 0
    out = []
    for t, pin, lv in ev:
        if t > t1:
            break
        if t >= t0 and not out:
            out.append((t0, s1 * 2 + s0))        # trang thai dang co luc bat dau cua so
        if pin == PIN_S0:
            s0 = lv
        else:
            s1 = lv
        if t >= t0:
            out.append((t, s1 * 2 + s0))
    if not out:
        out.append((t0, s1 * 2 + s0))
    return out


def integrate(t_us, p_w, t0, t1, breaks=()):
    """Tich phan hinh thang cua P(t) tren [t0, t1], cat tai cac moc 'breaks'.
    Tra ve (mang moc thoi gian, nang luong tung doan J). P tai moc duoc noi suy tuyen tinh."""
    tt = np.unique(np.concatenate([t_us[(t_us > t0) & (t_us < t1)], [t0, t1],
                                   [b for b in breaks if t0 < b < t1]]).astype(float))
    pp = np.interp(tt, t_us.astype(float), p_w)
    e = (pp[1:] + pp[:-1]) / 2 * np.diff(tt) * 1e-6
    return tt, e


def energy_by_phase(t_us, p_w, phases, t0, t1):
    breaks = [t for t, _ in phases]
    tt, e = integrate(t_us, p_w, t0, t1, breaks)
    pt = np.array([t for t, _ in phases], dtype=float)
    codes = np.array([c for _, c in phases])
    k = np.searchsorted(pt, tt[:-1], side="right") - 1
    seg_code = codes[np.clip(k, 0, len(codes) - 1)]
    res = {}
    for c, name in PHASES.items():
        m = seg_code == c
        res[name] = {"E_J": float(np.sum(e[m])), "T_s": float(np.sum(np.diff(tt)[m]) * 1e-6)}
    res["tong"] = {"E_J": float(np.sum(e)), "T_s": (t1 - t0) * 1e-6}
    return res


# ---------------------------------------------------------------- chi so mang
def moc_s0(gw):
    """Cac moc gio DUT ung voi canh len S0. DUT v1.1 co su kien TAO moi ban tin; v1.0 thi dung TX_START."""
    tao = [e["t_us"] for e in gw["log"] if EV[e["event"]] == "TAO"]
    return tao if tao else [e["t_us"] for e in gw["log"] if EV[e["event"]] == "TX_START"]


def network_metrics(gw):
    """Moi so dem deu theo BAN TIN 64 byte, khong theo goi UDP. Khong gom tin thi hai so bang nhau."""
    log = gw["log"]
    ev = lambda name: [e for e in log if EV[e["event"]] == name]
    tao = {e["seq"]: e["t_us"] for e in (ev("TAO") or ev("TX_START"))}      # seq -> gio tao ban tin
    n_tx = len(tao)
    # ban tin nam trong goi nao: tu sau goi truoc toi seq cua goi nay
    trong_goi, truoc = {}, -1
    for s in sorted(e["seq"] for e in ev("TX_START")):
        trong_goi[s] = [q for q in range(truoc + 1, s + 1) if q in tao]; truoc = s
    # DUT nhan duoc ACK thi Gateway chac chan da nhan goi, ke ca khi dong G bi mat tren USB
    seq_g = {r["seq"] for r in gw["rx"]}
    seq_ack = {q for e in ev("ACK_RX") for q in trong_goi.get(e["seq"], [e["seq"]])}
    n_ack = len(seq_ack)
    tre = [(e["t_us"] - tao[q]) * 1e-6 for e in ev("ACK_RX") for q in trong_goi.get(e["seq"], []) if q in tao]
    rx_unique = len(seq_g | seq_ack)
    t_rc = []
    pend = None
    for e in log:
        if EV[e["event"]] == "DISCONNECT":
            pend = e["t_us"]
        elif EV[e["event"]] == "GOT_IP" and pend is not None:
            t_rc.append((e["t_us"] - pend) * 1e-6); pend = None
    rssi = [r["rssi"] for r in gw["rx"] if r["rssi"] != 0]
    n_goi = len(trong_goi)
    return {"N_TX_CREATED": n_tx, "SO_GOI_UDP": n_goi, "ban_tin_moi_goi": n_tx / n_goi if n_goi else None,
            "SO_GOI_CO_ACK": len(ev("ACK_RX")), "tre_tb_s": float(np.mean(tre)) if tre else None,
            "tre_max_s": float(np.max(tre)) if tre else None, "ACK_RX": n_ack, "RX_UNIQUE": rx_unique,
            "dong_G_mat_do_USB": len(seq_ack - seq_g),
            "ti_le_nhan_pct": 100.0 * rx_unique / n_tx if n_tx else None,
            "ti_le_ack_pct": 100.0 * n_ack / n_tx if n_tx else None,
            "t_rc_s": t_rc, "rssi_tb_dbm": float(np.mean(rssi)) if rssi else None}


def pulse_reference(meta, t_window_s):
    """E_ref = V_tai^2 / R * D * T cho phep kiem chung tai xung."""
    v = meta["v_tai_v"]; r = meta["r_tai_ohm"]; d = meta["pulse_pct"] / 100.0
    return v * v / r * d * t_window_s
