"""nhac_g4.py - nhac gio bam nut EN tren U4 cho bai G4 (khong dung cong COM nao)
Chay trong cua so PowerShell THU HAI. Nhan Enter dung luc bat HW-131.
  python nhac_g4.py            15 lan, giu 10 s, nghi 25 s, lan dau o giay 45
"""
import argparse, time
try:
    import winsound
    def bip(f, ms): winsound.Beep(f, ms)
except ImportError:
    def bip(f, ms): pass

ap = argparse.ArgumentParser()
ap.add_argument("--lan", type=int, default=15); ap.add_argument("--giu", type=float, default=10)
ap.add_argument("--nghi", type=float, default=25); ap.add_argument("--dau", type=float, default=45)
ap.add_argument("--nhanh", type=float, default=1, help="chia thoi gian, chi de thu")
a = ap.parse_args()
input("Bat HW-131 va nhan Enter cung luc ... ")
t0 = time.time()
gio = lambda: (time.time() - t0) * a.nhanh


def cho(moc, chu):
    truoc = None
    while True:
        con = moc - gio()
        if con <= 0: return
        s = int(con) + 1
        if s != truoc:
            print(f"\r{chu} {s:3d} giay   ", end="", flush=True); truoc = s
            if s <= 3: bip(700, 100)
        time.sleep(0.02)


for k in range(a.lan):
    m = a.dau + k * (a.giu + a.nghi)
    cho(m, f"[{k + 1:2d}/{a.lan}] cho, sap GIU EN sau")
    print(f"\r[{k + 1:2d}/{a.lan}] >>> GIU NUT EN CUA U4 <<<            "); bip(1500, 400)
    cho(m + a.giu, f"[{k + 1:2d}/{a.lan}] DANG GIU, tha sau")
    print(f"\r[{k + 1:2d}/{a.lan}] === THA NUT RA ===                 "); bip(500, 600)
print("\nXONG 15 LAN. Khong bam nua, cho cua so kia hien 'Da luu'." if a.lan == 15 else "\nXONG.")
