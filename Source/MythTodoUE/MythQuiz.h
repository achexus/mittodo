#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace Myth::Quiz {
struct FScene {
 const TCHAR* Topic;
 const TCHAR* Prompt;
 const TCHAR* Options[3];
 int Votes[3]; // Display position -> trait. Even scenes: class. Odd scenes: facet.
};
inline constexpr FScene Scenes[]={
 {TEXT("Yolculuk"),TEXT("Sis dağıldığında patika üçe ayrılıyor. İlk ne yaparsın?"),
  {TEXT("Haritadaki sırtları ufuk çizgisiyle eşleştiririm."),TEXT("Kısa bir keşif için ilk tepeye çıkarım."),TEXT("Herkesin yolda fark ettiği işaretleri birleştiririm.")},{0,1,2}},
 {TEXT("Sahne"),TEXT("Perde açılmak üzere. Başrolün sesi kısıldı. Planın ne?"),
  {TEXT("İlk sahneyi sessiz bir oyuna dönüştürürüm."),TEXT("Replikleri ekibe dağıtıp başrolün yükünü hafifletirim."),TEXT("Müziğin tonunu değiştirip sesine uygun bir ritim bulurum.")},{1,2,0}},
 {TEXT("Mahalle"),TEXT("Boş bir dükkân bir ay boyunca sizin. Nereden başlarsın?"),
  {TEXT("Komşuları bir araya getirip ihtiyaçlarını dinlerim."),TEXT("Bir ayın sonunda neyi başarmak istediğimizi çizerim."),TEXT("Tezgâhı kurup ilk atölyeyi açarım.")},{2,0,1}},
 {TEXT("Yarış"),TEXT("Kürek takımınız son virajda geriye düştü. Ne önerirsin?"),
  {TEXT("Kürekleri tek bir tempoda buluşturmayı."),TEXT("Virajın içinden kısa bir geçiş denemeyi."),TEXT("Yorulan arkadaşın yükünü paylaşmayı.")},{0,1,2}},
 {TEXT("Gece treni"),TEXT("Tren sabaha kadar küçük bir istasyonda bekleyecek. Ne yaparsın?"),
  {TEXT("Bankları birleştirip rahat bir dinlenme alanı kurarım."),TEXT("Yolcularla tanışıp geceyi hikâye anlatarak geçiririm."),TEXT("Sabahki bağlantıları inceleyip yeni bir rota çıkarırım.")},{1,2,0}},
 {TEXT("Zaman kapsülü"),TEXT("Yüz yıl sonra açılacak kutuya ne bırakırsın?"),
  {TEXT("Mahallenin unutulmasın istediğim insanlarının hikâyelerini."),TEXT("Bir günün seslerinden bestelediğim kısa bir parçayı."),TEXT("Gelecekte birinin çözmesi için şifreli bir haritayı.")},{2,0,1}},
 {TEXT("Gökyüzü"),TEXT("Ekibin gece bir göktaşı yağmuru izleyecek. Hangi iş senin?"),
  {TEXT("Teleskobu kurup odak ayarını yapmak."),TEXT("İlk kez gelenlere gökyüzünü tanıtmak."),TEXT("En iyi görüş açısını ve saati hesaplamak.")},{1,2,0}},
 {TEXT("Şenlik"),TEXT("Yağmur açık hava şenliğini bastırdı. Hangi rolü alırsın?"),
  {TEXT("Herkesin kuru bir yere ulaştığından emin olurum."),TEXT("Yağmurun sesini gösterinin ritmine katarım."),TEXT("Boş bir pasaj bulup gösteriyi oraya taşırım.")},{2,0,1}},
 {TEXT("Kayıp sayfa"),TEXT("Bir seyir defterinin son sayfası eksik. İzini nasıl sürersin?"),
  {TEXT("Kalan tarihlerden geminin son durağını çıkarırım."),TEXT("Sayfaların cildini inceleyip kopan parçaları ararım."),TEXT("Limandaki denizcilerin anılarını toplarım.")},{0,1,2}},
 {TEXT("Ada"),TEXT("Bir adada kurulacak ilk yerleşime ne kazandırmak istersin?"),
  {TEXT("Yeni kıyılara ulaşacak hızlı bir keşif teknesi."),TEXT("Herkes için güvenli bir ortak erzak deposu."),TEXT("Gelgitin hareketiyle çalışan bir değirmen.")},{1,2,0}}
};
static_assert(UE_ARRAY_COUNT(Scenes)==10);
inline constexpr const TCHAR* Houses[]={TEXT("Helios"),TEXT("Atlas"),TEXT("Okyanus")};
inline constexpr const TCHAR* Parents[]={TEXT("Apollon"),TEXT("Athena"),TEXT("Zeus"),TEXT("Hephaistos"),TEXT("Ares"),TEXT("Demeter"),TEXT("Poseidon"),TEXT("Hermes"),TEXT("Hades")};
inline constexpr const TCHAR* ClassText[]={TEXT("İpuçlarını birleştirerek yön buluyorsun."),TEXT("İlk adımı atıp somut bir çözüm kuruyorsun."),TEXT("İnsanları dinleyip aralarında bağ kuruyorsun.")};
inline constexpr const TCHAR* ParentText[]={
 TEXT("Apollon gibi ritim ve uyum arıyorsun."),TEXT("Athena gibi fırsatı stratejiye dönüştürüyorsun."),TEXT("Zeus gibi topluluğun sorumluluğunu üstleniyorsun."),
 TEXT("Hephaistos gibi parçaları ustalıkla birleştiriyorsun."),TEXT("Ares gibi kritik anda öne çıkıyorsun."),TEXT("Demeter gibi ortak ihtiyaçları gözetiyorsun."),
 TEXT("Poseidon gibi akıntıyı okuyup ona ayak uyduruyorsun."),TEXT("Hermes gibi hızla yeni yollar buluyorsun."),TEXT("Hades gibi sana emanet edileni koruyorsun.")};
struct FVote { int Trait=0, First=0, Total=0; bool Tied=false; };
struct FResult { FVote House,Facet; int Parent()const{return House.Trait*3+Facet.Trait;} };
inline bool Valid(const FString& A){
 if(A.Len()!=10)return false;
 for(TCHAR Ch:A)if(Ch<'0'||Ch>'2')return false;
 return true;
}
inline FVote Decide(const FString& A,int Start){
 int Counts[3]={};
 for(int I=Start;I<10;I+=2)++Counts[Scenes[I].Votes[A[I]-'0']];
 // Strict comparison keeps the earliest choice among tied leaders, even after a singleton.
 FVote V;
 for(int I=Start;I<10;I+=2){
  int K=Scenes[I].Votes[A[I]-'0'];
  if(Counts[K]>V.Total)V={K,I,Counts[K],false};
 }
 V.Tied=V.Total==2;
 return V;
}
inline FResult Score(const FString& A){check(Valid(A));return {Decide(A,0),Decide(A,1)};}
inline bool Save(const FString& Path,const FString& A){
 if(!Valid(A))return false;
 FString Tmp=Path+TEXT(".tmp");
 return FFileHelper::SaveStringToFile(A,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&IFileManager::Get().Move(*Path,*Tmp,true);
}
inline bool Read(const FString& Path,FString& A){
 FString Raw;
 if(!FFileHelper::LoadFileToString(Raw,*Path)||!Valid(Raw.TrimStartAndEnd()))return false;
 A=Raw.TrimStartAndEnd();return true;
}
}
