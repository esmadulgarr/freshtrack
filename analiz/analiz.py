import cv2
import csv
import json
import re
import numpy as np
from pathlib import Path

KLASOR = Path(__file__).parent
ROI_DOSYA = KLASOR / "roi.json"
AD = re.compile(r"^D(\d+)_([A-Za-z]+\d+)_(\d{4}-\d{2}-\d{2})_(\d{6})\.jpg$", re.I)


def foto_listesi():
    liste = []
    for yol in KLASOR.rglob("*.jpg"):
        m = AD.match(yol.name)
        if m:
            deney, kap, tarih, saat = m.groups()
            zaman = tarih + " " + saat[:2] + ":" + saat[2:4] + ":" + saat[4:]
            liste.append((int(deney), kap.upper(), zaman, yol))
    liste.sort(key=lambda x: (x[0], x[1], x[2]))
    return liste


def roi_sec(yol):
    img = cv2.imread(str(yol))
    h, w = img.shape[:2]
    olcek = min(1.0, 900 / w, 700 / h)
    kucuk = cv2.resize(img, None, fx=olcek, fy=olcek)
    print("Etiketin uzerine fareyle dikdortgen cizin, sonra ENTER'a basin.")
    x, y, rw, rh = cv2.selectROI("Etiketi secin", kucuk, False)
    cv2.destroyAllWindows()
    if rw == 0 or rh == 0:
        raise SystemExit("Etiket secilmedi, betik durdu.")
    roi = {
        "x": int(x / olcek), "y": int(y / olcek),
        "w": int(rw / olcek), "h": int(rh / olcek),
        "genislik": w,
    }
    ROI_DOSYA.write_text(json.dumps(roi))
    # Kontrol icin secilen yeri cizip kaydet
    cv2.rectangle(img, (roi["x"], roi["y"]),
                  (roi["x"] + roi["w"], roi["y"] + roi["h"]), (0, 255, 0), 3)
    cv2.imwrite(str(KLASOR / "roi_kontrol.jpg"), img)
    return roi


def lab_ortalama(img, roi):
    oran = img.shape[1] / roi["genislik"]
    x, y = int(roi["x"] * oran), int(roi["y"] * oran)
    w, h = int(roi["w"] * oran), int(roi["h"] * oran)
    parca = img[y:y + h, x:x + w].astype(np.float32) / 255.0
    lab = cv2.cvtColor(parca, cv2.COLOR_BGR2Lab)
    return np.median(lab.reshape(-1, 3), axis=0)


def main():
    fotolar = foto_listesi()
    if not fotolar:
        raise SystemExit("Fotograf bulunamadi. Betik fotograflarla ayni klasorde mi?")
    print(len(fotolar), "fotograf bulundu.")

    if ROI_DOSYA.exists():
        roi = json.loads(ROI_DOSYA.read_text())
    else:
        roi = roi_sec(fotolar[0][3])

    ilk = {}
    satirlar = []
    for deney, kap, zaman, yol in fotolar:
        img = cv2.imread(str(yol))
        if img is None:
             print("Acilamadi:", yol.name)
             continue
        lab = lab_ortalama(img, roi)
        anahtar = (deney, kap)
        if anahtar not in ilk:
             ilk[anahtar] = lab
        de = float(np.linalg.norm(lab - ilk[anahtar]))
        satirlar.append([deney, kap, zaman, yol.name,
                          round(float(lab[0]), 2), round(float(lab[1]), 2),
                          round(float(lab[2]), 2), round(de, 2)])
        print(yol.name, "ΔE =", round(de, 2))


    cikti = KLASOR / "sonuc.csv"
    with open(cikti, "w", newline="", encoding="utf-8") as f:
        yaz = csv.writer(f, delimiter=";")
        yaz.writerow(["deney", "kap", "zaman", "dosya", "L", "a", "b", "deltaE"])
        for s in satirlar:
            yaz.writerow([str(v).replace(".", ",") if isinstance(v, float) else v for v in s])
    print("Bitti. Sonuclar:", cikti)


if __name__ == "__main__":
    main()
