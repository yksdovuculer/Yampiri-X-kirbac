# Yampiri

Windows masaüstünde yan yan gezen piksel yengeç. Görev çubuğunda yürür, pencerelere ve yazı satırlarına tırmanır, uyur, el sallar, fareyle fırlatılır.

![Yampiri dururken, yürürken, el sallarken, sevinirken ve uyurken](docs/yampiri.png)

Yampiri yerine Ferris, Claude Code ve Tux'un da aralarında olduğu on maskottan biri ya da kendi çizdiğin resim gezebilir.

Saf C ve Win32 ile yazıldı. Tek exe, yaklaşık 98 KB. Ölçülen kullanım: 1,6 MB özel bellek, gezerken tek çekirdeğin yaklaşık %0,4'ü.

## İndir

[Releases](https://github.com/yksdovuculer/Yampiri-X-kirbac/releases/latest) sayfasından `Yampiri-...zip` dosyasını indir, bir klasöre çıkar, `Yampiri.exe`'yi çalıştır. Kurulum yoktur. 64 bit Windows 10 ve 11 içindir.

Exe imzalı olmadığı için Windows ilk açılışta SmartScreen uyarısı gösterebilir.

## Kullanım

| | |
| --- | --- |
| Tıkla | Sevinir |
| Sürükle, bırak | Taşır; hızlı bırakırsan fırlar |
| Sağ tıkla | Ayarlar, kırbaç, uyut, gizle, çıkış |
| Tray simgesine tıkla | Ayarlar |

Ayarlardan karakter, boyut, hız, tırmanma ve tam ekranda gizlenme seçilir. Ayarlar exe'nin yanındaki `yampiri.ini` dosyasında durur. Aynı pencereden masaüstüne kısayol koyabilir, Windows açılınca kendiliğinden başlamasını da sağlayabilirsin; ikisi de varsayılan olarak kapalıdır ve yalnızca `Yampiri.lnk` kısayolunu ekleyip siler.

Pet, tırmanacağı ya da kırbaçlayacağı yeri bulmak için ekrandan dar bir sütun okuyup kenar ve yazı arar. Görüntü bellekten çıkmaz, program internete bağlanmaz.

## Karakterler

Yampiri dışında on maskot seçilebilir. Hepsi gezer, tırmanır, uyur ve kırbaca tepki verir. Çoğunun arada yaptığı kendine özgü bir işi de var:

![On maskot: her biri dururken, bir şey yaparken ve kızgınken](docs/maskotlar.png)

| Maskot | Ne yapar |
| --- | --- |
| Ferris (Rust) | El sallar, kıskaçlarını açıp kapatır |
| Claude Code | Laptopunu çıkarıp kod yazar |
| Java Duke | Mola verip kahve içer |
| elePHPant | Hortumuyla su püskürtür |
| Go Gopher | Topraktan havuç çıkarır |
| Tux | Terminal açar |
| GIMP (Wilber) | Tuvalini çıkarıp resim yapar |
| BSD Daemon | Havada üç top çevirir |
| Godot | Platformda top sektirir |
| OpenBSD (Puffy) | Yüzerek dolaşır, kabarcık çıkarır, kızınca şişer |

## Kırbaç

Sağ tık menüsünden "Kırbacı çıkar"ı seç. Sapı tutup savurunca ucu şaklar. Pete hızla değerse pet ya sinirlenip birkaç saniye sağa sola koşar ya da korkup kırbaçtan uzağa kaçar. Kırbaç ortadayken pet arada tedirgin olur ve uyumaz. Tux kaçmaz: terminal açıp bir komut yazar ve kırbacı ortadan kaldırır.

Kırbacı pete de verebilirsin: menüden "Kırbacı ona ver"i seç ya da sapı petin üstüne götürüp kısa bir süre durduktan sonra bırak. Pet gezerken çevresindeki yazıları ve kenarları kırbaçlar. Bu yalnızca görseldir, yazılara dokunmaz. Geri almak için sapı tutup çek.

Sapa sağ tıklayınca imleci takip etme, şaklama sesi, uzunluk ve kaldırma seçenekleri gelir. Takip açıkken sapa sol tıklamak takibi bırakır.

## Kendi karakterin

Saydam arka planlı PNG'ni `sprites` klasörüne `idle.png` adıyla koy ve ayarlardan "Kendi resmim" kartını seç. Animasyon ve diğer durumlar [sprites/OKUBENI.txt](sprites/OKUBENI.txt) dosyasında anlatılır, örnek kareler [sprites/ornek](sprites/ornek) klasöründedir.

## Kaynaktan derleme

Visual Studio 2022 veya Build Tools ("C++ ile masaüstü geliştirme") gerekir:

```
.\build.bat
```

Her gönderimi [GitHub Actions](.github/workflows/build.yml) derler; çıktı o çalışmanın sayfasında `Yampiri` adıyla bulunur. `v1.2.3` biçiminde bir etiket gönderilince derleme Releases sayfasında yayımlanır.

## Katkıda bulunanlar

- [Vanti-png](https://github.com/Vanti-png): Yampiri
- [MacDuff55](https://github.com/MacDuff55): kırbaç (fizik, şaklama ve ses)

## Lisans

Telif hakkı © 2026 Vanti-png. [GNU GPL v3 veya sonrası](LICENSE) ile lisanslıdır. Program garantisizdir.

Kırbaç, [MacDuff55/kirbac](https://github.com/MacDuff55/kirbac) projesinden C'ye uyarlandı. Şaklama sesi de o projedendir. Kırbaç kodu ve sesi © 2026 MacDuff55, [GNU GPL v3](LICENSE).

Karakterler:

- **Yampiri** bu projenin özgün karakteridir.

Diğer maskotlar sahiplerinin karakterleridir; buradakiler onların piksel hayran çizimleridir ve GPL kapsamında değildir. Proje bu toplulukların hiçbiriyle bağlantılı değildir.

- **Ferris** Karen Rustad Tölva'nın çizimidir, CC0.
- **Claude Code maskotu** Anthropic'in karakteridir ve GPL kapsamında değildir. Bu bağımsız, kâr amacı gütmeyen bir hayran projesidir; Anthropic ile bağlantısı yoktur.
- **Duke**, Java'nın maskotu. Joe Palrang tasarladı; Sun Microsystems 2006'da BSD lisansıyla açtı.
- **elePHPant**, PHP'nin maskotu. Vincent Pontier (Elroubio) tasarladı.
- **Go Gopher**, Renee French'in tasarımıdır, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Tux**, Linux'un maskotu. Larry Ewing GIMP ile çizdi.
- **Wilber**, GIMP'in maskotu. Tuomas Kuosmanen (tigert) tasarladı.
- **BSD Daemon**: BSD Daemon Copyright 1988 by Marshall Kirk McKusick. All Rights Reserved.
- **Godot logosu** Andrea Calabró'nun tasarımıdır, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Puffy**, OpenBSD projesinin maskotu.
