# FreshTrack – Akıllı Gıda Tazeliği Takibi

Disiplinlerarası Tasarım Projesi · Grup 16

Kırmızı lahana antosiyaniniyle hazırlanan bir etiket, tavuk eti bozuldukça rengini değiştirir.
Tek bir ESP32-CAM kartı etiketi fotoğraflar, buzdolabı (DS18B20) ve oda (DHT11) sıcaklığını
5 dakikada bir kaydeder ve her şeyi microSD karta yazar. Deney sırasında bilgisayar kullanılmaz;
renk farkı (ΔE) ve pH ilişkisi deneyden sonra hesaplanır.

> Eğitim amaçlı prototip. Gıdanın tüketilebilirliğine karar vermez.

## Klasörler

| Klasör | İçerik |
|---|---|
| `firmware/freshtrack/` | ESP32-CAM kodu (`freshtrack.ino`) ve gizli bilgi şablonu (`gizli_ornek.h`) |
| `analiz/` | `analiz.py` (Lab ve ΔE), `analiz2.py` (ΔE–pH, Pearson r), `ph_ornek.csv` |
| `panel/` | Analiz paneli (`freshtrack_panel.html`): tarayıcıda açılır, `#demo` ile örnek veri |
| `docs/` | Nihai rapor, Proje Rehberi, Ödev 2, şekiller |
| `veri/` | Deneylerden sonra SD kart kopyaları |

## ESP32-CAM kodunu yükleme

1. `firmware/freshtrack/gizli_ornek.h` dosyasını kopyalayın, adını **`gizli.h`** yapın ve Wi-Fi adı, şifresi ve sayfa parolasını yazın.
   `gizli.h` GitHub'a yüklenmez; herkes kendi bilgisayarında oluşturur.
2. Arduino IDE 2.3: kart **AI Thinker ESP32-CAM**, Partition Scheme **Huge APP**, Upload Speed **115200**.
3. Kütüphaneler: **OneWire**, **DallasTemperature**, **DHT sensor library** (Adafruit).
4. Yüklerken DHT11'in S kablosunu GPIO 3'ten çıkarın. Ayrıntılar: `docs/FreshTrack_Proje_Rehberi.pdf`, Bölüm 5.
5. Gerçek deney için `ARALIK_MS = 300000UL` (5 dk).

## Analiz

```
cd analiz
python -m pip install -r requirements.txt
# SD karttaki foto klasörünü analiz/foto/ altına, pH ölçümlerini analiz/ph.csv olarak koyun
python analiz.py
python analiz2.py
```

Analiz paneli: `panel/freshtrack_panel.html` dosyasını tarayıcıda açın ve SD kart dosyalarını yükleyin.

## Ekip

| Üye | Bölüm | Sorumluluk |
|---|---|---|
| Esmanur Dülgar | CE | Donanım: devre kurulumu, sensörler, güç ve SD kart |
| Esma Eylül Adak | CE | Işık kutusu, aydınlatma ve kamera ayarı |
| Aslı Öztaşçı | CE | Gömülü yazılım ve Python analiz betikleri |
| Miraç Recep | CE | Analiz paneli, test planı, maliyet ve risk yönetimi |
| Dana K. J. Hammo | MBG | Renk etiketi, numune hazırlama, pH ölçümü |
