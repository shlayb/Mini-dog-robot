# Robodog mini

Robot anjing kecil dengan 4 servo MG90, ESP32-C3 SuperMini, dan bodi cetak 3D tanpa support. Dikontrol dari HP lewat WiFi robotnya sendiri.

![Robodog berjalan dan bergaya](docs/gambar/robodog.gif)

**[Tonton video rakit](video/rakit-robodog.mp4)** · **[Tutorial lengkap](docs/TUTORIAL.md)** · **[Program](firmware/robodog)** · **[File cetak](cad)**

> **Status: baru diuji di simulasi, belum pernah dirakit.** Mulai dari cetak uji, dan minta orang yang paham elektronik dan baterai lithium mengecek rangkaiannya sebelum robot dinyalakan.

## Isi repo

| Folder | Isi |
|---|---|
| [`cad/robodog.step`](cad/robodog.step) | Model solid lengkap, bisa dibuka di Fusion, SolidWorks, FreeCAD, dan lainnya |
| [`cad/robodog.3mf`](cad/robodog.3mf) | Semua bagian cetak, sudah ditata dengan setelannya |
| [`cad/stl`](cad/stl) | STL tiap bagian, sudah dalam posisi cetak |
| [`cad/sumber`](cad/sumber) | Sumber CAD berparameter (format teks Partdown) |
| [`firmware/robodog`](firmware/robodog) | Program Arduino untuk ESP32-C3 |
| [`docs/TUTORIAL.md`](docs/TUTORIAL.md) | Langkah cetak, solder, dan rakit dengan gambar |
| [`video`](video) | Video rakit langkah demi langkah |

## Ukuran

Bodi 100 × 66 × 34 mm. Dengan kaki, kepala, dan ekor: 121 × 95,6 × 106 mm.

![Ukuran robodog](docs/gambar/ukuran.png)

## Komponen

| Jumlah | Komponen | Catatan |
|---|---|---|
| 4 | Servo MG90S, gigi logam | 22,8 × 12,4 × 32,3 mm, dengan horn satu lengan |
| 1 | ESP32-C3 SuperMini | 22,5 × 18 mm |
| 1 | MPU6050 GY-521 | 21 × 16 mm |
| 1 | PCB bolong 3 × 7 cm | |
| 1 | Sel 18650, 18,4 × 65 mm | Baru, merek tepercaya, minimal 2000 mAh dan 5 A, strip nikel terpasang pabrik. Bukan bekas laptop atau power bank |
| 1 | TP4056 USB-C dengan proteksi | Yang punya pad B+, B−, OUT+, OUT−, sekitar 28 × 17 mm |
| 1 | Step-up 5 V Pololu U3V70F5 | MT3608 terlalu lemah untuk 4 servo |
| 1 | Kapasitor 1000 µF 10 V low ESR | |
| 1 | Sekring 5 A cepat, 3,6 × 10 mm | Dekat kutub plus sel |
| 1 | Dioda Schottky 1N5819 | |
| 1 | Saklar rocker KCD11 10 × 15 mm | |
| 1 | Ring isolasi 18650 berperekat | Untuk kutub plus. Jangan dilewati |
| 9 | Sekrup tapping plastik M3 × 8 | |
| 2 | Sekrup tapping plastik M2 × 6 | |
| ±150 g | PETG | Dua warna kalau mau: krem dan cokelat muda |

Ditambah kabel silikon 22 AWG, kabel 30 AWG, selotip kapton, selongsong bakar, dobel tip busa 1 mm, busa 1–1,5 mm yang tidak menghantar listrik, dan kawat berlapis timah.

## Setelan cetak

PETG, layer 0,2 mm, nozzle 0,4 mm, **Supports OFF** untuk semua bagian.

| File | Jumlah | Dinding | Isi | Posisi |
|---|---|---|---|---|
| `dek.stl` | 1 | 3 | 40% | sisi rata di bawah |
| `kaki_kanan.stl` | 2 | 4 | 30% | sisi luar di bawah |
| `kaki_kiri.stl` | 2 | 4 | 30% | sisi luar di bawah |
| `badan.stl` | 1 | 3 | 25% | lantai di bawah |
| `tutup.stl` | 1 | 3 | 100% | terbalik |
| `kepala.stl` | 1 | 2 | 10% | punggung di bawah, wajah ke atas |
| `ekor.stl` | 1 | 4 | 40% | berdiri, pakai brim |

Cetak **dek dan satu kaki dulu**, lalu coba pas ke PCB dan horn servo. Ukuran MG90 beda-beda tiap merek. Tebal telinga (2,5 mm), jarak lubang, dan panjang horn (16 mm) di model ini masih tebakan, jadi ukur dulu pakai jangka sorong.

## Kabel

| Dari | Ke |
|---|---|
| Servo depan kanan, sinyal | GPIO 0 |
| Servo depan kiri, sinyal | GPIO 1 |
| Servo belakang kanan, sinyal | GPIO 3 |
| Servo belakang kiri, sinyal | GPIO 4 |
| MPU6050 SDA / SCL | GPIO 6 / GPIO 7 |
| MPU6050 VCC / GND | 3V3 / G |

```mermaid
flowchart LR
  B[Sel 18650 +] --> F[Sekring 5 A] --> T[TP4056 B+]
  T -->|OUT+| S[Saklar] --> U[Step-up 5 V]
  U -->|5 V| V[4 servo + kapasitor 1000 µF]
  U -->|5 V| D[Dioda 1N5819] --> E[ESP32-C3, kaki 5V]
  E -->|3V3| M[MPU6050]
```

Semua GND disambung jadi satu lewat OUT− TP4056. Kutub minus sel masuk ke B−.

## Program

1. Di Arduino IDE, pasang board **esp32** dari Espressif dan library **ESP32Servo**. Kodenya berhasil dikompilasi dengan versi 4.0.0 dan 6.0.0.
2. Pilih **ESP32C3 Dev Module** dan set **USB CDC On Boot: Enabled**.
3. Buka [`firmware/robodog/robodog.ino`](firmware/robodog/robodog.ino) dan **ganti `SANDI_WIFI`**. Sandi bawaannya terlihat semua orang di repo ini.
4. Saklar OFF, colok USB-C samping kiri, lalu upload.
5. Sambungkan HP ke WiFi **Robodog** dan buka `http://192.168.4.1`.

Sebelum jalan, ganjal badan supaya kaki menggantung. Atur **Setel kaki** sampai semua kaki tegak lurus, lalu tekan **Uji kaki**. Kaki yang mengayun ke belakang dibalik dengan tombol **Balik**.

| Gerakan | Serial (115200) |
|---|---|
| Maju, mundur, putar kiri, putar kanan, diam | `w` `s` `a` `d` `x` |
| Duduk, tiarap, salam, goyang, sujud, push-up, joget | `1` sampai `7` |
| Berdiri, lemas, uji kaki | `b` `l` `u` |

### Cara jalannya

Tiap kaki cuma punya satu sendi, jadi telapaknya tidak bisa diangkat. Telapaknya melengkung dengan pusat di pinggul, jadi kaki menggelinding seperti potongan roda. [`kinematika.h`](firmware/robodog/kinematika.h) menghitung jarak langkah dari sudut kaki dan sebaliknya, lalu mengatur keempat kaki supaya mendorong pelan dan kembali cepat. Di simulasi, kecepatan penuhnya sekitar 6–8 cm per detik.

Daftar pose untuk gaya ada di [`gaya.h`](firmware/robodog/gaya.h), jadi gampang kalau mau menambah gaya sendiri.

Yang dimaksudkan untuk melindungi robot:
- berhenti 0,6 detik setelah HP terputus
- servo dilemaskan setelah 1 menit diam, atau kalau robot terguling
- servo dinyalakan satu per satu

## Baterai: baca sebelum merakit

- Seluruh badan 18650 adalah kutub minus sampai ke pinggir kutub plus. Kalau strip plus menyentuhnya, sel korslet dan **sekring tidak bisa menghentikannya**. Pasang ring isolasi, dan ganjal sel dengan busa supaya tidak bergeser.
- Solder ke strip nikel, jangan ke badan sel.
- Cas dengan **saklar OFF**, di permukaan yang tidak mudah terbakar, dan jangan ditinggal.
- Proteksi TP4056 memutus arus di sekitar 3 A. Jangan paksa keempat servo macet bersamaan.
- Setelah jatuh keras, jangan dinyalakan atau dicas dulu. Buka dan periksa sel, sekat, dan kabelnya.
- Bukan untuk anak kecil: ada sekrup kecil dan baterai lithium.

## Perkiraan tahan jatuh

Hitungan kasar ke lantai keras, bisa meleset 2 kali lipat.

| Bagian | Mulai rusak dari |
|---|---|
| Horn servo plastik | 39 cm |
| Tutup | 57 cm |
| Ekor | 70 cm |
| Sekat baterai | 75 cm |
