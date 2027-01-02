"""
phan_ra.py - tach nang luong mot luot C2 thanh ba phan: thuc nghe beacon, cum gui tin, luc ngu

Cach lam: dong cua DUT (da tru nen) vuot --nguong thi coi la dang thuc. Hai doan thuc cach nhau
duoi 6 ms thi gop lam mot. Doan thuc nao trum len mot lan gui (TX_START) la "cum gui", con lai la
"nghe beacon". Phan duoi nguong la "ngu".

Chay:  python phan_ra.py data/<run_id>              (C2: nguong 8 mA)
       python phan_ra.py data/<run_id> --nguong 45  (C1: nen CPU khoang 23 mA nen phai nang nguong)
"""
import argparse, json, os
import numpy as np
import iot1lib as L


def phan_ra(folder, nguong_ma=8.0, gop_us=6000):
    meta = L.read_meta(os.path.join(folder, "meta.json"))
    log = L.read_logger(os.path.join(folder, "logger.csv"))
    gw = L.read_gateway(os.path.join(folder, "gateway.csv"), meta.get("dut_run_id"))
    _, u = np.unique(log["idx"], return_index=True)             # bo dong lap do USB
    t, raw = log["t_us"][u], log["raw"][u]
    tot = L.current_a(raw, meta); i = tot - L.baseline_a(meta); p = L.power_w(tot, i, meta)
    x = L.moc_s0(gw); y, _ = L.ghep_canh(x, L.edge_times(log, L.PIN_S0, 1))
    sang = lambda q: L.noi_suy_dong_ho(x, y, q)
    lay = lambda ten: [e["t_us"] for e in gw["log"] if L.EV[e["event"]] == ten]
    t0, t1 = float(sang(lay("RUN_START")[-1])), float(sang(lay("RUN_END")[-1]))
    tx = np.sort(np.asarray(sang(lay("TX_START")), dtype=float))
    m = (t >= t0) & (t <= t1); t, i, p = t[m].astype(float), i[m], p[m]
    dt = np.diff(t, append=t[-1] + np.median(np.diff(t)))
    e = p * dt * 1e-6
    b = np.flatnonzero(np.diff(np.r_[0, (i * 1e3 > nguong_ma).astype(int), 0]))
    if len(b) == 0:
        raise ValueError("khong co doan thuc nao vuot nguong")
    dau, cuoi = [b[0]], []
    for k in range(2, len(b), 2):
        if t[b[k]] - t[b[k - 1] - 1] > gop_us:
            cuoi.append(b[k - 1]); dau.append(b[k])
    cuoi.append(b[-1])
    thuc = np.zeros(len(t), int)                                # 0 ngu, 1 beacon, 2 cum gui
    dem = {1: 0, 2: 0}; rong = {1: [], 2: []}; nl = {1: [], 2: []}
    for a, c in zip(dau, cuoi):
        k = np.searchsorted(tx, t[a] - 20e3)
        loai = 2 if k < len(tx) and tx[k] <= t[c - 1] + 5e3 else 1
        thuc[a:c] = loai; dem[loai] += 1
        rong[loai].append(dt[a:c].sum() * 1e-3); nl[loai].append(e[a:c].sum() * 1e3)
    E, T = e.sum(), dt.sum() * 1e-6
    r = {"run_id": meta.get("run_id"), "nguong_mA": nguong_ma, "E_J": float(E), "T_s": float(T)}
    for ma, ten in ((1, "nghe_beacon"), (2, "cum_gui"), (0, "ngu")):
        w = thuc == ma
        r[ten] = {"E_J": float(e[w].sum()), "ti_le_pct": float(100 * e[w].sum() / E), "T_s": float(dt[w].sum() * 1e-6),
                  "I_tb_mA": float(1e3 * np.sum(i[w] * dt[w]) / dt[w].sum()) if w.any() else None}
        if ma and dem[ma]:
            r[ten].update({"so_lan": dem[ma], "rong_trung_vi_ms": float(np.median(rong[ma])), "mJ_trung_vi_moi_lan": float(np.median(nl[ma]))})
    r["so_lan_thuc_moi_giay"] = (dem[1] + dem[2]) / T
    return r


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("folder"); ap.add_argument("--nguong", type=float, default=8.0, help="mA")
    a = ap.parse_args()
    r = phan_ra(a.folder, a.nguong)
    with open(os.path.join(a.folder, "phan_ra.json"), "w", encoding="utf-8") as f:
        json.dump(r, f, ensure_ascii=False, indent=2)
    print(json.dumps(r, ensure_ascii=False, indent=2))
