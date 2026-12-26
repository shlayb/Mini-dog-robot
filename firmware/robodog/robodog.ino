// ROBODOG 4 servo MG90 - ESP32-C3 SuperMini + MPU6050
//
// Arduino IDE:
//   Board            : ESP32C3 Dev Module
//   USB CDC On Boot  : Enabled
//   Library          : ESP32Servo (Library Manager)
//
// Cara pakai: sambungkan HP ke WiFi "Robodog", buka http://192.168.4.1
// Lewat Serial Monitor (115200): w maju, s mundur, a putar kiri, d putar kanan,
//                                x diam, u uji kaki, l lemas, b berdiri
//   Gaya: 1 duduk, 2 tiarap, 3 salam, 4 goyang, 5 sujud, 6 push-up, 7 joget

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Preferences.h>
#include <ESP32Servo.h>
#include "kinematika.h"
#include "gaya.h"

// ---------- Yang boleh kamu ubah ----------
const char* NAMA_WIFI  = "Robodog";
const char* SANDI_WIFI = "robodog123";     // GANTI, minimal 8 karakter

// ---------- Pin, urutan: depan kanan, depan kiri, belakang kanan, belakang kiri ----------
const int PIN_SERVO[JUMLAH_KAKI] = { 0, 1, 3, 4 };
const int PIN_SDA = 6, PIN_SCL = 7;

// Servo kanan dan kiri berhadapan, jadi arahnya berlawanan.
const int ARAH_AWAL[JUMLAH_KAKI] = { -1, 1, -1, 1 };

const float RAD_KE_DER = 180.0f / (float)M_PI;
const float US_PER_DERAJAT = 2000.0f / 180.0f;   // 500..2500 us = 180 derajat
const float LAJU_MAKS = 450.0f;                  // derajat/detik, batas kecepatan servo
const float SUDUT_JATUH = 50.0f;                 // derajat
const uint32_t BATAS_PERINTAH = 600;             // ms, berhenti kalau HP terputus
const uint32_t BATAS_DIAM = 60000;               // ms tanpa gerak, lalu servo dilemaskan supaya tidak panas

Servo servo[JUMLAH_KAKI];
Preferences memori;
WebServer web(80);
Gerak gerak;

float trimKaki[JUMLAH_KAKI] = { 0, 0, 0, 0 };    // koreksi tengah, derajat
int   arahKaki[JUMLAH_KAKI];
float sudutKini[JUMLAH_KAKI] = { 0, 0, 0, 0 };   // derajat
bool  aktif = false, jatuh = false;
Perintah perintah = DIAM;
float kecepatan = 0.7f;
uint32_t waktuPerintah = 0, mulaiUji = 0, gerakTerakhir = 0;
bool  sedangUji = false;
int   gayaKini = TANPA_GAYA;
uint32_t mulaiGayaMs = 0;
float awalGaya[JUMLAH_KAKI] = { 0, 0, 0, 0 };

// ---------- Servo ----------
void tulisServo(int k, float derajat) {
  derajat = batasGaya(k, derajat);
  sudutKini[k] = derajat;
  if (servo[k].attached())
    servo[k].writeMicroseconds((int)lroundf(1500 + arahKaki[k] * (derajat + trimKaki[k]) * US_PER_DERAJAT));
}

void mulaiGaya(int g) {
  if (!aktif || g <= TANPA_GAYA || g >= JUMLAH_GAYA) return;
  perintah = DIAM; sedangUji = false; gerak = Gerak();
  for (int k = 0; k < JUMLAH_KAKI; k++) awalGaya[k] = sudutKini[k];
  gayaKini = g; mulaiGayaMs = gerakTerakhir = millis();
}

void berdiri() {
  if (aktif) { mulaiGaya(TEGAK); return; }   // dari duduk atau tiarap, bangun pelan
  perintah = DIAM; sedangUji = false; jatuh = false; gayaKini = TANPA_GAYA;
  gerak = Gerak();
  for (int k = 0; k < JUMLAH_KAKI; k++) {
    if (!servo[k].attached()) {
      servo[k].setPeriodHertz(50);
      servo[k].attach(PIN_SERVO[k], 500, 2500);
      tulisServo(k, 0);
      delay(150);      // satu per satu, supaya arus baterai tidak melonjak
    }
  }
  gerakTerakhir = millis();
  aktif = true;
}

void lemas() {
  aktif = false; perintah = DIAM; sedangUji = false; gayaKini = TANPA_GAYA;
  for (int k = 0; k < JUMLAH_KAKI; k++) if (servo[k].attached()) servo[k].detach();
}

// ---------- MPU6050 ----------
const uint8_t MPU = 0x68;
bool  adaMpu = false;
float biasGz = 0, yaw = 0, miring = 0;
float g0[3] = { 0, 0, 1 }, gHalus[3] = { 0, 0, 1 };
uint32_t mulaiMiring = 0;

bool tulisMpu(uint8_t reg, uint8_t isi) {
  Wire.beginTransmission(MPU); Wire.write(reg); Wire.write(isi);
  return Wire.endTransmission() == 0;
}

bool bacaMpu(float a[3], float& gz) {
  Wire.beginTransmission(MPU); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU, 14) != 14) return false;
  int16_t v[7];
  for (int i = 0; i < 7; i++) { uint8_t hi = Wire.read(), lo = Wire.read(); v[i] = (int16_t)((hi << 8) | lo); }
  for (int i = 0; i < 3; i++) a[i] = v[i] / 8192.0f;   // skala 4 g
  gz = v[6] / 65.5f;                                   // skala 500 derajat/detik
  return true;
}

void mulaiMpu() {
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(20);
  adaMpu = tulisMpu(0x6B, 0x01) && tulisMpu(0x1A, 0x03) && tulisMpu(0x1B, 0x08) && tulisMpu(0x1C, 0x08);
  if (!adaMpu) { Serial.println("MPU6050 tidak ditemukan. Robot tetap bisa jalan, tapi tanpa jaga arah dan deteksi jatuh."); return; }
  delay(100);
  // Kalibrasi: robot harus diam dan berdiri di lantai datar.
  float a[3], gz, ja[3] = { 0, 0, 0 }, jg = 0; int n = 0;
  for (int i = 0; i < 200; i++) {
    if (bacaMpu(a, gz)) { for (int j = 0; j < 3; j++) ja[j] += a[j]; jg += gz; n++; }
    delay(4);
  }
  if (n < 100) { adaMpu = false; Serial.println("MPU6050 sering gagal dibaca, cek kabel SDA/SCL."); return; }
  biasGz = jg / n;
  for (int j = 0; j < 3; j++) g0[j] = gHalus[j] = ja[j] / n;
}

void perbaruiMpu(float dt) {
  static int gagal = 0;
  float a[3], gz;
  if (!adaMpu) return;
  if (!bacaMpu(a, gz)) { if (++gagal > 50) { adaMpu = false; Serial.println("MPU6050 terputus."); } return; }
  gagal = 0;
  yaw += (gz - biasGz) * dt;       // positif = berputar ke kiri
  float titik = 0, p = 0, q = 0;
  for (int j = 0; j < 3; j++) {
    gHalus[j] += 0.05f * (a[j] - gHalus[j]);
    titik += gHalus[j] * g0[j]; p += gHalus[j] * gHalus[j]; q += g0[j] * g0[j];
  }
  if (p * q < 0.01f) return;
  miring = acosf(batasi(titik / sqrtf(p * q), -1, 1)) * RAD_KE_DER;
  if (miring < SUDUT_JATUH) mulaiMiring = 0;
  else if (mulaiMiring == 0) mulaiMiring = millis() | 1;
  else if (aktif && millis() - mulaiMiring > 300) { lemas(); jatuh = true; Serial.println("Jatuh: servo dilemaskan."); }
}

// ---------- Uji kaki: satu per satu mengayun 15 derajat ke DEPAN ----------
const uint32_t LAMA_UJI = 1200;
void mulaiUjiKaki() { if (aktif && gayaKini == TANPA_GAYA) { perintah = DIAM; sedangUji = true; mulaiUji = gerakTerakhir = millis(); } }

// ---------- Perintah ----------
void terima(int p) {
  if (p < DIAM || p > PUTAR_KANAN || !aktif) return;
  if (gayaKini != TANPA_GAYA) {                  // berdiri dulu, baru jalan
    if (p != DIAM && gayaKini != TEGAK) mulaiGaya(TEGAK);
    return;
  }
  perintah = (Perintah)p; waktuPerintah = millis();
  if (p != DIAM) { sedangUji = false; gerakTerakhir = millis(); }
}

// ---------- Halaman web ----------
const char HALAMAN[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="id"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no"><title>Robodog</title>
<style>*{box-sizing:border-box}body{font:16px system-ui;margin:0 auto;max-width:420px;padding:16px;background:#fbf3e6;color:#3b2a20}
h1{margin:0 0 4px;font-size:24px}#s{min-height:44px}.p{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin:12px 0}
button{font:600 16px system-ui;padding:14px 8px;border:0;border-radius:14px;background:#e8743b;color:#fff;touch-action:none;user-select:none;-webkit-user-select:none}
button:active{background:#b9531f}.k{background:#6b4a37}input{width:100%}.t{display:grid;grid-template-columns:1fr 48px 52px 48px 84px;gap:6px;align-items:center;margin:8px 0}
.t button{padding:10px 4px;font-size:14px}.t span{text-align:center}</style>
<h1>Robodog</h1><div id="s">Menyambung...</div>
<div class="p"><i></i><button data-p="1">Maju</button><i></i><button data-p="3">Kiri</button><button data-p="2">Mundur</button><button data-p="4">Kanan</button></div>
<label>Kecepatan <b id="n">70</b>%<input id="v" type="range" min="40" max="100" value="70"></label>
<div class="p"><button data-u="/y?n=2">Duduk</button><button data-u="/y?n=3">Tiarap</button><button data-u="/y?n=4">Salam</button><button data-u="/y?n=5">Goyang</button><button data-u="/y?n=6">Sujud</button><button data-u="/y?n=7">Push-up</button><button data-u="/y?n=8">Joget</button></div>
<div class="p"><button class="k" data-u="/d">Berdiri</button><button class="k" data-u="/l">Lemas</button><button class="k" data-u="/u">Uji kaki</button></div>
<details><summary>Setel kaki</summary><p>Setel sampai semua kaki tegak lurus. Saat Uji kaki, telapak harus mengayun ke depan. Kalau ke belakang, tekan Balik.</p><div id="t"></div></details>
<script>
const $=i=>document.getElementById(i),N=['Depan kanan','Depan kiri','Belakang kanan','Belakang kiri'];let j=0;
const kirim=p=>fetch('/g?p='+p+'&v='+$('v').value).catch(()=>{});
const stop=()=>{if(j){clearInterval(j);j=0;kirim(0)}};
document.querySelectorAll('[data-p]').forEach(b=>{b.onpointerdown=e=>{e.preventDefault();stop();const p=b.dataset.p;kirim(p);j=setInterval(()=>kirim(p),200)};b.oncontextmenu=e=>e.preventDefault()});
['pointerup','pointercancel','blur'].forEach(e=>addEventListener(e,stop));document.addEventListener('visibilitychange',stop);
document.querySelectorAll('[data-u]').forEach(b=>b.onclick=()=>fetch(b.dataset.u).then(st));
$('v').oninput=()=>$('n').textContent=$('v').value;
N.forEach((n,k)=>{const d=document.createElement('div');d.className='t';d.innerHTML=n+'<button>-</button><span></span><button>+</button><button class="k">Balik</button>';
const b=d.querySelectorAll('button');b[0].onclick=()=>fetch('/t?k='+k+'&n=-1').then(st);b[1].onclick=()=>fetch('/t?k='+k+'&n=1').then(st);b[2].onclick=()=>fetch('/b?k='+k).then(st);$('t').append(d)});
async function st(){try{const r=await(await fetch('/s')).json();$('s').textContent=(r.jatuh?'Jatuh. Tegakkan robot, lalu tekan Berdiri.':r.aktif?'Siap.':'Servo lemas. Tekan Berdiri.')+(r.mpu?' Miring '+r.miring+'\u00b0':' MPU6050 tidak terbaca.');
document.querySelectorAll('.t span').forEach((e,k)=>e.textContent=r.trim[k]+'\u00b0')}catch(e){$('s').textContent='Terputus. Cek WiFi Robodog.'}}
st();setInterval(()=>{if(!j)st()},1500);
</script></html>)HTML";

void kirimStatus() {
  char b[200];
  snprintf(b, sizeof b, "{\"aktif\":%s,\"jatuh\":%s,\"mpu\":%s,\"miring\":%d,\"trim\":[%d,%d,%d,%d]}",
           aktif ? "true" : "false", jatuh ? "true" : "false", adaMpu ? "true" : "false", (int)miring,
           (int)trimKaki[0], (int)trimKaki[1], (int)trimKaki[2], (int)trimKaki[3]);
  web.send(200, "application/json", b);
}

int kakiDariWeb() { int k = web.hasArg("k") ? web.arg("k").toInt() : -1; return (k >= 0 && k < JUMLAH_KAKI) ? k : -1; }

void mulaiWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(NAMA_WIFI, SANDI_WIFI);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);   // cukup untuk satu ruangan, hemat arus
  web.on("/", []() { web.send_P(200, "text/html", HALAMAN); });
  web.on("/g", []() {
    if (web.hasArg("v")) kecepatan = batasi(web.arg("v").toInt() / 100.0f, 0.4f, 1.0f);
    terima(web.arg("p").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/d", []() { berdiri(); kirimStatus(); });
  web.on("/l", []() { lemas(); kirimStatus(); });
  web.on("/u", []() { mulaiUjiKaki(); kirimStatus(); });
  web.on("/y", []() { mulaiGaya(web.arg("n").toInt()); kirimStatus(); });
  web.on("/s", kirimStatus);
  web.on("/t", []() {
    int k = kakiDariWeb();
    if (k >= 0) {
      trimKaki[k] = batasi(trimKaki[k] + (web.arg("n").toInt() < 0 ? -1 : 1), -20, 20);
      memori.putFloat((String("trim") + k).c_str(), trimKaki[k]);
      tulisServo(k, sudutKini[k]);
      gerakTerakhir = millis();
    }
    kirimStatus();
  });
  web.on("/b", []() {
    int k = kakiDariWeb();
    if (k >= 0 && perintah == DIAM) {
      arahKaki[k] = -arahKaki[k];
      trimKaki[k] = -trimKaki[k];       // posisi tegak tidak berubah
      memori.putInt((String("arah") + k).c_str(), arahKaki[k]);
      memori.putFloat((String("trim") + k).c_str(), trimKaki[k]);
    }
    kirimStatus();
  });
  web.begin();
}

void bacaSerial() {
  while (Serial.available()) {
    int p = -1, c = Serial.read();
    switch (c) {
      case 'w': p = MAJU; break;
      case 's': p = MUNDUR; break;
      case 'a': p = PUTAR_KIRI; break;
      case 'd': p = PUTAR_KANAN; break;
      case 'x': p = DIAM; break;
      case 'u': mulaiUjiKaki(); break;
      case 'l': lemas(); break;
      case 'b': berdiri(); break;
      default: if (c >= '1' && c <= '7') mulaiGaya(DUDUK + (c - '1'));
    }
    if (p >= 0) { terima(p); if (p != DIAM) waktuPerintah = millis() + 3000; }  // dari Serial jalan sekitar 3,6 detik
  }
}

void setup() {
  Serial.begin(115200);
  memori.begin("robodog", false);
  for (int k = 0; k < JUMLAH_KAKI; k++) {
    trimKaki[k] = memori.getFloat((String("trim") + k).c_str(), 0);
    arahKaki[k] = memori.getInt((String("arah") + k).c_str(), ARAH_AWAL[k]) < 0 ? -1 : 1;
  }
  berdiri();          // langsung menahan posisi berdiri, supaya robot tidak ambruk
  delay(500);
  mulaiMpu();
  mulaiWeb();
  Serial.println("Robodog siap. WiFi Robodog, buka http://192.168.4.1");
}

void loop() {
  static uint32_t lalu = micros();
  web.handleClient();
  bacaSerial();

  uint32_t kini = micros();
  if (kini - lalu < 10000) return;                 // 100 kali per detik
  float dt = batasi((kini - lalu) * 1e-6f, 0, 0.05f);
  lalu = kini;

  perbaruiMpu(dt);
  if (!aktif) return;
  if (millis() - gerakTerakhir > BATAS_DIAM) { lemas(); Serial.println("Diam 1 menit: servo dilemaskan. Kirim b untuk berdiri."); return; }
  if (perintah != DIAM && (int32_t)(millis() - waktuPerintah) > (int32_t)BATAS_PERINTAH) perintah = DIAM;

  float tuju[JUMLAH_KAKI] = { 0, 0, 0, 0 };        // derajat
  if (gayaKini != TANPA_GAYA) {
    bool lanjut = hitungGaya(gayaKini, millis() - mulaiGayaMs, awalGaya, tuju);
    if (!lanjut) { gayaKini = TANPA_GAYA; gerakTerakhir = millis(); }
  } else if (sedangUji) {
    uint32_t t = millis() - mulaiUji;
    int k = t / LAMA_UJI;
    if (k >= JUMLAH_KAKI) sedangUji = false;
    else if (t % LAMA_UJI < LAMA_UJI / 2) tuju[k] = 15;
  } else {
    float s[JUMLAH_KAKI];
    gerak.langkah(perintah, dt, kecepatan, yaw, adaMpu, s);
    for (int k = 0; k < JUMLAH_KAKI; k++) tuju[k] = s[k] * RAD_KE_DER;
  }
  for (int k = 0; k < JUMLAH_KAKI; k++) {
    float ubah = LAJU_MAKS * dt;
    tulisServo(k, sudutKini[k] + batasi(tuju[k] - sudutKini[k], -ubah, ubah));
  }
}
