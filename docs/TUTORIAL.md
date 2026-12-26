# Tutorial merakit robodog

Versi videonya ada di [video/rakit-robodog.mp4](../video/rakit-robodog.mp4). Nomor langkahnya sama.

> **Baca dulu.** Robot ini memakai sel 18650 polos yang disolder. Korslet di sel bisa memicu api. Kalau belum pernah menyolder baterai lithium, minta bantuan orang yang sudah terbiasa. Desain ini baru diuji di simulasi, jadi minta orang yang paham mengecek rangkaiannya sebelum dinyalakan.

## Alat

- Solder dengan ujung kecil
- Multimeter
- Obeng plus PH0 dan PH1, batang ramping minimal 25 mm
- Tang potong kecil
- Jangka sorong
- Lem tembak
- Kacamata pelindung

## Sebelum mencetak

### Ukur servo dan baterai dulu

- Ukuran servo MG90 beda-beda tiap merek. Ukur sebelum mencetak:
- Tebal telinga servo: model memakai 2,5 mm.
- Diameter baterai: model memakai 18,4 mm.
- Kalau beda, ubah param `tab_t` atau `cell_d` di `cad/sumber/badan.part`, atau sesuaikan di CAD kamu lewat file STEP.

## Cetak

![Semua bagian dalam posisi cetak](gambar/01.jpg)

### Uji ukuran: cetak dek dulu

- Kecil dan cepat, jadi pakai untuk uji.
- Sisi rata di bawah, tanpa penyangga, 3 dinding, isi 40%, layer 0,2 mm.
- Coba PCB di kait dan satu sekrup M2. Kalau pas, lanjut.

### Cetak empat kaki

- Sisi luar di bawah, tanpa penyangga, 4 dinding, isi 30%.
- Cetak satu dulu dan coba lengan servo di kantongnya.
- Dua kaki kanan dan dua kiri adalah cerminan, jangan tertukar.

### Cetak badan bawah

- Lantai di bawah, tanpa penyangga (matikan Supports di slicer), 3 dinding, isi 25%. Pakai PETG karena modul cas hangat.
- Jeda setelah 8 mm, lalu coba satu servo di celahnya.
- Kalau terlalu sesak, hentikan dan perlebar celah telinga servo sedikit.

### Cetak tutup terbalik

- Punggung menempel di alas, tanpa penyangga, 3 dinding, isi 100% supaya atapnya kuat saat jatuh.
- Bersihkan benang plastik di lubang sekrup dan dua lubang USB.

### Cetak kepala jadi satu

- Punggung kepala yang rata menempel di alas, wajah menghadap ke atas. Tanpa penyangga, 2 dinding, isi 10%.
- Satu bagian berarti satu warna filamen. Biarkan ringan supaya robot tidak jatuh ke depan.

### Cetak ekor

- Berdiri di alas ratanya, tanpa penyangga, 4 dinding, isi 40%. Pakai brim karena alasnya kecil.

## Rakit

### 1. Solder MPU6050 dan ESP32 ke PCB

![Langkah 1](gambar/02.jpg)

- Solder dulu pin header ke tiap modul, sisi plastiknya di bawah modul.
- MPU6050 di ujung depan. ESP32-C3 SuperMini di tengah, USB-C menghadap tepi kiri.
- Tekan modul rapat ke PCB: ruang di bawah tutup sangat sempit, jadi jangan pakai soket.
- Potong sisa kaki di bawah sampai paling panjang 1 mm.

### 2. Sambungkan MPU6050 ke ESP32

![Langkah 2](gambar/03.jpg)

- Pakai kabel tipis 30 AWG. Ikuti tulisan di papan:
- VCC ke 3V3 (jangan ke 5V), GND ke G, SDA ke 6, SCL ke 7.
- BOOT jangan tertekan kabel.

### 3. Buat jalur GND dan 5 V

![Langkah 3](gambar/04.jpg)

![Dioda 1N5819](gambar/05.jpg)

- Di belakang deret kaki 5V, G, 3V3, 4 … 0 ada tiga baris lubang kosong:
- Baris A (menempel ESP32): sinyal. Baris B: GND. Baris C: 5 V.
- Di bawah PCB, sambung semua lubang baris B dengan kawat timah, lalu baris C. Kedua baris tidak boleh bersentuhan.
- Sambung kaki G ke baris B.
- Pasang dioda 1N5819 rebah dari baris C ke kaki 5V. Ujung bergaris menghadap kaki 5V.

### 4. Solder kabel servo ke PCB

![Langkah 4](gambar/06.jpg)

- Kerjakan di meja, servo masih lepas. Potong konektornya, sisakan sekitar 14 cm kabel.
- Oranye ke baris A, tepat di sebelah kaki sinyalnya: depan kanan 0, depan kiri 1, belakang kanan 3, belakang kiri 4. Hubungkan ke kaki itu.
- Cokelat ke baris B. Merah ke baris C, di sisi kiri saja (arah USB ESP32), karena tonjolan tutup ada di atas sisi kanan.
- Beri label tiap servo.

### 5. Solder kabel kapasitor

![Langkah 5](gambar/07.jpg)

- Kaki minus (sisi bergaris) ke baris B, kaki plus ke baris C. Jangan terbalik, bisa pecah.
- Pakai kabel sekitar 6 cm dan bungkus kedua kakinya dengan selongsong bakar.

### 6. Solder dua kabel keluaran 5 V

- Kabel 22 AWG sepanjang 10 cm: hitam ke baris B, merah ke baris C di lubang paling kanan.
- Ujung satunya nanti ke step-up. Bungkus ujung merah dengan selotip dulu.

### 7. Tempel TP4056 di belakang

![Langkah 7](gambar/08.jpg)

- Dobel tip busa 1 mm di bawah modul, USB-C ke belakang dan sedikit lewat tepi PCB.
- Kaki solder PCB tidak boleh menyentuh bagian bawahnya.
- Tutup chip hitam di tengah modul dengan selotip kapton: kepala sekrup ekor nanti cuma sekitar 1 mm di atasnya.

### 8. Cek korslet dengan multimeter

![Langkah 8](gambar/09.jpg)

- Mode buzzer. Baterai belum ada. Tidak boleh bunyi antara:
- baris B dan C, serta 3V3 dan G. Kapasitor bisa membuat bunyi sesaat, itu wajar.
- Kalau bunyi terus, cari dan perbaiki sebelum lanjut.

### 9. Pasang PCB ke dek

![Langkah 9](gambar/10.jpg)

- Miringkan PCB, selipkan tepi kanannya ke bawah dua kait dek, lalu rebahkan.
- Kencangkan dua sekrup M2 di sisi kiri, cukup sampai rapat.
- Cek: tidak ada kaki solder yang mengangkat PCB.

### 10. Pasang saklar di dada

![Langkah 10](gambar/11.jpg)

- Solder dua kabel merah 22 AWG sepanjang 12 cm ke kaki saklar, tutup dengan selongsong bakar.
- Masukkan kabel lalu saklar dari depan sampai rapat. Posisikan OFF.

### 11. Siapkan baterai dan sekering

![Langkah 11](gambar/12.jpg)

- Pakai kacamata, dan kerjakan satu kutub saja. Kutub lain ditutup selotip kapton.
- Tempel cincin isolasi di ujung plus, di bawah strip, sebelum strip dilipat. Kaleng sel adalah minus sampai ke pinggir kutub plus: kalau strip menyentuhnya, sel korslet dan sekering tidak bisa menghentikannya.
- Solder kabel ke ujung strip nikel, jangan ke badan sel. Merah di plus, 3 cm, lalu sekering 5 A, lalu merah lagi 12 cm. Hitam di minus, 12 cm.
- Lapisi strip dan pinggir sel dengan kapton, dan sekering dengan selongsong bakar. Tutup ujung lepas kedua kabel.

### 12. Masukkan baterai ke kotaknya

![Langkah 12](gambar/13.jpg)

- Plus menghadap depan (kepala), minus ke belakang.
- Lipat strip rata di ujung sel. Ganjal kedua ujung dengan busa 1–1,5 mm supaya sel tidak bisa bergeser.
- Merah keluar lewat takik depan, sekeringnya rebah di belakang saklar. Hitam keluar lewat takik belakang kiri. Sambungan duduk di takik, bukan di antara sel dan dinding.
- Goyang pelan: tidak boleh ada bunyi atau gerakan.

### 13. Masukkan empat servo ke badan

![Langkah 13](gambar/14.jpg)

- Poros keluar ke samping dan paling dekat ke ujung badan. Telinga servo masuk ke celahnya.
- Dorong sampai rebah rata di lantai. Kalau sesak, kikir celahnya sedikit, jangan dipaksa.
- Bawa kabelnya ke atas, di samping kotak baterai.

### 14. Sekrup dek ke badan

![Langkah 14](gambar/15.jpg)

- Pastikan tidak ada kabel terjepit. Dek menutup kotak baterai.
- Kencangkan satu sekrup M3 x 8 di sisi kanan. Jangan pakai yang lebih panjang.
- Tulang tegak di tengah dek nanti bertemu atap tutup, supaya sel tertahan kalau robot jatuh terbalik. Lewatkan kabel di celahnya, jangan di atasnya.

### 15. Tempel kapasitor di atas servo

![Langkah 15](gambar/16.jpg)

- Rebahkan di atas servo belakang kanan, dengan setetes lem tembak.

### 16. Sambungkan daya ke step-up

![Langkah 16](gambar/17.jpg)

- Step-up jangan ditempel dulu. Ikuti tulisan di papannya.
- Kabel saklar pertama ke OUT+ TP4056, kabel kedua ke VIN. OUT− ke GND di samping VIN, pakai hitam.
- Kabel hitam dari baris B ke GND di samping VOUT. Kabel merah dari baris C tetap terbungkus selotip.

### 17. Solder baterai ke TP4056

![Langkah 17](gambar/18.jpg)

- Saklar OFF. Solder hitam ke B− dulu, baru merah ke B+. Jangan sampai kedua kabel bersentuhan.
- Kalau ada yang panas atau berbau, lepas merah dan jauhkan dari barang yang mudah terbakar.
- Colok USB-C sebentar ke port belakang (cas): LED harus menyala. Cabut lagi.

### 18. Cek keluaran 5 V

![Langkah 18](gambar/19.jpg)

- Saklar ON. Ukur antara VOUT dan GND: harus sekitar 5 V (4,8 sampai 5,2 V). Step-up ini tidak perlu disetel.
- Kalau tidak, matikan dan cek arah kabel VIN dan GND.
- Saklar OFF, tunggu tegangan turun, lalu solder kabel merah baris C ke VOUT.
- Tempel step-up berdiri di dinding dek dengan dobel tip busa.
- Arus dari baterai dibatasi proteksi TP4056, jadi gerakkan servo bergantian, jangan keempatnya dipaksa sekaligus.

### 19. Upload program dan tengahkan servo

![Langkah 19](gambar/20.jpg)

- Buka `firmware/robodog/robodog.ino` di Arduino IDE. Pasang board esp32 dan library ESP32Servo, pilih ESP32C3 Dev Module, USB CDC On Boot: Enabled.
- Ganti SANDI_WIFI, minimal 8 karakter.
- Saklar OFF, colok USB-C ke port samping kiri (ESP32), upload. Cabut USB.
- Saklar ON. Semua servo berputar ke tengah dan menahan. Lalu saklar OFF.

### 20. Jepit lengan servo ke kaki

![Langkah 20](gambar/21.jpg)

- Pakai lengan satu sisi dari kantong servo. Masukkan ke kantong di sisi dalam kaki, sisi yang bergigi menghadap badan.
- Potong ujungnya kalau lebih panjang dari 16 mm.
- Kencangkan dua sekrup tapping dari kantong servo, dari luar. Ujungnya jangan menonjol ke arah servo.

### 21. Pasang kaki ke servo

![Langkah 21](gambar/22.jpg)

- Jangan putar poros servo. Dorong kaki ke poros dengan jari menghadap depan dan kaki tegak lurus.
- Gigi poros meloncat sekitar 17°, jadi pilih yang paling dekat. Sisanya dikoreksi nanti di Setel kaki.
- Kencangkan sekrup poros lewat lubang di pinggul. Ujung kaki tidak boleh menyentuh badan.

### 22. Cat wajah anjing

![Langkah 22](gambar/23.jpg)

- Kepala sudah satu bagian, tidak ada yang dilem.
- Amplas tipis, lalu cat: moncong krem, telinga cokelat, mata dan hidung hitam.
- Titik putih kecil di tiap mata membuatnya lebih hidup. Tunggu kering. Boleh juga dibiarkan polos.

### 23. Pasang kepala dan ekor ke tutup

![Langkah 23](gambar/24.jpg)

- Balik tutup dan kencangkan dari dalam: dua sekrup M3 x 8 untuk kepala, dua untuk ekor. Kepala sekrupnya masuk ke lubang di bantalan. Jangan pakai yang lebih panjang.

### 24. Tutup badan

![Langkah 24](gambar/25.jpg)

- Rapikan kabel ke celah tulang dek, jauhkan dari lubang sekrup, dan pastikan kedua port USB-C pas di lubangnya.
- Tutup harus duduk rapat tanpa ditekan. Kalau tidak, ada kabel terjepit atau modul terlalu tinggi.
- Balik badan, lalu kencangkan empat sekrup M3 dari perut, bergantian menyilang.

### 25. Setel kaki lewat HP

![Langkah 25](gambar/26.jpg)

- Ganjal badan supaya kaki menggantung. Saklar ON, sambungkan HP ke WiFi Robodog, buka http://192.168.4.1.
- Buka Setel kaki, atur dengan + dan − sampai semua kaki tegak lurus.
- Tekan Uji kaki: tiap telapak harus mengayun ke depan. Kalau ke belakang, tekan Balik di kaki itu.

### 26. Cas dan coba pertama kali

![Langkah 26](gambar/27.jpg)

- Saklar OFF selama mengecas. Kalau ON, pengisian bisa tidak pernah selesai. Tempel label "OFF saat cas" di dekat port belakang.
- Colok USB-C ke port belakang, di permukaan yang tidak mudah terbakar, dan jangan ditinggal. LED merah = mengisi, biru atau hijau = penuh.
- Coba jalan pelan di lantai dulu, jangan di meja. Saklar OFF kalau tidak dipakai, terutama sebelum masuk tas.
- Berhenti memakai baterai yang penyok, menggembung, atau panas. Setelah jatuh keras, buka dan periksa sel serta kabelnya sebelum dicas.
- Bukan untuk anak kecil: ada sekrup kecil dan baterai litium.
