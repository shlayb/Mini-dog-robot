// Gerakan gaya: daftar pose per langkah. Sudut dalam derajat, positif = telapak ke DEPAN.
// Kaki depan boleh jauh ke depan dan kaki belakang jauh ke belakang, tanpa saling bentur.
#pragma once
#include "kinematika.h"

enum Gaya { TANPA_GAYA, TEGAK, DUDUK, TIARAP, SALAM, GOYANG, SUJUD, PUSHUP, JOGET, JUMLAH_GAYA };

const float SUDUT_GAYA = 80.0f;   // paling jauh ke arah luar badan
const float SUDUT_DALAM = 28.0f;  // paling jauh ke arah kaki di sebelahnya

struct Pose { uint16_t ms; int8_t dk, dr, bk, br; };  // lama menuju pose, lalu sudut tiap kaki

const Pose P_TEGAK[]  = { {600, 0,0,0,0} };
const Pose P_DUDUK[]  = { {900, 0,0,-70,-70} };                      // tetap duduk
const Pose P_TIARAP[] = { {1100, 78,78,-78,-78} };                   // tetap tiarap
// Salam: tiga kaki condong ke depan dulu supaya titik berat tidak jatuh ke kaki yang diangkat.
const Pose P_SALAM[]  = { {600, 27,27,27,27}, {250, 27,27,27,27}, {400, 78,27,27,27},
                          {220, 50,27,27,27}, {220, 78,27,27,27}, {220, 50,27,27,27}, {220, 78,27,27,27},
                          {220, 50,27,27,27}, {220, 78,27,27,27}, {450, 27,27,27,27}, {600, 0,0,0,0} };
const Pose P_GOYANG[] = { {180, 16,-16,16,-16}, {260, -16,16,-16,16}, {260, 16,-16,16,-16}, {260, -16,16,-16,16},
                          {260, 16,-16,16,-16}, {260, -16,16,-16,16}, {200, 0,0,0,0} };
const Pose P_SUJUD[]  = { {900, 65,65,0,0}, {600, 65,65,0,0}, {180, 65,65,14,-14}, {240, 65,65,-14,14}, {240, 65,65,14,-14},
                          {240, 65,65,-14,14}, {180, 65,65,0,0}, {900, 0,0,0,0} };
const Pose P_PUSHUP[] = { {700, 65,65,-65,-65}, {600, 20,20,-20,-20}, {600, 65,65,-65,-65}, {600, 20,20,-20,-20},
                          {600, 65,65,-65,-65}, {700, 0,0,0,0} };
const Pose P_JOGET[]  = { {250, 40,40,0,0}, {250, 0,0,-40,-40}, {250, 40,40,0,0}, {250, 0,0,-40,-40}, {250, 0,0,0,0},
                          {200, 18,-18,18,-18}, {250, -18,18,-18,18}, {250, 18,-18,18,-18}, {200, 0,0,0,0},
                          {300, 45,0,-45,0}, {300, 0,45,0,-45}, {300, 45,0,-45,0}, {300, 0,45,0,-45}, {350, 0,0,0,0} };

struct DaftarGaya { const Pose* pose; uint8_t jumlah; bool tahan; };
#define ISI(p, t) { p, (uint8_t)(sizeof(p) / sizeof(p[0])), t }
const DaftarGaya DAFTAR[JUMLAH_GAYA] = {
  { nullptr, 0, false }, ISI(P_TEGAK, false), ISI(P_DUDUK, true), ISI(P_TIARAP, true), ISI(P_SALAM, false),
  ISI(P_GOYANG, false), ISI(P_SUJUD, false), ISI(P_PUSHUP, false), ISI(P_JOGET, false) };

inline float batasGaya(int kaki, float d) {
  bool depan = (kaki == DEPAN_KANAN || kaki == DEPAN_KIRI);
  return depan ? batasi(d, -SUDUT_DALAM, SUDUT_GAYA) : batasi(d, -SUDUT_GAYA, SUDUT_DALAM);
}

// Sudut pada waktu t (ms) sejak gaya dimulai dari sudut awal[]. Hasil false = gaya sudah selesai.
inline bool hitungGaya(int gaya, uint32_t t, const float awal[JUMLAH_KAKI], float sudut[JUMLAH_KAKI]) {
  const DaftarGaya& d = DAFTAR[gaya];
  float a[JUMLAH_KAKI];
  for (int k = 0; k < JUMLAH_KAKI; k++) sudut[k] = a[k] = awal[k];
  for (int i = 0; i < d.jumlah; i++) {
    const Pose& p = d.pose[i];
    const float b[JUMLAH_KAKI] = { (float)p.dk, (float)p.dr, (float)p.bk, (float)p.br };
    float u = p.ms ? (float)t / p.ms : 1.0f;
    u = batasi(u, 0, 1);
    float h = u * u * (3 - 2 * u);
    for (int k = 0; k < JUMLAH_KAKI; k++) sudut[k] = batasGaya(k, a[k] + (b[k] - a[k]) * h);
    if (t < p.ms) return true;
    t -= p.ms;
    for (int k = 0; k < JUMLAH_KAKI; k++) a[k] = b[k];
  }
  return d.tahan;
}
