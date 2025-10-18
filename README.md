
HELP – V1 Versiyonu Açıklamaları
====================================

Kodun Amacı:
------------
- Görüntüyü (BMP formatında) 12x12 bloklara ayırmak
- Her bloğu bağımsız olarak 150° döndürmek
- Döndürülen blokları yeniden birleştirerek bütün bir görsel elde etmek
- Kodun doğru çalıştığını ve çıktının mantıklı olduğunu kontrol etmek
- gprof ile darboğazı (en çok zaman harcayan fonksiyonu) tespit etmek

Derleme Komutları:
-------------------
• Normal derleme:
    g++ main.cpp -o rotate_v1 -lm

• gprof için derleme:
    g++ -pg main.cpp -o rotate_v1 -lm

Çalıştırma:
------------
    ./rotate_v1

gprof Çıktısı Alma:
--------------------
    gprof rotate_v1 gmon.out > gprof_v1.txt

Kullanılan Kütüphaneler ve Sebepleri:
-------------------------------------
• <iostream>     : Giriş/çıkış işlemleri (cout, cerr)
• <fstream>      : Dosya okuma/yazma işlemleri (ifstream, ofstream)
• <cmath>        : Trigonometrik işlemler (cos, sin, floor, atan2)
• <cstdlib>      : malloc ve free işlemleri için
• <cstring>      : memcpy ve memset gibi bellek işlemleri için

Kodun Yapısı:
-------------
• main() fonksiyonu içinde:
    - BMP başlığı okunur (54 byte)
    - Görselin genişliği, yüksekliği ve offset bilgileri elde edilir
    - Görsel belleğe satır satır ters (BMP formatına uygun) okunur
    - Çıktı görsel belleği sıfırdan oluşturulur
    - Görsel 12x12 bloklara bölünür
    - Her blok için:
        • srcBlock belleğe alınır
        • rotate_block_inverse_() ile 150° döndürülür
        • dstBlock çıktıya aktarılır
    - Son olarak çıktı BMP dosyasına yazılır

• rotate_block_inverse_() fonksiyonu:
    - Girdi bloğunu 150° döndürerek çıktı bloğuna yazar
    - float kullanır, dönüşümde trigonometrik hesaplar yapar
    - x-y koordinatları merkeze göre çevrilerek döndürülür
    - Eğer dönüşüm dışında kalırsa en yakın piksel clamp’lenerek kullanılır

Notlar:
-------
• Bu versiyonda thread yoktur
• malloc ve free kullanımı manuel bellek yönetimi içindir
• Kod tek çekirdek kullanır, çoklu iş parçacığına hazır değildir
• Kodun doğruluğu küçük görsellerle test edilmelidir
• gprof çıktısı `rotate_block_inverse_` fonksiyonunun en pahalı işlem olduğunu gösterir




===========================
🔧 V2 DERLEME VE ANALİZ YARDIM DOSYASI
===========================

📁 KLASÖR YAPISI:
- main.cpp         → V2 sürümünün kaynak kodu
- image/input.bmp  → Giriş görüntüsü
- output/output.bmp → Çıktı görüntüsü
- gmon.out         → GProf verisi 
- gprof_v2.txt     → GProf çıktısı

===========================
⚙️ DERLEME KOMUTLARI:
===========================

🔸 Normal derleme:
    g++ main.cpp -o rotate_v2 -lm

🔸 GProf için profil destekli derleme:
    g++ -pg main.cpp -o rotate_v2 -lm

===========================
▶️ ÇALIŞTIRMA:
===========================

🔸 Programı çalıştırmak için:
    ./rotate_v2

🔸 Profil destekli çalıştırma (gmon.out üretir):
    ./rotate_v2

===========================
📊 GPROF PROFİL ÇIKTISI:
===========================

🔸 GProf çıktısı üretmek için:
    gprof rotate_v2 gmon.out > gprof_v2.txt

🔸 GProf çıktısını görüntülemek için:
    cat gprof_v2.txt

===========================
🔍 VALGRIND HAFIZA TESTİ:
===========================

🔸 Bellek sızıntısı var mı diye test etmek için:
    valgrind --leak-check=full ./rotate_v2

===========================
⏱️ ZAMAN ÖLÇÜMÜ:
===========================

🔸 time komutu ile süre ölçmek için:
    time ./rotate_v2

===========================
📌 EK BİLGİ:
- Bu sürümde `constexpr`, `const`, `static_cast`, `optimized loop` ve `clamp` gibi C++ özellikleri kullanılmıştır.
- Derleyiciye optimizasyon fırsatı veren bir versiyondur. (-O1, -O2, -O3 testleri için uygundur.)
===========================




╔══════════════════════════════════════════╗
║         BLOCK IMAGE ROTATOR - V3        ║
║    Çoklu Thread ile 150° Döndürme       ║
╚══════════════════════════════════════════╝

🧩 VERSİYON: V3 (Optimize ve Çok İş Parçacıklı)

📌 AÇIKLAMA:
Bu program, 'image/' klasöründeki tüm .bmp dosyalarını okur,
her birini 15x15 bloklara ayırır, her bloğu 150° döndürür
ve döndürülmüş görüntüleri 'output/' klasörüne yazar.

🌐 KULLANILAN TEKNOLOJİLER:
- C++17, std::thread
- std::mutex, std::atomic, std::shared_ptr
- İş akışı: Reader → Blocker → Rotator(12x) → Writer

🚀 DERLEME:
    g++ -O3 -lpthread main.cpp -o rotate_v3

📦 ÇALIŞTIRMA:
    time taskset -c 0-11 ./rotate_v3

🖼️ GEREKSİNİMLER:
- 'image/' klasöründe .bmp formatında görüntüler olmalı.
- Program çıktıları 'output/' klasörüne kaydedilir.
- Eğer 'output/' klasörü yoksa otomatik oluşturulur.

📂 DİZİN YAPISI:
.
├── main.cpp
├── image/            # Girdi klasörü (BMP dosyaları)
├── output/           # Çıktı klasörü (döndürülmüş BMP'ler)
├── rotate_v3         # Derlenmiş çalıştırılabilir dosya
└── HELP_V3.txt       # Bu yardım dosyası

📊 ANALİZ:
- rotate_block_150(): CPU’nun %98’ini kullanır (gprof)
- Bellek sızıntısı yok, valgrind temiz
- Paralel yapı ile çekirdekler tam verimli kullanılır

👩‍💻 THREAD DAĞILIMI:
- 1 Reader Thread (image klasöründen okur)
- 1 Blocker Thread (bloklara ayırır)
- 12 Rotator Thread (her bloğu döndürür)
- 1 Writer Thread (output klasörüne yazar)




block_image_rotate v4 – Çok Çekirdekli Pipeline Döndürme Sistemi

📌 KULLANIM:
    ./rotate_O1
    ./rotate_O2
    ./rotate_O3
    ./rotate_Ofast

📁 GİRİŞ/ÇIKIŞ:
    Girdi:   image/ klasöründeki .bmp dosyaları
    Çıktı:   output/ klasörüne döndürülmüş görseller

⚙️ DERLEME:
    	g++ -std=c++17 -O1 -lpthread main.cpp -o rotate_O1
	g++ -std=c++17 -O2 -lpthread main.cpp -o rotate_O2
	g++ -std=c++17 -O3 -lpthread main.cpp -o rotate_O3
	g++ -std=c++17 -Ofast -lpthread main.cpp -o rotate_Ofast
	
===========================
🔍 VALGRIND HAFIZA TESTİ:
===========================

🔸 Bellek sızıntısı var mı diye test etmek için:
    valgrind --leak-check=full ./rotate_O3


🧵 THREAD SİSTEMİ:
    - 1 adet reader_thread → dosyaları okur
    - 1 adet blocker_thread → görselleri bloklara böler
    - 12 adet rotator_thread → her bloğu 150° döndürür
    - 1 adet writer_thread → sonucu diske yazar

🔁 DÖNDÜRME:
    - Her blok 150 derece döndürülür
    - Bilinear interpolation ile keskinlik korunur
    - Vektörleştirme desteklidir (g++ otomatik SIMD)

🧪 TEST:
    time taskset -c 0-11 ./rotate_O1
    time taskset -c 0-11 ./rotate_O2
    time taskset -c 0-11 ./rotate_O3
    time taskset -c 0-11 ./rotate_Ofast

🧰 PERFORMANS ARAÇLARI:
    - Valgrind, Gprof, mpstat, perf -p, time, top, sar, iostat
    - Analiz için log ve grafikler oluşturulabilir

❗ NOTLAR:
    - İstenirse -DUSE_RECURSION ile tail-recursive versiyon denenebilir
    - Tüm dosyalar .bmp formatında olmalıdır
