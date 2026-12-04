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
