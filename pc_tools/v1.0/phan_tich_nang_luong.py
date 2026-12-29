"""
phan_tich_nang_luong.py v1.0 - phan tich mot luot do (thu muc data/<run_id>/)

Dau vao: logger.csv, gateway.csv, meta.json (do thu_log.py tao).
Dau ra:  summary.json va dothi.png trong cung thu muc.

Chay:  python phan_tich_nang_luong.py data/<run_id>
       python phan_tich_nang_luong.py data/<run_id> --tai-xung     (luot kiem chung tai xung)
       python phan_tich_nang_luong.py data/<run_id> --tai-xung --nen data/<run_id_nen>
       (tru dong nen do rieng luc tai tat)
"""
import argparse, json, os, sys
import numpy as np
import iot1lib as L


def analyze(folder, tai_xung=False, plot=True, nen=None):
    meta = L.read_meta(os.path.join(folder, "meta.json"))
    log = L.read_logger(os.path.join(folder, "logger.csv"))
    q = L.quality(log, meta.get("max_gap_us", 10_000))
    i_tot = L.current_a(log["raw"], meta)
    t = log["t_us"]
    out = {"run_id": meta.get("run_id"), "cau_hinh": meta.get("cau_hinh"), "chat_luong": q}

    if tai_xung:
        # Luot tai xung: khong co DUT, tinh tren toan bo ban ghi, so voi E_ref
        t0, t1 = int(t[0]), int(t[-1])
        T = (t1 - t0) * 1e-6

        def nang_luong(i):
            p = (meta.get("v0_v", 3.3) - i * meta.get("r_shunt_ohm", 0.1)) * i
            return float(np.sum(L.integrate(t, p, t0, t1)[1]))

        i_nen = 0.0
        if nen:
            m_nen = L.read_meta(os.path.join(nen, "meta.json"))
            i_nen = float(np.mean(L.current_a(L.read_logger(os.path.join(nen, "logger.csv"))["raw"], m_nen)))
        e_tho, e_ina = nang_luong(i_tot), nang_luong(i_tot - i_nen)
        e_ref = L.pulse_reference(meta, T)
        lech = abs(e_ina - e_ref) / e_ref
        out["tai_xung"] = {"E_INA_J": e_ina, "E_ref_J": e_ref, "T_s": T,
                           "sai_lech_pct": 100 * lech, "dat_5pct": lech <= 0.05}
        if nen:
            out["tai_xung"].update({"luot_nen": os.path.basename(os.path.normpath(nen)), "I_nen_mA": i_nen * 1e3,
                                    "E_INA_chua_tru_nen_J": e_tho,
                                    "sai_lech_chua_tru_nen_pct": 100 * abs(e_tho - e_ref) / e_ref})
        return out

    gw = L.read_gateway(os.path.join(folder, "gateway.csv"), meta.get("dut_run_id"))
    i_esp = i_tot - L.baseline_a(meta)
    p = L.power_w(i_tot, i_esp, meta)

    # Dong bo: canh len S0 tren logger <-> su kien TAO (v1.1) hoac TX_START (v1.0) trong log RAM cua DUT
    tx_dut = L.moc_s0(gw)
    s0_up = L.edge_times(log, L.PIN_S0, 1)
    s0_up, n_bo = L.ghep_canh(tx_dut, s0_up)
    sync = L.fit_sync(tx_dut, s0_up)
    sync["canh_nhieu_bo_dau"] = n_bo
    n_cap = sync["n_cap"]
    to_log = lambda td: float(L.noi_suy_dong_ho(tx_dut[:n_cap], s0_up[:n_cap], td))
    run_start = [e["t_us"] for e in gw["log"] if L.EV[e["event"]] == "RUN_START"]
    run_end = [e["t_us"] for e in gw["log"] if L.EV[e["event"]] == "RUN_END"]
    t0 = to_log(run_start[-1]) if run_start else float(s0_up[0])
    t1 = to_log(run_end[-1]) if run_end else float(s0_up[-1])
    if t0 < t[0] or t1 > t[-1]:
        q["ok"] = False; q["ly_do"] = "cua so do vuot ngoai du lieu logger"
        t0, t1 = max(t0, t[0]), min(t1, t[-1])

    ph = L.phase_signal(log, t0, t1)
    e_ph = L.energy_by_phase(t, p, ph, t0, t1)
    m = (t >= t0) & (t <= t1)
    T = (t1 - t0) * 1e-6
    _, e_cur = L.integrate(t, i_esp, t0, t1)
    i_avg = float(np.sum(e_cur)) / T       # tich phan I dt / T (A)
    net = L.network_metrics(gw)
    gw_edges = len(L.edge_times(log, L.PIN_GWRX, 1))
    E = e_ph["tong"]["E_J"]
    out.update({
        "dong_bo": sync, "cua_so_s": T,
        "I_tb_mA": i_avg * 1e3, "I_nen_kit_mA": L.baseline_a(meta) * 1e3,
        "E_J": E, "P_tb_mW": E / T * 1e3,
        "mJ_moi_ban_tin": 1e3 * E / net["RX_UNIQUE"] if net["RX_UNIQUE"] else None,
        "duty_giao_tiep_pct": 100 * e_ph["giao_tiep"]["T_s"] / T,
        "duty_ket_noi_pct": 100 * e_ph["ket_noi"]["T_s"] / T,
        "theo_pha": e_ph,
        "lech_tong_pha_pct": 100 * abs(sum(v["E_J"] for k, v in e_ph.items() if k != "tong") - E) / abs(E) if E else None,
        "mang": net,
        "kiem_tra_GW_RX": {"canh_GW_RX": gw_edges, "RX_UNIQUE": net["RX_UNIQUE"], "SO_GOI_CO_ACK": net["SO_GOI_CO_ACK"],
                           "khop": gw_edges == net["SO_GOI_CO_ACK"]},
    })
    if plot:
        _plot(folder, t, i_tot, log, t0)
    return out


def _plot(folder, t, i_tot, log, t0, span_s=30):
    try:
        import matplotlib; matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return
    m = (t >= t0) & (t <= t0 + span_s * 1e6)
    fig, ax = plt.subplots(figsize=(10, 4))
    ax.plot((t[m] - t0) * 1e-6, i_tot[m] * 1e3, lw=0.6, label="I (mA)")
    for pin, lab, c in [(L.PIN_S0, "S0", "tab:orange"), (L.PIN_S1, "S1", "tab:green")]:
        up = [x for x, lv in log["edges"].get(pin, []) if lv == 1 and t0 <= x <= t0 + span_s * 1e6]
        for x in up:
            ax.axvline((x - t0) * 1e-6, color=c, lw=0.5, alpha=0.6)
    ax.set_xlabel("t (s)"); ax.set_ylabel("Dong dien (mA)"); ax.set_title(f"{span_s} s dau cua so do")
    fig.tight_layout(); fig.savefig(os.path.join(folder, "dothi.png"), dpi=150); plt.close(fig)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("folder")
    ap.add_argument("--tai-xung", action="store_true")
    ap.add_argument("--nen", help="luot do nen luc tai tat, chi dung voi --tai-xung")
    a = ap.parse_args()
    if a.nen and not a.tai_xung:
        ap.error("--nen chi dung cung --tai-xung")
    res = analyze(a.folder, a.tai_xung, nen=a.nen)
    with open(os.path.join(a.folder, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, ensure_ascii=False, indent=2)
    print(json.dumps(res, ensure_ascii=False, indent=2))
    if not res["chat_luong"]["ok"]:
        print("\nCANH BAO: luot do CHUA DAT tieu chi du lieu (xem chat_luong).", file=sys.stderr)


if __name__ == "__main__":
    main()
