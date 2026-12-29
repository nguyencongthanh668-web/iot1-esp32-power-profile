"""
kiem_thu_h2.py - bai H2: sai so dong bo dong ho DUT -> logger tren log that
Khop bang cac canh S0 chan, kiem tra tren cac canh le (canh le khong tham gia khop).
Chay:  python kiem_thu_h2.py data/<run_id> [data/<run_id> ...]
"""
import os, sys
import iot1lib as L

GH = 1122                                       # yeu cau: duoi 1 chu ky mau (us)
print(f"{'luot':22s}{'so canh':>8s}{'mot duong thang':>18s}{'noi suy tung doan':>20s}")
for f in sys.argv[1:]:
    m = L.read_meta(os.path.join(f, "meta.json"))
    log = L.read_logger(os.path.join(f, "logger.csv"))
    gw = L.read_gateway(os.path.join(f, "gateway.csv"), m.get("dut_run_id"))
    x = L.moc_s0(gw); y, _ = L.ghep_canh(x, L.edge_times(log, L.PIN_S0, 1))
    r = L.fit_sync(x, y)
    d = lambda v: f"{v:9.1f} us {'dat' if v < GH else 'KHONG'}"
    print(f"{os.path.basename(os.path.normpath(f)):22s}{r['n_cap']:8d}{d(r['tuyen_tinh_max_us']):>18s}{d(r['phan_du_max_us']):>20s}")
print(f"Yeu cau: sai so lon nhat duoi {GH} us")
