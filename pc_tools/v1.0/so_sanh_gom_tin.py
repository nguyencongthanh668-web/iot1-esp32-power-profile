"""
so_sanh_gom_tin.py - dat cac luot KHONG gom tin va CO gom tin canh nhau (T1..T4)

Chay:  python so_sanh_gom_tin.py T1=data/<run_id> T2=data/<run_id> T4=data/<run_id> T3=data/<run_id>
Luot dau tien la moc de tinh phan tiet kiem. Thieu luot nao cung duoc. Ghi them so_sanh_gom_tin.csv
Nang luong chia cho so BAN TIN 64 byte nhan duoc, khong chia cho so goi UDP.
"""
import csv, sys
from phan_tich_nang_luong import analyze
from phan_ra import phan_ra
import iot1lib as L


def dong(ten, folder, moc=None):
    s = analyze(folder, plot=False); m = s["mang"]; r = phan_ra(folder)
    gw = L.read_gateway(folder + "/gateway.csv", None)
    mj = s["mJ_moi_ban_tin"]
    return {"luot": ten, "gom": round(m["ban_tin_moi_goi"], 2), "dtim": gw["hdr"].get("dtim"), "I_tb_mA": round(s["I_tb_mA"], 3),
            "E_30phut_J": round(s["E_J"], 2), "mJ_moi_ban_tin": round(mj, 1),
            "tiet_kiem_pct": None if moc is None else round(100 * (1 - mj / moc), 1),
            "so_goi": m["SO_GOI_UDP"], "ban_tin_nhan": f'{m["RX_UNIQUE"]}/{m["N_TX_CREATED"]}',
            "tre_tb_s": round(m["tre_tb_s"], 3), "tre_max_s": round(m["tre_max_s"], 3),
            "beacon_J": round(r["nghe_beacon"]["E_J"], 2), "cum_gui_J": round(r["cum_gui"]["E_J"], 2), "ngu_J": round(r["ngu"]["E_J"], 2),
            "dong_bo_us": round(s["dong_bo"]["phan_du_max_us"], 1), "mau_mat": max(s["chat_luong"]["thieu_mau"], s["chat_luong"]["mat_theo_dt"])}


if __name__ == "__main__":
    if len(sys.argv) < 2 or any("=" not in x for x in sys.argv[1:]):
        sys.exit(__doc__)
    bang, moc = [], None
    for x in sys.argv[1:]:
        ten, f = x.split("=", 1)
        d = dong(ten, f.rstrip("/\\"), moc); moc = moc or d["mJ_moi_ban_tin"]; bang.append(d)
    for k in bang[0]:
        print(f"{k:16s}" + "".join(f"{str(d[k]) if d[k] is not None else '-':>14s}" for d in bang))
    with open("so_sanh_gom_tin.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(bang[0])); w.writeheader(); w.writerows(bang)
