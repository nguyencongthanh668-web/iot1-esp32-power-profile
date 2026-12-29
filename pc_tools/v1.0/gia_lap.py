"""
gia_lap.py v1.0 - tao mot luot do gia lap co dap an biet truoc (de kiem thu phan tich)

Mo phong: dong nen I_idle, moi chu ky gui co xung giao tiep I_tx trong t_tx;
dong ho DUT lech logger (a, b); logger lay mau 1,1 ms co jitter; Gateway nhan va ACK.
Chay:  python gia_lap.py data/sim_c2 --phut 2 --i-idle-ma 2.3
"""
import argparse, json, os
import numpy as np

LSB_V = 2.5e-6


def make(folder, minutes=2.0, period_s=5.0, i_idle=2.3e-3, i_tx=120e-3, t_tx=0.03, i_nen=1.5e-3,
         r=0.1, v0=3.3, gom=1, a=1.0000500, b=-2_000_000.0, dt_us=1100, jitter_us=30, drop_every=0, run_id=12345, seed=1):
    rng = np.random.default_rng(seed)
    os.makedirs(folder, exist_ok=True)
    T_us = int(minutes * 60e6)
    t_start_log = 3_000_000                              # logger bat dau truoc DUT 3 s
    run_start_log = t_start_log + 2_000_000
    n_tx = int(minutes * 60 // period_s)
    tx_start_log = [run_start_log + int((k + 0.5) * period_s * 1e6) for k in range(n_tx)]
    run_end_log = run_start_log + T_us
    # gom > 1: chi ban tin cuoi moi nhom (va ban tin cuoi luot) moi gui; cac ban tin khac chi nhay S0 200 us
    gui = [(k + 1) % gom == 0 or k == n_tx - 1 for k in range(n_tx)]
    # S0 cao trong t_tx sau moi lan gui
    s0 = [(t, 1) for t in tx_start_log] + [(t + (int(t_tx * 1e6) if g else 200), 0) for t, g in zip(tx_start_log, gui)]
    t_log_end = run_end_log + 2_000_000
    ts = np.arange(t_start_log, t_log_end, dt_us).astype(np.int64)
    ts = ts + rng.integers(-jitter_us, jitter_us + 1, len(ts))
    ts.sort()

    def i_true(t):
        i = np.full(len(t), i_idle + i_nen)
        for t_s in [x for x, g in zip(tx_start_log, gui) if g]:
            i[(t >= t_s) & (t < t_s + t_tx * 1e6)] = i_tx + i_nen
        return i

    raw = np.round(i_true(ts) * r / LSB_V).astype(int)
    with open(os.path.join(folder, "logger.csv"), "w") as f:
        f.write(f"#HDR,logger_v1.0,run_id={run_id},cfg=0x4125,r_shunt=0.100,pulse_pct=0\n")
        events = [("E", 32, lv, t) for t, lv in s0] + [("E", 19, 1, t + 3000) for t, g in zip(tx_start_log, gui) if g] + \
                 [("E", 19, 0, t + 3050) for t, g in zip(tx_start_log, gui) if g]
        k_e = 0
        events.sort(key=lambda x: x[3])
        idx = 0
        for k, (t, rv) in enumerate(zip(ts, raw)):
            while k_e < len(events) and events[k_e][3] <= t:
                e = events[k_e]; f.write(f"E,{e[1]},{e[2]},{e[3]}\n"); k_e += 1
            if drop_every and k % drop_every == drop_every - 1:
                idx += 1; continue                       # mo phong mat mau
            f.write(f"S,{idx},{t},{rv}\n"); idx += 1
        f.write(f"#END,run_id={run_id},samples={idx},drop=0\n")

    to_dut = lambda tl: int((tl - b) / a)
    with open(os.path.join(folder, "gateway.csv"), "w") as f:
        f.write("#GW_HDR,gateway_v1.0,ssid=IOT1_GW,channel=6,beacon_tu=100,dtim=1,port=5005\n")
        cho = []
        for k, t in enumerate(tx_start_log):
            cho.append(k)
            if gui[k]:
                for q in cho: f.write(f"G,{t + 3000},{run_id},{q},-45,0\n")
                cho = []
        log = [(to_dut(run_start_log - 1_000_000), 0, 2), (to_dut(run_start_log - 500_000), 0, 3),
               (to_dut(run_start_log), 0, 1)]
        for k, t in enumerate(tx_start_log):
            if gom > 1: log.append((to_dut(t), k, 11))
            if gui[k]: log += [(to_dut(t), k, 5), (to_dut(t) + 8000, k, 6), (to_dut(t) + int(t_tx * 1e6), k, 9)]
        log.append((to_dut(run_end_log), n_tx, 10))
        for tl, seq, ev in log:
            f.write(f"L,{run_id},{tl},{seq},{ev}\n")
        f.write(f"#LOG_END,{run_id},chunks=1\n")

    meta = {"run_id": run_id, "cau_hinh": "gia_lap", "r_shunt_ohm": r, "r_day_ohm": 0.0, "v0_v": v0,
            "cal_k": 1.0, "cal_i0_a": 0.0, "i_nen_en_gnd_a": i_nen, "i_en_a": 0.0, "max_gap_us": 10000,
            "gia_lap": True}
    with open(os.path.join(folder, "meta.json"), "w") as f:
        json.dump(meta, f, indent=2)
    # dap an (bo qua sut ap tren shunt de don gian: r_day = 0, V_DUT = V0 - I_tot * r)
    T = T_us * 1e-6
    i_avg_esp = i_idle + (i_tx - i_idle) * sum(gui) * t_tx / T
    return {"T_s": T, "n_tx": n_tx, "n_goi": sum(gui), "I_tb_esp_A": i_avg_esp, "a": a, "b": b}


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("folder"); ap.add_argument("--phut", type=float, default=2.0)
    ap.add_argument("--i-idle-ma", type=float, default=2.3)
    x = ap.parse_args()
    print(make(x.folder, x.phut, i_idle=x.i_idle_ma * 1e-3))
