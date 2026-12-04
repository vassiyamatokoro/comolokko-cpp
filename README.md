# Zemzem (`comolokko-cpp`)

C++17/20, Raylib, `spdlog` ve `nlohmann/json` ile geliştirilen masaüstü uygulaması.

## Tasarım Yaklaşımı ve Proje Yapısı

- **Bileşen ve Modüler Yapı:** Arayüz, ızgara ve oyun akışı `include/` (`.hpp`) ve `src/` (`.cpp`) altında ayrılmıştır; eski prototip ve kalıntı dosyalar depodan temizlenmiştir.
- **Konfigürasyon Yönetimi:** Pencere, renk, ızgara ve kural penceresi (modal) boyutları `config/game_config.json` üzerinden `nlohmann::json` ile çalışma zamanında okunur.
- **Thread ve Log Mimarisi:** Arka plan kontrol iş parçacığı `std::thread` ile çalışır; paylaşılan durum verileri `std::mutex` ve `std::lock_guard` ile yarış durumlarına (`race condition`) karşı korunur ve kapanışta güvenli biçimde sonlandırılır. Tüm çalışma ve kapanış olayları `spdlog` ile `logs/game.log` dosyasına yazılır.
- **Varlıklar ve Yedekler:** Görsel/ses dosyaları `assets/` altında tutulur; derleme çıktıları `.gitignore` ile izleme dışı bırakılmıştır.

## Derleme ve Çalıştırma

cmake -B build && cmake --build build -j2
./build/Zemzem

## Mimari ve Gereksinim Özeti

- **Bellek Yönetimi:** `std::unique_ptr`, `std::shared_ptr` ve `std::weak_ptr` ile sahiplik ve gözlem yapısı kurulmuştur; manuel `new`/`delete` kullanılmamıştır.
- **Sınıf ve Modül Yapısı:** Başlıklar `include/` (`*.hpp`), kaynak kodlar `src/` (`*.cpp`) altında ayrılmıştır; bileşenler ve iş mantığı modüler biçimde düzenlenmiştir.
- **Çok İş Parçacıklı Yapı:** Arka plan iş parçacığı ve ortak durum erişimi `std::mutex` / `std::lock_guard` ile senkronize edilmiştir.
- **Loglama (`logs/`):** Çalışma zamanı olayları ve hata/uyarı kayıtları `config/logger_config.json` ayarına göre `logs/game.log` dosyasına yazılır.
- **Dış Yapılandırma (`config/`):** Ayarlar ve parametreler `config/game_config.json` üzerinden yönetilir.
