import csv
import json
from datetime import datetime
import numpy as np
import cv2
import analiz as a

TOLERANS_SAAT = 2.0    # pH saatine en fazla bu kadar yakin fotograf aranir


def oku_ph():
    metin = (a.KLASOR / "ph.csv").read_text(encoding="utf-8-sig")
    ayirac = ";" if ";" in metin.splitlines()[0] else ","
    satirlar = []
    for r in csv.DictReader(metin.splitlines(), delimiter=ayirac):
        satirlar.append((int(r["deney"]), r["kap"].strip().upper(),
                         float(r["saat"].replace(",", ".")),
                         float(r["ph"].replace(",", "."))))
    return satirlar


def main():
    roi = json.loads(a.ROI_DOSYA.read_text())
    olcumler = {}
    for deney, kap, zaman, yol in a.foto_listesi():
        img = cv2.imread(str(yol))
        if img is None:
            continue
        t = datetime.strptime(zaman, "%Y-%m-%d %H:%M:%S")
        olcumler.setdefault((deney, kap), []).append((t, a.lab_ortalama(img, roi)))

    cift = []
    for deney, kap, saat, ph in oku_ph():
        liste = olcumler.get((deney, kap))
        if not liste:
            print("Foto yok:", deney, kap)
            continue
        t0, lab0 = liste[0]
        en_iyi = min(liste, key=lambda x: abs((x[0] - t0).total_seconds() / 3600 - saat))
        fark = abs((en_iyi[0] - t0).total_seconds() / 3600 - saat)
        if fark > TOLERANS_SAAT:
            print("Uygun foto yok:", deney, kap, saat, "saat")
            continue
        de = float(np.linalg.norm(en_iyi[1] - lab0))
        cift.append((deney, kap, saat, ph, de))
        print(deney, kap, str(saat) + " saat", "pH", ph, "ΔE", round(de, 2))

    print("Eslesen cift sayisi:", len(cift))
    if len(cift) >= 3:
        x = np.array([c[4] for c in cift])
        y = np.array([c[3] for c in cift])
        if x.std() > 0 and y.std() > 0:
            r = float(np.corrcoef(x, y)[0, 1])
            print("Pearson r =", round(r, 3), "(hedef >= 0.7)")
        else:
            print("Degerler hep ayni, r hesaplanamaz.")
    else:
        print("r icin en az 3 cift gerekir.")


main()
