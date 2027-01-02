"""g4.py - lenh ngan cho bai G4 (C0, firmware v1.2)

  python g4.py 1 chay 3.233   CUA SO A: tu tim cong COM, ghi luot 1 (toi da 15 phut)
  python g4.py 1 nhac         CUA SO B: nhac gio bam nut EN tren U4
Luot 2: thay 1 bang 2. O luot 2, cac lan 4, 8, 12 chi giu 7 giay.
"""
import sys, time


def nhac(luot, nhanh=1.0):
    try:
        import winsound
        bip = winsound.Beep
    except ImportError:
        bip = lambda f, ms: None
    giu = [7 if luot == 2 and k in (4, 8, 12) else 10 for k in range(1, 16)]
    input("CAM USB CUA U3 VAO LAPTOP va nhan Enter CUNG LUC ... ")
    t0 = time.time()

    def cho(moc, chu):
        truoc = None
        while (con := moc - (time.time() - t0) * nhanh) > 0:
            s = int(con) + 1
            if s != truoc:
                print(f"\r{chu} {s:3d} giay   ", end="", flush=True); truoc = s
                if s <= 3: bip(700, 100)
            time.sleep(0.02)

    for k, g in enumerate(giu, 1):
        m = 45 + (k - 1) * 35                     # cung lich voi nhac_g4.py
        cho(m, f"[{k:2d}/15] cho, sap GIU EN cua U4 ({g} s) sau")
        print(f"\r[{k:2d}/15] >>> GIU NUT EN CUA U4, {g} GIAY <<<              "); bip(1500, 400)
        cho(m + g, f"[{k:2d}/15] DANG GIU, tha sau")
        print(f"\r[{k:2d}/15] === THA NUT RA ===                           "); bip(500, 600)
    print("\nXONG 15 LAN. Khong bam nua, cho cua so A hien 'Da luu' roi RUT USB cua U3.")


def chay(luot, v0):
    import h4
    u1, u4 = h4.cong(True)
    print("\n>>> HW-131 TAT, JP1 DA RUT, USB cua U3 DANG RUT. Doi hien 'Dang ghi ...' roi CAM U3 vao laptop va nhan Enter o cua so B cung luc.\n")
    d = h4.thu(["--logger", u1, "--gateway", u4, "--cau-hinh", "C0", "--v0", str(v0), "--phut", "15",
                "--ghi-chu", f"G4 C0 v1.2 luot {luot}"], "_C0")
    print(f"\nXONG LUOT {luot}: {d}. RUT USB cua U3 roi nhan Claude 'xem log'.")


a = sys.argv[1:]
if len(a) >= 2 and a[0] in "12" and a[1] == "nhac": nhac(int(a[0]), float(a[2]) if len(a) > 2 else 1.0)
elif len(a) == 3 and a[0] in "12" and a[1] == "chay" and 3.1 <= float(a[2].replace(",", ".")) <= 3.5: chay(int(a[0]), float(a[2].replace(",", ".")))
else: print(__doc__)
