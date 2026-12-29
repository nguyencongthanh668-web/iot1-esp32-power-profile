"""Kiem thu pc_tools v1.0 bang du lieu gia lap co dap an. Chay: python tests/test_phan_tich.py -v"""
import json, os, sys, tempfile, unittest
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import iot1lib as L
import gia_lap
from phan_tich_nang_luong import analyze


class TestTichPhan(unittest.TestCase):
    def test_hang_so(self):
        t = np.arange(0, 1_000_001, 1000, dtype=np.int64)        # 1 s
        _, e = L.integrate(t, np.full(len(t), 0.5), 0, 1_000_000)
        self.assertAlmostEqual(np.sum(e), 0.5, places=9)

    def test_vi_du_tuan7(self):
        # Tuan 7, muc 7.2: U = 5 V; t = 0, 5, 13 ms; I = 100, 200, 100 mA -> E = 9,75 mJ
        t = np.array([0, 5000, 13000]); p = 5 * np.array([0.1, 0.2, 0.1])
        _, e = L.integrate(t, p, 0, 13000)
        self.assertAlmostEqual(np.sum(e) * 1e3, 9.75, places=6)

    def test_tong_pha_bang_tong(self):
        t = np.arange(0, 2_000_001, 1100, dtype=np.int64)
        p = 0.01 + 0.3 * (np.sin(t / 1e5) > 0.9)
        ph = [(0, 0), (333_333, 1), (777_777, 0), (1_500_001, 2)]
        r = L.energy_by_phase(t, p, ph, 0, 2_000_000)
        s = sum(v["E_J"] for k, v in r.items() if k != "tong")
        self.assertAlmostEqual(s, r["tong"]["E_J"], places=12)


class TestDongBo(unittest.TestCase):
    def test_tim_lai_a_b(self):
        td = np.arange(0, 1800e6, 5e6)
        tl = 1.0001 * td + 12345
        r = L.fit_sync(td, tl)
        self.assertAlmostEqual(r["a"], 1.0001, places=7)
        self.assertLess(r["phan_du_max_us"], 1.0)


    def test_dong_ho_chay_khong_deu(self):
        """H2: dong ho DUT troi khong deu nhu khi light-sleep. Mot duong thang lech qua 1 chu ky mau."""
        td = np.arange(0, 1800e6, 5e6)
        tl = 0.9993 * td + 12345 + 8000 * np.sin(2 * np.pi * td / 900e6)
        r = L.fit_sync(td, tl)
        self.assertGreater(r["tuyen_tinh_max_us"], 1122)
        self.assertLess(r["phan_du_max_us"], 1122)
        ngoai = L.noi_suy_dong_ho(td, 1.0001 * td + 12345, [-5e6, td[-1] + 5e6])
        self.assertAlmostEqual(ngoai[0], 1.0001 * -5e6 + 12345, delta=1)
        self.assertAlmostEqual(ngoai[1], 1.0001 * (td[-1] + 5e6) + 12345, delta=1)


class TestLuotGiaLap(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp()

    def test_nang_luong_va_chi_so(self):
        ans = gia_lap.make(self.d, minutes=2)
        res = analyze(self.d, plot=False)
        self.assertTrue(res["chat_luong"]["ok"])
        self.assertEqual(res["mang"]["N_TX_CREATED"], ans["n_tx"])
        self.assertEqual(res["mang"]["RX_UNIQUE"], ans["n_tx"])
        rel = abs(res["I_tb_mA"] / 1e3 - ans["I_tb_esp_A"]) / ans["I_tb_esp_A"]
        self.assertLess(rel, 0.01, f"dong trung binh lech {rel:.3%}")
        self.assertAlmostEqual(res["dong_bo"]["a"], ans["a"], places=6)

    def test_xung_nhieu_luc_khoi_dong(self):
        """Nhieu tren S0, S1 luc nhan EN khong duoc lam lech cua so do."""
        gia_lap.make(self.d, minutes=2)
        goc = analyze(self.d, plot=False)
        p = os.path.join(self.d, "logger.csv")
        with open(p) as f: dong = f.read().split("\n")
        nhieu = [f"E,{pin},{lv},{3_100_000 + i * 7000 + lv0 * 900}" for i in range(12)
                 for pin in (32, 33) for lv0, lv in ((0, 1), (1, 0))]
        with open(p, "w") as f: f.write("\n".join(dong[:1] + nhieu + dong[1:]))
        res = analyze(self.d, plot=False)
        self.assertEqual(res["dong_bo"]["canh_nhieu_bo_dau"], 12)
        self.assertLess(res["dong_bo"]["phan_du_max_us"], 100)
        self.assertAlmostEqual(res["E_J"], goc["E_J"], places=9)

    def test_tru_nen_tai_xung(self):
        """Dong du luc tai tat lam lech tai xung 1 %; tru nen do rieng thi het lech."""
        def ghi(ten, i_on):
            d = os.path.join(self.d, ten); os.makedirs(d)
            t = np.arange(0, 20_000_000, 1000)
            i = np.where(t % 100_000 < 1000, i_on, 0.0) + 1e-3          # D = 1 %, nen 1 mA
            raw = np.round(i * 0.1 / 2.5e-6).astype(int)
            with open(os.path.join(d, "logger.csv"), "w") as f:
                f.write("#HDR,logger_v1.0,run_id=1,cfg=0x4125,r_shunt=0.100,pulse_pct=1\n")
                f.write("".join(f"S,{k},{x},{y}\n" for k, (x, y) in enumerate(zip(t, raw))))
                f.write(f"#END,run_id=1,samples={len(t)},drop=0\n")
            with open(os.path.join(d, "meta.json"), "w") as f:
                json.dump({"run_id": ten, "v0_v": 3.3, "r_shunt_ohm": 0.1, "ina_cfg": "0x4125",
                           "pulse_pct": 1, "v_tai_v": 3.29, "r_tai_ohm": 32.9}, f)
            return d
        xung, nen = ghi("xung", 0.1), ghi("nen", 0.0)
        self.assertGreater(analyze(xung, tai_xung=True)["tai_xung"]["sai_lech_pct"], 50)
        kq = analyze(xung, tai_xung=True, nen=nen)["tai_xung"]
        self.assertAlmostEqual(kq["I_nen_mA"], 1.0, places=6)
        self.assertLess(kq["sai_lech_pct"], 0.5)

    def test_mat_dong_G(self):
        """Mat dong G tren USB nhung DUT co ACK thi van tinh la da nhan."""
        ans = gia_lap.make(self.d, minutes=2)
        p = os.path.join(self.d, "gateway.csv")
        with open(p) as f: tat_ca = f.read().split("\n")
        dong = [x for x in tat_ca if not x.startswith(("G,",)) or x.split(",")[3] not in ("5", "6")]
        with open(p, "w") as f: f.write("\n".join(dong))
        res = analyze(self.d, plot=False)
        self.assertEqual(res["mang"]["RX_UNIQUE"], ans["n_tx"])
        self.assertEqual(res["mang"]["dong_G_mat_do_USB"], 2)
        self.assertTrue(res["kiem_tra_GW_RX"]["khop"])

    def test_phat_hien_mat_mau(self):
        gia_lap.make(self.d, minutes=0.5, drop_every=5000)
        res = analyze(self.d, plot=False)
        self.assertFalse(res["chat_luong"]["ok"])
        self.assertGreater(res["chat_luong"]["thieu_mau"], 0)

    def test_gom_tin(self):
        """Gom 6 ban tin mot goi: dem theo ban tin, chia nang luong theo ban tin, tre trung binh dung."""
        d = gia_lap.make(self.d, minutes=5, gom=6)                 # 60 ban tin, 10 goi
        r = analyze(self.d, plot=False); m = r["mang"]
        self.assertEqual((m["N_TX_CREATED"], m["RX_UNIQUE"], m["ACK_RX"]), (60, 60, 60))
        self.assertEqual((m["SO_GOI_UDP"], m["SO_GOI_CO_ACK"], m["ban_tin_moi_goi"]), (10, 10, 6))
        self.assertTrue(r["kiem_tra_GW_RX"]["khop"])
        self.assertAlmostEqual(r["mJ_moi_ban_tin"], r["E_J"] * 1000 / 60, places=9)
        self.assertAlmostEqual(r["I_tb_mA"], d["I_tb_esp_A"] * 1000, delta=0.02 * d["I_tb_esp_A"] * 1000)
        self.assertAlmostEqual(m["tre_max_s"], 25.008, delta=0.002)
        self.assertAlmostEqual(m["tre_tb_s"], 12.508, delta=0.002)
        self.assertEqual(r["dong_bo"]["n_cap"], 60)

    def test_gom_tin_con_du(self):
        """13 ban tin gom 6: goi cuoi chi co 1 ban tin, khong ban tin nao bi bo sot."""
        gia_lap.make(self.d, minutes=65 / 60, gom=6)
        m = analyze(self.d, plot=False)["mang"]
        self.assertEqual((m["N_TX_CREATED"], m["RX_UNIQUE"], m["SO_GOI_UDP"]), (13, 13, 3))

    def test_mat_mau_an(self):
        """I5: mat 225 mau nhung sample_index van lien; ca hai cong cu phai dem dung 225."""
        import contextlib, io
        import bai_test_pc
        gia_lap.make(self.d, minutes=2)
        p = os.path.join(self.d, "logger.csv")
        with open(p) as f: dong = f.read().split("\n")
        s = [i for i, x in enumerate(dong) if x.startswith("S,")]
        bo = {s[k] for k in range(100, 100 + 225 * 400, 400)}      # 225 mau roi rac
        self.assertEqual(len(bo), 225)
        ra, n = [], 0
        for i, x in enumerate(dong):
            if i in bo: continue
            if x.startswith("S,"):
                q = x.split(","); q[1] = str(n); n += 1; x = ",".join(q)
            ra.append(x)
        with open(p, "w") as f: f.write("\n".join(ra))
        q = analyze(self.d, plot=False)["chat_luong"]
        self.assertEqual(q["thieu_mau"], 0)
        self.assertEqual((q["mat_theo_dt"], q["mat_an"]), (225, 225))
        self.assertFalse(q["ok"])
        with contextlib.redirect_stdout(io.StringIO()):
            r = bai_test_pc.tan_so(p, ve=False)
        self.assertEqual(r["mat_an"], 225)


if __name__ == "__main__":
    unittest.main()
