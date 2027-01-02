"""do_iot1.py - chay bai test qua cong COM va TU LUU log vao C:\\iot1\\ketqua (khong phai chep tay)

  python do_iot1.py phim COM5 2 --ten phim2_truoc            U1 dang co firmware test_phan_cung
  python do_iot1.py phim COM5 2 --ten phim2_co_3k3 --lap 3   lap 3 lan
  python do_iot1.py phim COM5 34 --ten phim34_hotai          phim 3 roi phim 4
  python do_iot1.py g3 COM6                                  U4 dang co Gateway v1.0, laptop noi Wi-Fi IOT1_GW
  python do_iot1.py canh COM5                                U1 dang co Logger v1.0: xem truc tiep S0, S1, GW_RX
  python do_iot1.py gateway COM5 --ten C0_E7_G1              U4 cam laptop, U3 chay C0/C1/C2: ghi mot luot, tinh G1 va E7
  python do_iot1.py tim                                      cam U1 va U4 cung luc: cho biet cong nao la kit nao
  python do_iot1.py chup --ten C2 --buoc 7                   chi chup cua so PowerShell, luu vao Buoc 7
Can: pyserial (da cai theo requirements.txt). Phai dong cua so monitor truoc khi chay.
"""
import argparse, os, sys, threading, time
from datetime import datetime
import serial

GOC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # thu muc ketqua


def mo_cong(port, baud):
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, baud, 0.2
    s.dtr = False; s.rts = False                  # khong lam kit khoi dong lai khi mo cong
    try:
        s.open()
    except serial.SerialException as e:
        sys.exit(f"KHONG MO DUOC {port}. Dong cua so monitor (Ctrl+]) hoac xem lai so COM.\n{e}")
    return s


def ten_file(thu_muc, ten):
    d = os.path.join(GOC, thu_muc); os.makedirs(d, exist_ok=True)
    return os.path.join(d, f"{ten}_{datetime.now():%d%m_%H%M%S}.txt")


def cua_so_lenh():
    """Nho cua so dang go lenh (luc nhan Enter thi no o tren cung)."""
    try:
        import ctypes
        try: ctypes.windll.shcore.SetProcessDpiAwareness(2)
        except Exception: pass
        ctypes.windll.user32.GetForegroundWindow.restype = ctypes.c_void_p
        return ctypes.windll.user32.GetForegroundWindow()
    except Exception:
        return None


CUA_SO = cua_so_lenh()


def chup(path_txt):
    """Dua cua so go lenh len tren cung roi chup thanh .png canh file log."""
    png = os.path.splitext(path_txt)[0] + ".png"
    try:
        import ctypes
        from ctypes import wintypes
        from PIL import ImageGrab
        u = ctypes.windll.user32
        h = CUA_SO
        sys.stdout.flush()
        u.keybd_event(0x12, 0, 0, 0); u.keybd_event(0x12, 0, 2, 0)   # Windows chi cho doi cua so sau mot phim bam (Alt)
        if u.IsIconic(wintypes.HWND(h)): u.ShowWindow(wintypes.HWND(h), 9)
        u.SetForegroundWindow(wintypes.HWND(h)); time.sleep(1.0)
        if u.GetForegroundWindow() != h:
            print("CUA SO POWERSHELL KHONG LEN TREN CUNG. Hay chup tay bang Win+Shift+S."); return
        r = wintypes.RECT()
        if ctypes.windll.dwmapi.DwmGetWindowAttribute(wintypes.HWND(h), 9, ctypes.byref(r), ctypes.sizeof(r)) != 0:
            ctypes.windll.user32.GetWindowRect(wintypes.HWND(h), ctypes.byref(r))
        ImageGrab.grab(bbox=(r.left, r.top, r.right, r.bottom), all_screens=True).save(png)
        print("Da chup:", png)
    except Exception as e:
        print(f"KHONG TU CHUP DUOC ({e}). Hay chup tay bang Win+Shift+S.")


class Dong:
    """Tach du lieu cong COM thanh tung dong."""
    def __init__(self, s): self.s, self.buf = s, b""

    def doc(self):
        self.buf += self.s.read(max(1, self.s.in_waiting))
        *ds, self.buf = self.buf.split(b"\n")
        return [d.decode("utf-8", "replace").rstrip("\r") for d in ds]


def cho(d, dieu_kien, giay, ghi=None):
    het = time.time() + giay
    while time.time() < het:
        thay = None
        for ln in d.doc():
            if ghi: ghi(ln)
            if thay is None and dieu_kien(ln): thay = ln
        if thay is not None: return thay
    return None


def phim(a):
    s = mo_cong(a.port, 115200); d = Dong(s)
    path = ten_file("Buoc 3", a.ten)
    ok = True
    with open(path, "w", encoding="utf-8") as f:
        def ghi(ln):
            f.write(ln + "\n"); f.flush(); print(ln)
        f.write(f"# {a.ten}, U1, test_phan_cung, {datetime.now():%d/%m/%Y %H:%M}. {a.ghi_chu}\n")
        cho(d, lambda x: "#MENU" in x, 3)         # bo qua phan khoi dong neu kit vua reset
        for lan in range(a.lap):
            for k in a.phim:
                print(f"\n--- Phim {k}, lan {lan + 1}/{a.lap}. Khong cham vao mach ---")
                s.write(k.encode()); s.flush()
                if not cho(d, lambda x: x.startswith(f"#BAT_DAU {k}"), 5, ghi):
                    ok = False; print("Kit khong tra loi. U1 co dang chay test_phan_cung khong? Nhan EN roi thu lai."); break
                if not cho(d, lambda x: x.startswith(f"#XONG {k}"), 180, ghi):
                    ok = False; print("Qua 3 phut chua xong. Rut cam lai USB roi thu lai."); break
            if not ok: break
    s.close()
    print(f"\n{'XONG' if ok else 'CHUA XONG'}. Da luu: {path}")
    chup(path)


def g3(a):
    pc = os.path.join(os.path.dirname(GOC), "pc_tools", "v1.0")
    sys.path.insert(0, pc)
    import bai_test_pc as B
    s = mo_cong(a.port, 921600); d = Dong(s)
    path = ten_file("Buoc 6", "G3_gstat")
    with open(path, "w", encoding="utf-8") as f:
        def ghi(ln):
            f.write(ln + "\n"); f.flush()
            if ln.startswith(("#", "G,")): print("[U4]", ln)
        input("Noi Wi-Fi laptop vao IOT1_GW (mat khau iot1nhom5), xong nhan Enter... ")
        d.doc()
        print("Cho dong #GSTAT dau tien (toi da 1 phut)...")
        la = lambda x: x.startswith("#GSTAT")
        g1 = cho(d, la, 75, ghi)
        if not g1:
            s.close(); sys.exit("Khong thay #GSTAT. Xem lai: dung cong cua U4 chua, U4 co Gateway v1.0 chua?")
        f.write("# gui 5 goi thu\n")
        dat = B.goi_loi()
        print("Cho dong #GSTAT tiep theo (toi da 1 phut)...")
        g2 = cho(d, la, 75, ghi)
        so = lambda g: {k: int(v) for k, v in (p.split("=") for p in g.split(",")[1:])}
        if g2:
            x, y = so(g1), so(g2)
            tang = y["rx_bad"] - x["rx_bad"]
            kq = dat and y["rx_unique"] == 2 and y["rx_dup"] == 1 and tang == 2
            ghi(f"#KETQUA_G3 ack_5_goi={'DAT' if dat else 'KHONG DAT'} rx_unique={y['rx_unique']} rx_dup={y['rx_dup']} "
                f"rx_bad_tang={tang} -> {'DAT' if kq else 'KHONG DAT'}")
        else:
            print("Khong thay #GSTAT thu hai.")
    s.close(); print("Da luu:", path); chup(path)


def canh(a):
    """Xem truc tiep canh S0, S1, GW_RX ma Logger v1.0 bat duoc (de do day, khong phai luot do)."""
    ten = {"32": "S0 (chan 32)", "33": "S1 (chan 33)", "19": "GW_RX (chan 19)"}
    dem = {k: 0 for k in ten}; mau = 0
    s = mo_cong(a.port, 921600); d = Dong(s)
    cho(d, lambda x: x.startswith("#BOOT"), 3)
    s.write(b"\nPING\n"); s.flush()
    if not cho(d, lambda x: x.startswith("#PONG"), 3):
        s.close(); sys.exit("U1 khong tra loi #PONG. Dung kit U1 chua? Nhan EN roi thu lai.")
    s.write(b"START 1\n"); s.flush()
    print(f"Dang nghe {a.giay} giay. Binh thuong moi giay co 1 xung S0, sau 10 giay thi S1 len 1...")
    path = ten_file("Buoc 8", "xem_canh"); t0 = None; het = time.time() + a.giay
    with open(path, "w", encoding="utf-8") as f:
        while time.time() < het:
            for ln in d.doc():
                q = ln.split(",")
                try:
                    if q[0] == "S" and len(q) == 4:
                        mau += 1; t0 = t0 or int(q[2])
                    elif q[0] == "E" and len(q) == 4:
                        dem[q[1]] = dem.get(q[1], 0) + 1; f.write(ln + "\n")
                        t = (int(q[3]) - t0) / 1e6 if t0 else 0.0
                        print(f"  {t:7.3f} s  {ten.get(q[1], q[1])} -> {q[2]}")
                except ValueError:
                    pass
        s.write(b"STOP\n"); s.flush(); time.sleep(0.5); s.close()
        kq = f"#TONG mau={mau} canh_S0={dem['32']} canh_S1={dem['33']} canh_GW_RX={dem['19']}"
        f.write(kq + "\n"); print(kq)
    print("Da luu:", path); chup(path)


def tim(a):
    """Cam U1 va U4: gui PING tung cong, cong nao tra #PONG la U1."""
    if a.ports: ds = a.ports
    else:
        from serial.tools import list_ports
        ds = [x.device for x in list_ports.comports() if "CP210" in (x.description or "")]
    print("Cac cong thay duoc:", ", ".join(ds) or "khong co")
    u1, khac = None, []
    for c in ds:
        s = mo_cong(c, 921600); d = Dong(s)
        cho(d, lambda x: x.startswith("#BOOT"), 2)
        s.write(b"\nPING\n"); s.flush()
        ok = cho(d, lambda x: x.startswith("#PONG"), 2); s.close()
        if ok: u1 = c
        else: khac.append(c)
    print(f"U1 (Logger)  = {u1 or 'KHONG THAY, kiem tra cap va nhan EN tren U1'}")
    print(f"U4 (Gateway) = {khac[0] if len(khac) == 1 else 'chua ro: ' + (', '.join(khac) or 'khong co cong thu hai')}")
    if u1 and len(khac) == 1:
        print(f"\nDung cho thu_log.py:  --logger {u1} --gateway {khac[0]}")


def gateway(a):
    """Ghi U4 trong mot luot DUT (khong can U1), tu dung khi DUT gui xong log, roi tinh G1 va E7."""
    pc = os.path.join(os.path.dirname(GOC), "pc_tools", "v1.0")
    sys.path.insert(0, pc)
    import bai_test_pc as B, iot1lib as L
    s = mo_cong(a.port, 921600); d = Dong(s)
    path = os.path.splitext(ten_file("Buoc 10", a.ten))[0] + "_gateway.csv"
    print("DA MO U4. Bay gio nhan nut EN tren U3 mot lan.")
    n = 0; t_goi = time.time(); het = time.time() + a.phut * 60; xong = False; nhac = False
    try:
        with open(path, "w", encoding="utf-8") as f:
            while time.time() < het:
                for ln in d.doc():
                    f.write(ln + "\n")
                    if ln.startswith("G,"):
                        n += 1; t_goi = time.time()
                        if n == 1: print("Da nhan tin dau tien tu U3. De yen, khong cham vao mach.")
                        elif n % 60 == 0: print(f"  da nhan {n} tin")
                    elif ln.startswith("#"):
                        print("[U4]", ln)
                        xong = xong or ln.startswith("#LOG_END")
                f.flush()
                if xong: break
                if n == 0 and not nhac and time.time() - t_goi > 60:
                    nhac = True; print("CHUA CO TIN NAO sau 60 giay. U3 co dien chua? Anten U3, U4 da gan chua?")
    except KeyboardInterrupt:
        print("Dung theo yeu cau.")
    s.close(); print("Da luu:", path)
    if not xong: print("CHUA THAY #LOG_END: luot chua tron ven.")
    gw = L.read_gateway(path)
    if not gw["log"]:
        print("Khong co log cua U3, chua tinh duoc."); chup(path); return
    m = L.network_metrics(gw)
    print(f"\nG1: U3 gui {m['N_TX_CREATED']}, U4 nhan {m['RX_UNIQUE']} -> {m['ti_le_nhan_pct']:.2f} % | ACK {m['ti_le_ack_pct']:.2f} % | RSSI {m['rssi_tb_dbm']:.1f} dBm")
    print("Mat mang roi noi lai:", len(m["t_rc_s"]), "lan", [round(x, 2) for x in m["t_rc_s"]])
    print("E7:")
    try: B.lich_gui(path)
    except SystemExit as e: print(e)
    chup(path)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="lenh", required=True)
    p = sp.add_parser("phim"); p.add_argument("port"); p.add_argument("phim"); p.add_argument("--ten", required=True)
    p.add_argument("--lap", type=int, default=1); p.add_argument("--ghi-chu", default=""); p.set_defaults(ham=phim)
    p = sp.add_parser("g3"); p.add_argument("port"); p.set_defaults(ham=g3)
    p = sp.add_parser("canh"); p.add_argument("port"); p.add_argument("--giay", type=int, default=45); p.set_defaults(ham=canh)
    p = sp.add_parser("gateway"); p.add_argument("port"); p.add_argument("--ten", required=True)
    p.add_argument("--phut", type=float, default=36); p.set_defaults(ham=gateway)
    p = sp.add_parser("tim"); p.add_argument("ports", nargs="*"); p.set_defaults(ham=tim)
    p = sp.add_parser("chup"); p.add_argument("--ten", required=True); p.add_argument("--buoc", default="7")
    p.set_defaults(ham=lambda a: chup(ten_file(f"Buoc {a.buoc}", a.ten)))
    a = ap.parse_args(); a.ham(a)
