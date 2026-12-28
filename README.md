# Göz Kırp

Windows 10 ve 11 için küçük, Türkçe bir göz kırpma ve ekran molası hatırlatıcısı. Kurulum gerektirmez. Kamera, internet bağlantısı ve kullanıcı hesabı kullanmaz.

**[Windows x64 için indir](https://github.com/Saygilabs/goz-kirp/releases/latest/download/GozKirp.exe)** · [Sürüm ve SHA-256](https://github.com/Saygilabs/goz-kirp/releases/latest)

## Nasıl çalışır?

1. `GozKirp.exe` dosyasını aç. Ekranın ortasında küçük bir göz iki kez kırpıp kaybolur. Varsayılan aralık 10 saniyedir. Göz yaklaşık 1,3 saniye görünür.
2. Yazmaya veya tıklamaya devam edebilirsin. Varsayılan ayarlarda göz ve mola kartı odağı almaz, tıklamalar arkadaki pencereye geçer.
3. Her 20 dakikada bir sağ altta 20 saniyelik bir mola kartı belirir. Bu sırada göz animasyonu bekler. Uzağa bak, süre dolunca kart kendiliğinden kapanır.

<img src="mola.png" width="384" alt="Göz molası kartında 14 saniye kaldı. Yaklaşık 6 metre uzağa bak, gözlerini sıkmadan tamamen kapatıp aç ve ekranı göz hizanın biraz altına yerleştir.">

## Ayarlar ve çıkış

Windows saatinin yanındaki **göz simgesine** tıkla. Simge gizliyse önce **^** okunu aç. Ekranın ortasındaki göze tıklaman gerekmez.

| Seçenek | İşlev |
| --- | --- |
| Göz kırpma aralığı | 5, 10, 15, 30 veya 60 saniye |
| Şimdi 20 saniye mola ver | Geri sayımı hemen başlatır. Mola sırasında aynı menüden bitirebilirsin. |
| 20 dakikada bir göz molası | Otomatik molaları açar veya kapatır. Göz kırpma devam eder. |
| Gözü ekranın ortasında göster | İşareti kaldırınca göz sağ alta geçer. |
| Yalnızca hatırlatırken göster | İşareti kaldırınca göz sürekli görünür. |
| Tıklamaları arkaya geçir | İşareti kaldırınca gözün kendisine sağ tıklayarak da menüyü açabilirsin. |
| Duraklat ve gizle | Tüm hatırlatmaları durdurur. Devam edince mola süresi yeniden başlar. |
| Tamamen kapat | Uygulamadan çıkar. Tekrar açmak için dosyayı çalıştır. |

Ayarlar geçerli oturum için tutulur. Uygulama Windows başlangıcına eklenmez. Ana ekranda çalışır. Özel tam ekran kullanan oyunlar ve güvenli Windows ekranları hatırlatıcıyı kapatabilir.

## Kaynaktan derleme

64 bit Windows üzerinde PowerShell, MSYS2 UCRT64 GCC ve GNU windres gerekir. `gcc` ve `windres` komutlarının PATH içinde olduğundan emin ol. Depo klasöründe çalıştır.

```powershell
.\build.ps1 -Test
```

Çıktı `build\GozKirp.exe` dosyasıdır. Otomatik test için Windows masaüstü ve bildirim alanı açık olmalı. Test, pencere konumunu, tıklama geçişini, animasyonu, hızlandırılmış mola süresini, duraklatmayı ve çıkışı denetler. Sadece derlemek için `.\build.ps1` yeterlidir.

Yayımlanan dosya dijital olarak imzalanmamıştır. İndirdiğin dosyanın SHA-256 özetini sürüm sayfasındaki değerle karşılaştırabilirsin.

```powershell
Get-FileHash .\GozKirp.exe -Algorithm SHA256
```

## Hatırlatmalar hakkında

Göz Kırp zamanlayıcı kullanır. Gözlerini veya ekrana bakma süreni ölçmez. Göz kırpma aralığı bir arayüz tercihidir. Uygulama tıbbi tanı veya tedavi sağlamaz.

[American Optometric Association • Göz kırpma ve ekran molaları](https://www.aoa.org/news/clinical-eye-care/health-and-wellness/the-benefits-of-blinking) · [NHS • Ekran konumu ve göz kuruluğu](https://www.nhs.uk/symptoms/dry-eyes/)
