#include <Arduino.h>
#include "esp_camera.h"
#include "img_converters.h"
#include <WiFi.h>
#include <WebServer.h>
#include "FS.h"
#include "SD_MMC.h"
#include <time.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

// ===== Kendi bilgilerinizi yazın =====
// Telefon hotspot'unun adi ve sifresi (2,4 GHz, WPA2). Yuklemeden once yazin.
const char *WIFI_ADI = "HOTSPOT_ADINI_YAZ";
const char *WIFI_SIFRE = "HOTSPOT_SIFRESINI_YAZ";
const char *SAYFA_KULLANICI = "freshtrack";
const char *SAYFA_PAROLA = "parola123";   // istege bagli degistirin

// ===== Ölçüm aralığı =====
// Gerçek deney: 300000 (5 dk). Deneme için 10000 (10 sn) yapılabilir.
const unsigned long ARALIK_MS = 300000UL;

// ===== Kamera sabit ayarlari =====
// /ayar?aec=..&gain=..&wb=..&flip=..&mirror=..&zoom=.. ile tarayicidan denenir.
// Kart yeniden baslayinca buradaki degerlere doner. En iyi degerleri buraya yazin.
int CAM_AEC_DEGER = 150;   // pozlama suresi, 0-1200 (buyuk = daha parlak)
int CAM_GAIN = 1;         // kazanc, 0-30 (dusuk = daha az gurultu)
int CAM_WB_MOD = 1;       // 0 oto, 1 gunes, 2 bulutlu, 3 ofis, 4 ev
int CAM_VFLIP = 1;        // 1 = dikey cevir
int CAM_HMIRROR = 1;      // 1 = yatay ayna
int CAM_ZOOM = 2;         // yakinlastirma: 1, 2, 3 veya 4 (ortadan kirpar)

// ===== Sensör pinleri =====
#define ONEWIRE_PIN 13   // DS18B20 veri (4,7 kOhm ile 3V3'e)
#define DHT_PIN 3        // DHT11 S pini (U0R)
#define DHT_TIP DHT11

// ===== AI Thinker ESP32-CAM kamera pinleri =====
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22
#define FLAS_GPIO_NUM 4

WebServer server(80);
OneWire oneWire(ONEWIRE_PIN);
DallasTemperature ds(&oneWire);
DHT dht(DHT_PIN, DHT_TIP);

String sonDosya = "";
bool kameraHazir = false;
bool kameraJpeg = false;   // yakinlastirma yalnizca JPEG modunda calisir
bool sdHazir = false;

unsigned long sonOlcumMs = 0;
unsigned long sonWifiDeneme = 0;
uint32_t kayitSayisi = 0;
String sonOlcumZamani = "henuz yok";
String sonDurum = "-";
float sonBuzdolabi = NAN;
float sonOda = NAN;
float sonNem = NAN;

const char SAYFA[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FreshTrack</title>
<style>
:root{--bg:#f3f5f7;--kart:#fff;--yazi:#1d2530;--soluk:#6b7684;--cizgi:#e2e6ea;
--ana:#1f7a5a;--ana2:#e7f4ee;--hata:#c0392b;--hata2:#fdecea}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--yazi);
font-family:-apple-system,"Segoe UI",Roboto,Arial,sans-serif;font-size:16px}
header{background:var(--ana);color:#fff;padding:14px 16px;display:flex;align-items:center;justify-content:space-between}
header h1{margin:0;font-size:20px;letter-spacing:.3px}
#rozet{font-size:12px;padding:4px 10px;border-radius:99px;background:rgba(255,255,255,.2)}
#rozet.kotu{background:var(--hata)}
main{max-width:480px;margin:0 auto;padding:12px}
.kart{background:var(--kart);border-radius:12px;padding:14px;margin-bottom:12px;box-shadow:0 1px 3px rgba(0,0,0,.06)}
.kart h2{margin:0 0 10px;font-size:13px;text-transform:uppercase;letter-spacing:.6px;color:var(--soluk)}
#durum{display:grid;grid-template-columns:auto 1fr;gap:6px 12px;font-size:15px}
#durum dt{color:var(--soluk)}
#durum dd{margin:0;font-weight:600;text-align:right}
#durum dd.kotu{color:var(--hata)}
label{display:block;font-size:14px;color:var(--soluk);margin:10px 0 6px}
input,select{width:100%;font-size:18px;padding:10px;border:1px solid var(--cizgi);border-radius:8px;background:#fff;color:var(--yazi)}
.kaplar{display:grid;grid-template-columns:repeat(6,1fr);gap:6px}
.kaplar input{display:none}
.kaplar label{margin:0;text-align:center;padding:12px 0;border:1px solid var(--cizgi);border-radius:8px;
font-size:16px;font-weight:600;color:var(--yazi);cursor:pointer;user-select:none}
.kaplar input:checked+label{background:var(--ana);border-color:var(--ana);color:#fff}
button{width:100%;font-size:19px;font-weight:600;padding:15px;margin-top:14px;border:0;border-radius:10px;
background:var(--ana);color:#fff;cursor:pointer}
button:active{opacity:.85}
button:disabled{opacity:.5}
button.ikinci{background:#fff;color:var(--ana);border:1px solid var(--ana);font-size:16px;padding:12px}
#sonuc{margin-top:12px;padding:10px;border-radius:8px;font-size:15px;display:none;word-break:break-all}
#sonuc.iyi{display:block;background:var(--ana2);color:var(--ana)}
#sonuc.kotu{display:block;background:var(--hata2);color:var(--hata)}
#sonuc.bekle{display:block;background:#eef1f4;color:var(--soluk)}
#onizleme{width:100%;border-radius:8px;margin-top:12px;display:none}
details summary{cursor:pointer;font-weight:600;color:var(--soluk);font-size:14px}
.ikili{display:grid;grid-template-columns:1fr 1fr;gap:0 10px}
#ayarsonuc{margin-top:8px;font-size:14px;color:var(--soluk)}
.uyari{font-size:13px;color:var(--soluk);margin-top:6px}
footer{text-align:center;font-size:12px;color:var(--soluk);padding:4px 16px 20px}
</style></head><body>
<header><h1>FreshTrack</h1><span id="rozet">...</span></header>
<main>

<section class="kart">
<h2>Durum</h2>
<dl id="durum"><dt>Okunuyor...</dt><dd></dd></dl>
</section>

<section class="kart">
<h2>Fotoğraf çekimi</h2>
<label for="deney">Deney no</label>
<input id="deney" type="number" min="0" max="99" value="1" inputmode="numeric">
<label>Kap</label>
<div class="kaplar" id="kaplar"></div>
<button id="cekBtn" onclick="cek()">Fotoğraf çek</button>
<div id="sonuc"></div>
<img id="onizleme" alt="Son fotoğraf">
</section>

<section class="kart">
<details>
<summary>Kamera ayarı (deney sırasında değiştirmeyin)</summary>
<div class="ikili">
<div><label for="aec">Pozlama (0-1200)</label><input id="aec" type="number" value="150"></div>
<div><label for="gain">Kazanç (0-30)</label><input id="gain" type="number" value="1"></div>
</div>
<label for="wb">Beyaz dengesi</label>
<select id="wb">
<option value="0">Otomatik</option>
<option value="1" selected>Güneş</option>
<option value="2">Bulutlu</option>
<option value="3">Ofis</option>
<option value="4">Ev</option>
</select>
<div class="ikili">
<div><label for="flip">Dikey çevir</label>
<select id="flip"><option value="1" selected>Evet</option><option value="0">Hayır</option></select></div>
<div><label for="mirror">Yatay ayna</label>
<select id="mirror"><option value="0">Hayır</option><option value="1" selected>Evet</option></select></div>
</div>
<label for="zoom">Yakınlaştırma</label>
<select id="zoom">
<option value="1">x1 (1600x1200)</option>
<option value="2" selected>x2 (800x600)</option>
<option value="3">x3 (532x400)</option>
<option value="4">x4 (400x300)</option>
</select>
<button class="ikinci" onclick="ayarUygula()">Ayarı uygula</button>
<div id="ayarsonuc"></div>
<div class="uyari">Kart yeniden başlayınca koddaki değerlere döner.</div>
</details>
</section>

</main>
<footer>Eğitim amaçlı prototip. Gıdanın tüketilebilirliğine karar vermez.</footer>
<script>
var secilenKap='A1';
var kd=document.getElementById('kaplar');
['A','B','C'].forEach(function(g){for(var i=1;i<=6;i++){
  var k=g+i;
  var r=document.createElement('input');r.type='radio';r.name='kap';r.id='k'+k;r.value=k;
  if(k===secilenKap)r.checked=true;
  r.onchange=function(){secilenKap=this.value;};
  var l=document.createElement('label');l.htmlFor='k'+k;l.textContent=k;
  kd.appendChild(r);kd.appendChild(l);
}});

function sonucYaz(t,tur){var r=document.getElementById('sonuc');r.textContent=t;r.className=tur;}

function cek(){
  var d=document.getElementById('deney').value;
  var b=document.getElementById('cekBtn');
  b.disabled=true;
  sonucYaz(secilenKap+' çekiliyor...','bekle');
  fetch('/cek?deney='+encodeURIComponent(d)+'&kap='+secilenKap).then(function(x){return x.text();}).then(function(t){
    var ok=t.indexOf('Kaydedildi')===0;
    sonucYaz(t,ok?'iyi':'kotu');
    if(ok){var im=document.getElementById('onizleme');im.style.display='block';im.src='/son?t='+Date.now();}
  }).catch(function(){sonucYaz('Bağlantı hatası','kotu');})
  .then(function(){b.disabled=false;});
}

function durumGuncelle(){
  fetch('/durum').then(function(x){return x.text();}).then(function(t){
    var dl=document.getElementById('durum');dl.innerHTML='';
    var sorun=false;
    t.split('\n').forEach(function(satir){
      satir.split(/\s{2,}/).forEach(function(p){
        var i=p.indexOf(':');if(i<0)return;
        var dt=document.createElement('dt');dt.textContent=p.slice(0,i);
        var dd=document.createElement('dd');dd.textContent=p.slice(i+1).trim();
        if(/hata|HAZIR DEGIL|saat_yok|yazilamadi/.test(dd.textContent)){dd.className='kotu';sorun=true;}
        dl.appendChild(dt);dl.appendChild(dd);
      });
    });
    var rz=document.getElementById('rozet');
    rz.textContent=sorun?'Sorun var':'Çalışıyor';rz.className=sorun?'kotu':'';
  }).catch(function(){
    var rz=document.getElementById('rozet');rz.textContent='Bağlantı yok';rz.className='kotu';
  });
}

function ayarUygula(){
  var q='aec='+document.getElementById('aec').value+
        '&gain='+document.getElementById('gain').value+
        '&wb='+document.getElementById('wb').value+
        '&flip='+document.getElementById('flip').value+
        '&mirror='+document.getElementById('mirror').value+
        '&zoom='+document.getElementById('zoom').value;
  fetch('/ayar?'+q).then(function(x){return x.text();}).then(function(t){
    document.getElementById('ayarsonuc').textContent='Uygulandı: '+t;
  }).catch(function(){document.getElementById('ayarsonuc').textContent='Bağlantı hatası';});
}

durumGuncelle();
setInterval(durumGuncelle,10000);
</script></body></html>
)rawliteral";

// Sensorun ortasindan pencere alir. x1 = tam goruntu.
// Buyutme yapilmaz: x2'de fotograf 800x600 olur.
void zoomUygula() {
  if (CAM_ZOOM < 1) CAM_ZOOM = 1;
  if (CAM_ZOOM > 4) CAM_ZOOM = 4;
  sensor_t *s = esp_camera_sensor_get();
  if (!s || !kameraJpeg || !psramFound()) {
    CAM_ZOOM = 1;
    return;
  }
  int w = (1600 / CAM_ZOOM) / 4 * 4;   // 4'un kati olmali
  int h = (1200 / CAM_ZOOM) / 4 * 4;
  // ilk 0 = UXGA sensor modu; sonra kaydirma, pencere boyutu, cikti boyutu
  s->set_res_raw(s, 0, 0, 0, 0, (1600 - w) / 2, (1200 - h) / 2, w, h, w, h, false, false);
  delay(300);
}

void kameraAyarla() {
  sensor_t *s = esp_camera_sensor_get();
  if (!s) return;
  s->set_whitebal(s, 0);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, CAM_WB_MOD);
  s->set_exposure_ctrl(s, 0);
  s->set_aec2(s, 0);
  s->set_aec_value(s, CAM_AEC_DEGER);
  s->set_gain_ctrl(s, 0);
  s->set_agc_gain(s, CAM_GAIN);
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_sharpness(s, 0);
  s->set_special_effect(s, 0);
  s->set_lenc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_vflip(s, CAM_VFLIP);
  s->set_hmirror(s, CAM_HMIRROR);
}

bool kameraBaslat(bool jpeg) {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = jpeg ? PIXFORMAT_JPEG : PIXFORMAT_RGB565;
  config.frame_size = jpeg ? FRAMESIZE_UXGA : FRAMESIZE_VGA;
  config.jpeg_quality = 10;
  config.fb_count = 1;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  if (!psramFound()) {
    config.frame_size = FRAMESIZE_QVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera acilmadi (%s), hata 0x%x\n", jpeg ? "JPEG" : "RGB565", err);
    return false;
  }
  return true;
}

bool girisKontrol() {
  if (!server.authenticate(SAYFA_KULLANICI, SAYFA_PAROLA)) {
    server.requestAuthentication();
    return false;
  }
  return true;
}

bool sadeceHarfRakam(const String &s, size_t enFazla) {
  if (s.length() == 0 || s.length() > enFazla) return false;
  for (size_t i = 0; i < s.length(); i++) {
    if (!isalnum((unsigned char)s[i])) return false;
  }
  return true;
}

// Zaman yazisi olusturur. Saat yoksa saat_yok_<millis> yazar.
void zamanAl(char *dosyaFormat, size_t dn, char *yaziFormat, size_t yn) {
  struct tm t;
  if (getLocalTime(&t, 100)) {
    strftime(dosyaFormat, dn, "%Y-%m-%d_%H%M%S", &t);
    strftime(yaziFormat, yn, "%Y-%m-%d %H:%M:%S", &t);
  } else {
    snprintf(dosyaFormat, dn, "saatyok_%lu", (unsigned long)millis());
    snprintf(yaziFormat, yn, "saat_yok_%lu", (unsigned long)millis());
  }
}

void olcumYap() {
  // DS18B20 (buzdolabi)
  ds.requestTemperatures();
  float tb = ds.getTempCByIndex(0);
  bool dsOk = (tb != DEVICE_DISCONNECTED_C) && (tb > -55.0f) && (tb < 125.0f) && (tb != 85.0f);

  // DHT11 (oda ve nem), basarisiz olursa bir kez daha dener
  float to = dht.readTemperature();
  float nem = dht.readHumidity();
  if (isnan(to) || isnan(nem)) {
    delay(1500);
    to = dht.readTemperature();
    nem = dht.readHumidity();
  }
  bool dhtOk = !isnan(to) && !isnan(nem);

  String durum = "ok";
  if (!dsOk && !dhtOk) durum = "ds18b20_hata+dht_hata";
  else if (!dsOk) durum = "ds18b20_hata";
  else if (!dhtOk) durum = "dht_hata";

  char zd[32], zy[32];
  zamanAl(zd, sizeof(zd), zy, sizeof(zy));

  bool yazildi = false;
  if (sdHazir) {
    File f = SD_MMC.open("/sicaklik.csv", FILE_APPEND);
    if (f) {
      f.print(zy);
      f.print(',');
      if (dsOk) f.print(tb, 2);
      f.print(',');
      if (dhtOk) f.print(to, 1);
      f.print(',');
      if (dhtOk) f.print(nem, 0);
      f.print(',');
      f.println(durum);
      f.close();
      yazildi = true;
    }
  }
  if (!yazildi) durum += "+sd_yazilamadi";

  sonBuzdolabi = dsOk ? tb : NAN;
  sonOda = dhtOk ? to : NAN;
  sonNem = dhtOk ? nem : NAN;
  sonOlcumZamani = String(zy);
  sonDurum = durum;
  if (yazildi) kayitSayisi++;
}

void ayarSayfasi() {
  if (!girisKontrol()) return;
  sensor_t *s = esp_camera_sensor_get();
  if (!s) {
    server.send(500, "text/plain", "kamera yok");
    return;
  }
  if (server.hasArg("aec")) CAM_AEC_DEGER = server.arg("aec").toInt();
  if (server.hasArg("gain")) CAM_GAIN = server.arg("gain").toInt();
  if (server.hasArg("wb")) CAM_WB_MOD = server.arg("wb").toInt();
  if (server.hasArg("flip")) CAM_VFLIP = server.arg("flip").toInt();
  if (server.hasArg("mirror")) CAM_HMIRROR = server.arg("mirror").toInt();
  if (server.hasArg("zoom")) CAM_ZOOM = server.arg("zoom").toInt();
  zoomUygula();
  kameraAyarla();   // yakinlastirmadan sonra diger ayarlari tekrar yazar
  server.send(200, "text/plain",
              "aec=" + String(CAM_AEC_DEGER) + " gain=" + String(CAM_GAIN) +
              " wb=" + String(CAM_WB_MOD) + " flip=" + String(CAM_VFLIP) +
              " mirror=" + String(CAM_HMIRROR) + " zoom=x" + String(CAM_ZOOM));
}

void anaSayfa() {
  if (!girisKontrol()) return;
  server.send_P(200, "text/html; charset=utf-8", SAYFA);
}

void durumSayfasi() {
  if (!girisKontrol()) return;
  String s = "Son olcum: " + sonOlcumZamani + "\n";
  s += "Buzdolabi: " + (isnan(sonBuzdolabi) ? String("hata") : String(sonBuzdolabi, 2) + " C") + "\n";
  s += "Oda: " + (isnan(sonOda) ? String("hata") : String(sonOda, 1) + " C") + "\n";
  s += "Nem: " + (isnan(sonNem) ? String("hata") : String(sonNem, 0) + " %") + "\n";
  s += "Durum: " + sonDurum + "\n";
  s += "Kayit sayisi (bu acilistan beri): " + String(kayitSayisi) + "\n";
  s += "Kamera: " + String(kameraHazir ? "hazir" : "HAZIR DEGIL") + "  SD: " + String(sdHazir ? "hazir" : "HAZIR DEGIL");
  server.send(200, "text/plain; charset=utf-8", s);
}

void sonFoto() {
  if (!girisKontrol()) return;
  if (sonDosya == "") {
    server.send(404, "text/plain", "Henuz foto yok");
    return;
  }
  File f = SD_MMC.open(sonDosya);
  if (!f) {
    server.send(404, "text/plain", "Dosya acilamadi");
    return;
  }
  server.streamFile(f, "image/jpeg");
  f.close();
}

void fotoCek() {
  if (!girisKontrol()) return;
  if (!kameraHazir || !sdHazir) {
    server.send(500, "text/plain", "HATA: kamera veya SD kart hazir degil");
    return;
  }
  String deney = server.arg("deney");
  String kap = server.arg("kap");
  if (!sadeceHarfRakam(deney, 3) || !sadeceHarfRakam(kap, 4)) {
    server.send(400, "text/plain", "HATA: deney no veya kap gecersiz");
    return;
  }

  unsigned long baslaMs = millis();

  char zd[32], zy[32];
  zamanAl(zd, sizeof(zd), zy, sizeof(zy));
  String ad = "D" + deney + "_" + kap + "_" + String(zd) + ".jpg";
  String yol = "/foto/" + ad;

  camera_fb_t *fb = nullptr;
  for (int i = 0; i < 3; i++) {
    fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
  }
  fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "HATA: kameradan goruntu alinamadi");
    return;
  }

  uint8_t *jbuf = nullptr;
  size_t jlen = 0;
  bool jpegKopya = false;
  if (fb->format == PIXFORMAT_JPEG) {
    jbuf = fb->buf;
    jlen = fb->len;
  } else {
    if (!frame2jpg(fb, 90, &jbuf, &jlen)) {
      esp_camera_fb_return(fb);
      server.send(500, "text/plain", "HATA: JPEG donusumu basarisiz");
      return;
    }
    jpegKopya = true;
  }

  bool tamam = false;
  File f = SD_MMC.open(yol, FILE_WRITE);
  if (f) {
    size_t yazilan = f.write(jbuf, jlen);
    f.close();
    tamam = (yazilan == jlen);
  }
  if (jpegKopya) free(jbuf);
  esp_camera_fb_return(fb);

  if (!tamam) {
    server.send(500, "text/plain", "HATA: SD karta yazilamadi");
    return;
  }

  unsigned long sureMs = millis() - baslaMs;
  File k = SD_MMC.open("/cekimler.csv", FILE_APPEND);
  if (k) {
    k.printf("%s,%s,%s,%s,%lu\n", zy, deney.c_str(), kap.c_str(), ad.c_str(), sureMs);
    k.close();
  }

  sonDosya = yol;
  server.send(200, "text/plain", "Kaydedildi: " + ad + " (" + String((unsigned)(jlen / 1024)) + " KB)");
}

void setup() {
  Serial.begin(115200);
  Serial.println();

  // Kamera: once JPEG, olmazsa ham renk. Basarisiz olsa da kayit devam eder.
  if (kameraBaslat(true)) {
    kameraHazir = true;
    kameraJpeg = true;
    Serial.println("Kamera JPEG modunda");
  } else {
    esp_camera_deinit();
    if (kameraBaslat(false)) {
      kameraHazir = true;
      Serial.println("Kamera RGB565 modunda (JPEG yok), kayitta JPEG'e cevrilecek");
    } else {
      Serial.println("Kamera baslatilamadi");
    }
  }

  if (kameraHazir) {
    zoomUygula();
    kameraAyarla();
  }

  // SD kart 1-bit modda
  if (SD_MMC.begin("/sdcard", true)) {
    sdHazir = true;
    pinMode(FLAS_GPIO_NUM, OUTPUT);
    digitalWrite(FLAS_GPIO_NUM, LOW);
    if (!SD_MMC.exists("/foto")) SD_MMC.mkdir("/foto");
    if (!SD_MMC.exists("/sicaklik.csv")) {
      File h = SD_MMC.open("/sicaklik.csv", FILE_WRITE);
      if (h) {
        h.println("zaman,buzdolabi_C,oda_C,nem_yuzde,durum");
        h.close();
      }
    }
    if (!SD_MMC.exists("/cekimler.csv")) {
      File h2 = SD_MMC.open("/cekimler.csv", FILE_WRITE);
      if (h2) {
        h2.println("zaman,deney,kap,dosya,sure_ms");
        h2.close();
      }
    }
    Serial.println("SD kart hazir");
  } else {
    Serial.println("SD kart acilamadi");
  }

  // Saat (Turkiye UTC+3). Wi-Fi sonradan gelse bile otomatik senkronlanir.
  configTime(3 * 3600, 0, "pool.ntp.org", "time.google.com");

  // Wi-Fi: en fazla 20 sn bekler, gelmezse kayit yine de baslar
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  WiFi.setSleep(false);
  Serial.print("WiFi baglaniyor");
  unsigned long bas = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - bas < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adres: http://");
    Serial.println(WiFi.localIP());
    struct tm t;
    if (getLocalTime(&t, 8000)) Serial.println("Saat alindi");
  } else {
    Serial.println("WiFi yok, kayit WiFi olmadan devam edecek");
    int n = WiFi.scanNetworks();
    Serial.println("Gordugum aglar:");
    for (int i = 0; i < n; i++) Serial.println(WiFi.SSID(i));
  }

  server.on("/", anaSayfa);
  server.on("/cek", fotoCek);
  server.on("/son", sonFoto);
  server.on("/durum", durumSayfasi);
  server.on("/ayar", ayarSayfasi);
  server.begin();
  Serial.println("Hazir");
  Serial.flush();

  // GPIO3 (RX) DHT11 icin serbest birakilir. Bundan sonra seri yazi yok.
  Serial.end();
  ds.begin();
  ds.setResolution(12);
  dht.begin();

  olcumYap();
  sonOlcumMs = millis();
}

void loop() {
  server.handleClient();

  unsigned long simdi = millis();
  if (simdi - sonOlcumMs >= ARALIK_MS) {
    sonOlcumMs += ARALIK_MS;
    olcumYap();
  }

  // Wi-Fi koparsa 30 sn'de bir baglantiyi bastan kurar (hotspot kapatilip acilinca sayfa geri gelsin).
  if (WiFi.status() != WL_CONNECTED && simdi - sonWifiDeneme > 30000UL) {
    sonWifiDeneme = simdi;
    WiFi.disconnect();
    WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  }
}
