﻿# MythTodo UE

Windows x64 ve Unreal Engine 5.7 için Slate tabanlı yerel görev listesi. Derledikten sonra `UnrealEditor.exe "C:\Projeler\MythTodoUE\MythTodoUE.uproject" -game` komutunu kendi proje yolunuzla çalıştırın.

Yeni görev için Ctrl+N, kaydetmek için Ctrl+S, düzenlemeyi iptal etmek için Esc kullanın. Soldaki daire tamamlanma durumunu değiştirir. Silme için aynı düğmeye iki kere basın. Ctrl+F ile başlık ve notlarda arayın. Aramayı Temizle ile sıfırlayın. Düzenleme taslağı görev ekranı açılınca geri yüklenir. Tek pencere kullanın.

Görevler Saved/Tasks.json dosyasındadır. Godot ve web kayıtlarından bağımsızdır. Saved dizinini silmeyin.

## Geliştirme
UE 5.7, MSVC 14.44, Windows SDK 10.0.22621 ve .NET Framework SDK ile MythTodoUEEditor Win64 Development hedefini derleyin. Yerel AutoSDK kullanılıyorsa UE_SDKS_ROOT ayarlanmalıdır. Uygulama oyun modunda çalışır. Editördeki boş başlangıç haritası arayüzü göstermez.

    UnrealEditor.exe "MythTodoUE.uproject" -game -windowed -ResX=1280 -ResY=760 -NoLiveCoding

-MythPreview örnek verilerle çalışır. -MythExit önizlemeyi çekimlerden sonra kapatır. -MythTest geçici dosyada görev işlemlerini sınar. Sonuç Saved/Logs/MythTodoUE.log içinde MYTH_TEST satırındadır.

## Titan profili
İlk açılışta 10 senaryo gösterilir. Fare veya 1, 2 ve 3 ile seçim yapılır. Enter ilerler, sol ok önceki soruya döner. Sonuçtan da geri dönülebilir. Kaydet ve görevlere geç ile yanıtlar Saved/Answers.v1 dosyasına yazılır. Profil düğmesi sağ üstte sınıf ve ebeveyn adını taşır. Yeni testten vazgeçmek kayıtlı sonucu korur. Yarım bırakılmış testin ilerlemesi kaydedilmez.

1, 3, 5, 7, 9. sorular sınıfı belirler. 2, 4, 6, 8, 10. sorular uyum ve ustalık, strateji ve hamle, koruma ve sorumluluk arasından yönelimi seçer. Her eksende en çok oy kazanır. Eşitlikte iki liderden daha önce seçilen kazanır. Bu nedenle ilk sorular eşitliklerde daha etkilidir. Eşit oranlar bütün olası diziler eşit ağırlıkla sayıldığında geçerlidir. Yanıtların saklandığı sürümün soru sırası değişirse kayıt biçimini de sürümleyin.

-MythPreview -MythTest seçenekleri birlikte kullanıldığında geçici kayıtla görev ve profil akışları denenir. Üretim puanlaması tüm 59049 dizi üzerinden doğrulanır. Saved/QuizReport.txt ve Saved/Logs/MythTodoUE.log sonuçları içerir. Saved altında Exterior, Hall, Sun, Earth, Sea, Books, Village, Home ve Inside adlı dokuz oyun kamerası görüntüsü otomatik çekilir.

## Kale ve çalışma
Profili kaydettikten sonra kale açılır. Alt+1 kale, Alt+2 görevler, Alt+3 kütüphane, Alt+4 odak odası açar. Görev düzenlerken değişikliklerini kaydet veya iptal et. Göreve bağlı bir oturum için açık görevi seçip “Bu göreve odaklan” düğmesini kullan. Bağımsız oturum için odak odasında bir konu gir.

Pomodoro 25 dakikalık çalışmayı otomatik kaydeder ve 5 dakikalık molaya geçer. Yeni tur elle başlatılır. Erken bitirilen çalışmalar geçen tam saniyelerle kaydedilir. Duraklama ve mola süreleri çalışma toplamına eklenmez. Kronometreyi Bitir ve kaydet ile sonlandır. Odalar arasında sayacın durumu korunur. Yarım oturum yeniden açılışta duraklatılmış olarak geri yüklenir. Ani kapanışta son birkaç saniye kaybolabilir.

Kütüphanede konu adına tıklamak geçmişi süzer ve toplamı gösterir. Tekrar çalış son konu ve görev adını kullanır. Görev adı oturum anındaki haliyle saklanır. Görevi yeniden adlandırmak veya silmek geçmişi değiştirmez. Geçmiş Saved/Study.json dosyasındadır. Çalışma, profil ve görev kayıtlarını korumak için Saved klasörünü yedekle.

Kale Walk.h içinde çalışma anında Unreal bileşenleri ve instanced static mesh ile kurulur. Editörde Entry haritasını açınca boş görünür. Projeyi -game ile çalıştırın. Kütüphane ve odak menülerindeki iki görsel Content altındadır. Kaynak paketiyle çalışan geliştiriciler Content klasörünü proje kökünde tutmalıdır. STUDY_TEST satırı zaman simülasyonunun ve geçici dosya testlerinin sonucudur.


## Birinci şahıs kale
İlk profilden sonra ana kapının karşısındasın. W, A, S, D ile yürü. Shift ile koş. Fareyle bakmak için pencereye tıkla. Esc fareyi bırakır. Ok tuşları da bakış yönünü değiştirir. Tab görev menüsünü açar. Kaydedilmemiş değişiklikleri kaydet veya iptal et, sonra Tab veya Kale ile aynı noktaya dön. Sağ üstteki profil düğmesine menüden ulaşılır.

Kapıdan düz ilerle. Soldaki ilk sınıf altın güneş (Helios), ikincisi mavi dalga (Okyanus). Sağdaki ilk sınıf yeşil dağ (Atlas), ikincisi açık kitap (Kütüphane). Sınıflarda E odak ekranını, kitaplıkta E kütüphaneyi açar.

Dışarıda ana yolun iki yanında sekiz, yolun sonunda bir ev var. Apollon lir, Athena baykuş, Zeus şimşek, Hephaistos çekiç, Ares çapraz kılıç, Demeter başak, Poseidon üç dişli mızrak, Hermes kanatlı asa ve Hades anahtarla işaretlidir. Altın taşlı yola ve çerçeveye yaklaş. Ortadaki nişangâhı kapıya getirip E veya sol tık ile aç ve içeri yürü. Evinde E görevleri açar. Profilde ebeveyn değiştiğinde eski kapı kapanır ve ana girişe dönersin.

Sabit göz yüksekliği ve kat planındaki duvar, eşya ve kapı sınırlarıyla hareket edilir. Zıplama, kat değiştirme ve serbest uçuş yoktur. Oturum açılışında yeniden kapı önünden başlanır. WALK_TEST fiziksel yollar ve ev izinlerini, WALK_LINK profil ve menü geçişlerini sınar.


