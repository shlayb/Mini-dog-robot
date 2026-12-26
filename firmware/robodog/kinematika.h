// Kinematika robodog 1-DOF per kaki (hanya sendi pinggul).
// Telapak kaki berbentuk busur, jadi kaki "menggelinding" di lantai seperti potongan roda.
// Satuan: mm dan radian. Sudut positif = telapak mengayun ke DEPAN.
#pragma once
#include <math.h>

// ---- Ukuran kaki, dari model 3D ----
const float R_TELAPAK  = 40.0f;  // pinggul ke telapak
const float R_SUDUT    = 6.0f;   // radius sudut telapak
const float Z_SUDUT    = R_TELAPAK - R_SUDUT;
const float C_TUMIT    = 8.5f  - R_SUDUT;   // pusat sudut tumit, di belakang pinggul
const float C_JARI     = 13.0f - R_SUDUT;   // pusat sudut jari, di depan pinggul
const float SUDUT_MAKS = 28.0f * (float)M_PI / 180.0f;  // batas aman; kaki bisa saling bentur di atas 30 derajat

enum Kaki { DEPAN_KANAN, DEPAN_KIRI, BELAKANG_KANAN, BELAKANG_KIRI, JUMLAH_KAKI };

inline float batasi(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Kaki maju -> bertumpu di sisi tumit. Kaki mundur -> bertumpu di sisi jari.
inline float pusatSudut(float s)  { return s >= 0 ? C_TUMIT : C_JARI; }
// Sudut saat tumpuan pindah dari busur besar ke sudut telapak yang membulat.
inline float sudutPindah(float s) { return 2.0f * atanf(pusatSudut(s) / Z_SUDUT); }

// Tinggi pinggul dari lantai pada sudut s.
inline float tinggiPinggul(float s) {
  float a = fabsf(s);
  if (a <= sudutPindah(s)) return R_TELAPAK;
  return pusatSudut(s) * sinf(a) + Z_SUDUT * cosf(a) + R_SUDUT;
}

// Forward kinematics: jarak badan (mm) yang ditempuh kaki dari sudut 0 ke s tanpa selip.
// Ini integral dari tinggiPinggul terhadap sudut.
inline float sudutKeLangkah(float s) {
  float a = fabsf(s), p = sudutPindah(s), c = pusatSudut(s), x;
  if (a <= p) x = R_TELAPAK * a;
  else x = R_TELAPAK * p + c * (cosf(p) - cosf(a)) + Z_SUDUT * (sinf(a) - sinf(p)) + R_SUDUT * (a - p);
  return s >= 0 ? x : -x;
}

// Inverse kinematics: posisi langkah (mm) -> sudut pinggul (rad), metode Newton.
inline float langkahKeSudut(float x) {
  float s = x / R_TELAPAK;
  for (int i = 0; i < 4; i++) s -= (sudutKeLangkah(s) - x) / tinggiPinggul(s);
  return batasi(s, -SUDUT_MAKS, SUDUT_MAKS);
}

// ---- Pola langkah ----
// Satu servo per kaki tidak bisa mengangkat telapak, jadi robot maju dengan "menggelinding":
// kaki mendorong pelan, lalu kembali cepat. Kaki belakang dipasang agak ke belakang.
// Angka fase, geser, dan ayun dicari dengan simulasi fisika di beberapa tingkat licin lantai.
const float SIKLUS       = 0.50f;  // detik per siklus pada kecepatan 100%
const float BAGIAN_DORONG = 0.65f; // porsi siklus untuk mendorong, sisanya kembali
const float AYUN_MM      = 12.5f;  // setengah panjang langkah
const float GESER_DEPAN  = 2.0f;   // titik tengah ayunan kaki depan (mm)
const float GESER_BELAKANG = -7.0f;

inline float faseKaki(int k) {
  switch (k) {
    case DEPAN_KANAN:    return 0.000f;
    case DEPAN_KIRI:     return 0.500f;
    case BELAKANG_KANAN: return 0.384f;
    default:             return 0.884f;  // BELAKANG_KIRI
  }
}

// Bentuk gelombang satu kaki: +1 (depan) -> -1 (belakang) lurus, lalu kembali halus.
inline float gelombang(float u) {
  u -= floorf(u);
  if (u < BAGIAN_DORONG) return 1.0f - 2.0f * u / BAGIAN_DORONG;
  float w = (u - BAGIAN_DORONG) / (1.0f - BAGIAN_DORONG);
  return -1.0f + 2.0f * w * w * (3.0f - 2.0f * w);
}

// fase: 0..1. kiri/kanan: -1 (mundur) .. +1 (maju). Hasil: sudut pinggul (rad).
inline void hitungLangkah(float fase, float kiri, float kanan, float sudut[JUMLAH_KAKI]) {
  for (int k = 0; k < JUMLAH_KAKI; k++) {
    bool sisiKiri = (k == DEPAN_KIRI || k == BELAKANG_KIRI);
    bool depan    = (k == DEPAN_KANAN || k == DEPAN_KIRI);
    float arah = batasi(sisiKiri ? kiri : kanan, -1, 1);
    float x = arah * ((depan ? GESER_DEPAN : GESER_BELAKANG) + AYUN_MM * gelombang(fase + faseKaki(k)));
    sudut[k] = langkahKeSudut(x);
  }
}

// ---- Pengatur gerak ----
enum Perintah { DIAM, MAJU, MUNDUR, PUTAR_KIRI, PUTAR_KANAN };

struct Gerak {
  float fase = 0, kiri = 0, kanan = 0, arahTuju = 0;
  Perintah lama = DIAM;
  int koreksi = 0;  // -1 putar kanan, +1 putar kiri, 0 lurus

  // dt detik, kecepatan 0.4..1, arah = yaw dalam derajat (positif = ke kiri), pakaiArah = sensor siap
  void langkah(Perintah p, float dt, float kecepatan, float arah, bool pakaiArah, float sudut[JUMLAH_KAKI]) {
    if (p != lama) { arahTuju = arah; koreksi = 0; lama = p; }
    float tKiri = 0, tKanan = 0;
    if (p == MAJU)        { tKiri = 1;  tKanan = 1; }
    if (p == MUNDUR)      { tKiri = -1; tKanan = -1; }
    if (p == PUTAR_KIRI)  { tKiri = -1; tKanan = 1; }
    if (p == PUTAR_KANAN) { tKiri = 1;  tKanan = -1; }
    // Menjaga lurus: kalau melenceng lebih dari 8 derajat, putar di tempat sampai hampir lurus.
    if ((p == MAJU || p == MUNDUR) && pakaiArah) {
      float salah = arahTuju - arah;
      if (koreksi == 0 && fabsf(salah) > 8) koreksi = salah > 0 ? 1 : -1;
      if (koreksi != 0 && salah * koreksi < 2) koreksi = 0;
      if (koreksi != 0) { tKiri = -koreksi; tKanan = koreksi; }
    }
    float ubah = dt / 0.4f;  // perubahan gerak dihaluskan
    kiri  += batasi(tKiri - kiri, -ubah, ubah);
    kanan += batasi(tKanan - kanan, -ubah, ubah);
    if (p == DIAM && kiri == 0 && kanan == 0) fase = 0;
    else { fase += dt * kecepatan / SIKLUS; fase -= floorf(fase); }
    hitungLangkah(fase, kiri, kanan, sudut);
  }
};
