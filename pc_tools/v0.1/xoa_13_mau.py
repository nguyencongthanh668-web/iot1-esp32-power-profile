"""Xoa 13 mau lien tiep (dong 20000 den 20012) cua sim.csv, luu thanh gap.csv."""
d = open("sim.csv").readlines()
r = d[:19999] + d[20012:]
open("gap.csv", "w").writelines(r)
print("Da xoa", len(d) - len(r), "mau")
