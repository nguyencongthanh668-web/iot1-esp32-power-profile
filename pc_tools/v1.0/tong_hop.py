"""
tong_hop.py v1.0 - gom summary.json cua nhieu luot thanh bang so sanh C0/C1/C2 (tuan 16)
Chay:  python tong_hop.py data/*/summary.json --out ket_qua.csv
In trung binh va do lech chuan mau theo cau hinh; bo qua luot co chat_luong.ok = false.
"""
import argparse, csv, json, statistics as st

COLS = ["I_tb_mA", "E_J", "mJ_moi_ban_tin", "duty_giao_tiep_pct"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+"); ap.add_argument("--out", default="ket_qua.csv")
    a = ap.parse_args()
    rows, groups = [], {}
    for p in a.files:
        with open(p, encoding="utf-8") as f: s = json.load(f)
        ok = s["chat_luong"]["ok"]
        r = {"run_id": s["run_id"], "cau_hinh": s["cau_hinh"], "dat": ok, **{c: s.get(c) for c in COLS},
             "ti_le_nhan_pct": s["mang"]["ti_le_nhan_pct"], "t_rc_tb_s": (st.mean(s["mang"]["t_rc_s"]) if s["mang"]["t_rc_s"] else None)}
        rows.append(r)
        if ok: groups.setdefault(s["cau_hinh"], []).append(r)
    with open(a.out, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)
    for g, rs in sorted(groups.items()):
        line = f"{g} (n = {len(rs)}): "
        for c in COLS:
            v = [r[c] for r in rs if r[c] is not None]
            if v: line += f"{c} = {st.mean(v):.3f}" + (f" ± {st.stdev(v):.3f}" if len(v) > 1 else "") + "; "
        print(line)
    print("Da ghi", a.out)


if __name__ == "__main__":
    main()
