# Bağlantı / Wiring (ESP32-C3 Super Mini)

| Pin | İşlev / Function | Not |
|-----|------------------|-----|
| GPIO3 | Paddle **dit** | paddle ortak ucu GND'ye; dahili pull-up kullanılır |
| GPIO4 | Paddle **dah** | aynı |
| GPIO5 | **Telsiz key çıkışı** | transistör üzerinden (aşağıya bak) |
| GPIO6 | Yedek (ikinci çıkış) | şimdilik kullanılmıyor |
| GPIO7 | **Sidetone** (PWM) | RC filtre + kulaklık/hoparlör |
| GPIO8 | Yerleşik LED | tuşla birlikte yanar; PC bağlı değilken yanıp söner |
| GPIO9 | BOOT düğmesi | çalışırken 5 sn basılı tut: WiFi adı/şifresi sıfırlanır |

GPIO2, GPIO8 ve GPIO9 strapping pinleridir; sinyal için kullanılmaz.

## Paddle

Kuru kontak: dit ucu → GPIO3, dah ucu → GPIO4, ortak uç → GND. Harici devre gerekmez.
Uzun kablolarda GPIO ile GND arasına 10 nF konabilir.

## Telsiz key çıkışı

GPIO'yu telsizin key hattına **doğrudan bağlama**: telsizin key hattı 3.3 V'tan yüksek
olabilir ve ESP32 pini buna dayanmaz. Tek transistör yeterli:

```
GPIO5 ──[ 1 kΩ ]──┬── B  NPN (BC547 / 2N2222)
                  │      C ──── jak ucu (tip)  ── telsiz KEY
                [100 kΩ]  E ──── GND ─────────── jak gövdesi (sleeve) / telsiz GND
                  │
                 GND
```

100 kΩ, ESP açılırken/resetlenirken transistörün istemeden iletime geçmesini önler.
Telsiz ile ESP'nin toprağını ayırmak istersen transistör yerine bir optokuplör (PC817:
GPIO5 → 330 Ω → LED → GND; çıkış tarafı key ucu ile gövde arasına) kullan.
Telsiz yakınında RF girişimi olursa kablolara ferrit ve key hattına 10 nF ekle.
Çıkış seviyesi arayüzden değiştirilebilir (varsayılan: key basılı = HIGH).

## Sidetone

Çıkış kare dalgadır (10 bit PWM, frekansı ayarlanabilir, yumuşak giriş/çıkışlı).
Tiz buzzer sesini azaltmak için iki kademeli RC alçak geçiren filtre kullan:

```
GPIO7 ──[ 1 kΩ ]──┬──[ 1 kΩ ]──┬──[ 10 µF ]── kulaklık (tip) ... GND (sleeve)
                  │            │
               [100 nF]     [100 nF]
                  │            │
                 GND          GND
```

* Kulaklık için bu yeterli. Ses seviyesini arayüzden ayarla.
* Küçük hoparlör için PAM8302 gibi bir amfi modülünün girişine bağla.
* Piezo buzzer kullanma: rezonans frekansı yüksek ve tizdir.
* 500-700 Hz arası çoğu kişiye en rahat gelen aralıktır.

## Güç

USB-C'den 5 V. Pil ile çalıştıracaksan 3.3 V pinine 3.0-3.6 V ver; BLE + WiFi birlikte
çalıştığı için akım çekimi yüksektir (~100 mA).
