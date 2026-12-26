# MorseKey

ESP32-C3 ile **mors maniple → Bluetooth klavye** köprüsü ve **telefondan telsize mors gönderici**.

*English summary at the bottom.*

## Ne yapar?

* Iambic (A/B) veya düz tuş (straight) paddle'ını okur, mors kodunu harfe çevirir ve
  **BLE klavye** olarak bilgisayara (veya telefona) yazar.
* Cihaz bir **WiFi erişim noktası** açar; telefonla `http://192.168.4.1` adresine girip
  * canlı çözülen metni görürsün,
  * hazır veya serbest **mors mesajı** gönderirsin; mesaj **GPIO çıkışından** telsizinin key girişine gider,
  * tüm ayarları (hız, mod, sidetone frekansı, klavye düzeni, Türkçe karakterler...) yaparsın.
* Sidetone frekansı ve seviyesi ayarlanabilir, yumuşak giriş/çıkışlıdır.
* Tarayıcıdan **web flasher** ile yüklenir, derleme gerekmez.

## Hızlı başlangıç

1. Web flasher sayfasını aç (Chrome/Edge): <https://hcemreyilmaz.github.io/MorseKey/>
2. ESP32-C3'ü USB ile tak, "Bağla ve yükle"ye bas.
3. Telefonda WiFi `MorseKey-XXXX` (şifre `morsekey1`) → tarayıcıda `http://192.168.4.1`.
4. Bilgisayarda Bluetooth ayarlarından **MorseKey** klavyesini eşleştir.
5. Arayüzde **PC klavye düzenini** seç (Türkçe Q / Türkçe F / ABD) ve "Klavye testi"ne bas.

Bağlantılar için [docs/wiring.md](docs/wiring.md).

## Klavye düzeni neden seçilir?

Bluetooth klavye karakter değil **tuş konumu** gönderir; harfi bilgisayardaki aktif düzen üretir.
Cihaz bu düzeni öğrenemez, bu yüzden sen seçersin. En belirgin fark: Türkçe Q'da noktalı `i`
ABD'deki `'` tuşundadır. Düzen yanlışsa harfler bozuk çıkar. Windows'ta Caps Lock açıksa cihaz
bunu algılayıp harf boyunu düzeltir.

| Düzen | Durum |
|-------|-------|
| ABD (US) | Test edildi (birim testleri) |
| Türkçe Q | Harfler ve noktalama X11 keymap'ine göre doğrulandı; `"` bilerek yok |
| Türkçe F | Harfler doğru; **noktalama işaretleri donanımda doğrulanmadı** (klavye testiyle kontrol et) |

## Türkçe karakterler

Mors için Türkçe harflere dair **resmi bir standart yok**. Ç, Ö ve Ü başka dillerden bilinen
kodları kullanır, Ğ ve Ş için yaygın kullanılan kodlar varsayılan gelir, İ atanmamıştır.
Varsayılan olarak kapalıdır; açınca kodları arayüzden düzenleyebilirsin.
Kapalıyken gönderilen mesajda Ç→C, Ğ→G, İ→I, Ö→O, Ş→S, Ü→U yapılır.

## Mors özellikleri

* Prosign'lar: `<AR>` `<SK>` `<BT>` `<KN>` `<AS>` `<SOS>` `<BK>` `<VE>` `<CL>`
* Alınan `.-.-` (AA) → Enter, 8 nokta (hata) → Backspace
* `{CALL}` mesajlarda çağrı işaretinle değişir
* Farnsworth tarzı harf/kelime boşluğu (öğrenme için)

## Keyer davranışı

* **Iambic A:** Eleman çalarken ve ardındaki boşluk boyunca iki paddle da sürekli izlenir; karar
  boşluk bitince verilir. Karşı paddle bu sürede bir an bile basıldıysa (sonra bırakılsa da)
  karşı eleman gider; yalnız aynı paddle basılı kaldıysa aynı eleman tekrar eder; hiçbiri
  basılmadıysa keyer susar. İkisi de basılıysa dit/dah sırayla gider. QMX'in Iambic A'sı gibi.
* **Iambic B:** A'nın aynısı; ek olarak eleman sırasında iki paddle birlikte basılıp (squeeze)
  bırakıldıysa sonda bir karşıt eleman daha gider. QMX'in Iambic B'si gibi.
* **Aynı paddle istisnası:** Tek dit verirken parmak genelde dit süresinden biraz uzun basılı
  kalır; bu yüzden aynı paddle için ya boşluk sonunda hâlâ basılı olması ya da bırakılıp yeniden
  basılması gerekir. Aksi halde her tek dit iki dit olurdu.
* **Ritim:** Zamanlar ilk elemandan itibaren planlanır; WiFi/BLE keyer'ı birkaç ms geciktirse
  de sonraki elemanlar kaymaz.
* **Debounce:** Kontak değişimi anında kabul edilir, sonraki 5 ms'deki sıçramalar yok sayılır.
  Bir basışın "yeni" sayılması için paddle'ın en az çeyrek dit (en az 8 ms) açık kalmış olması
  gerekir; bu, sıçramaların fazladan eleman üretmesini önler.

## Geliştirme

```bash
./tools/run_host_tests.sh        # keyer, decoder, player, klavye eşleşmeleri (g++ yeter)
pip install platformio
pio run                          # firmware (web/index.html otomatik gömülür)
pio run -t upload
```

Depo düzeni: `lib/morsecore` donanımdan bağımsız çekirdek (testli), `src` firmware,
`web/index.html` arayüz, `flasher` web flasher sayfası, `.github/workflows` CI + Pages.

Önemli sürümler: `espressif32@6.9.0` (Arduino-ESP32 2.0.17) ve `NimBLE-Arduino@^1.4.1`.
Arduino-ESP32 3.x ve NimBLE-Arduino 2.x ile **denenmedi**.

### GitHub Pages

Depo ayarlarında *Pages → Source: GitHub Actions* seç. `main`'e her push'ta firmware derlenir
ve `https://<kullanıcı>.github.io/<depo>/` altında web flasher yayınlanır.

## Donanım test durumu

| Özellik | Durum |
|---------|-------|
| WiFi AP + web arayüzü | Donanımda çalıştı |
| BLE klavye eşleşmesi | Donanımda çalıştı |
| Klavye testi (düzen eşleşmesi) | Donanımda başarılı |
| Elle mors girişi (manuel deneme) | Donanımda çalıştı |
| Iambic paddle (A/B) | Henüz bağlanmadı |
| Sidetone ses çıkışı | Henüz bağlanmadı |
| Telsiz key çıkışı | Henüz bağlanmadı |

## Bilinen sınırlar

* Zamanlama FreeRTOS görevinde (1 ms) yapılır; WiFi/BLE yoğunken birkaç ms sapma olabilir.
* Web arayüzü canlı metni 250 ms aralıkla yoklar (WebSocket yok).
* Telsize ikinci (dah) kanal çıkışı henüz yok; tek hat ve cihaz kendi zamanlamasını üretir.
* ESP32-C3 yalnızca BLE destekler (klasik Bluetooth yok); çok eski PC'lerde eşleşme sorunlu olabilir.

## English summary

MorseKey turns an ESP32-C3 into an iambic/straight paddle decoder that types over a BLE
keyboard, with a WiFi access-point web UI for settings, live decoded text and an automatic
morse sender that keys a radio through a GPIO. Flash it from the browser (web flasher at
<https://hcemreyilmaz.github.io/MorseKey/>), join the `MorseKey-XXXX` WiFi (password `morsekey1`), open `http://192.168.4.1`.
Choose the PC keyboard layout (US, Turkish Q, Turkish F) in the UI because a BLE keyboard
cannot detect it. License: MIT.
