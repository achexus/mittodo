#pragma once
#include "CoreMinimal.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
namespace Myth {
inline bool BackupDamaged(const FString& File){
 return IFileManager::Get().Copy(*(File+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".bak")),*File,false)==COPY_OK;
}
struct FSession {
 FString Subject,Task,Stamp;
 int32 Seconds=0;
 bool Pomodoro=false;
 FString Token;
};
struct FStudy {
 enum class EPhase {Idle,Work,Rest};
 EPhase Phase=EPhase::Idle;
 bool Paused=false, Pomodoro=true, Failed=false, Invalid=false;
 double Start=0, Bank=0;
 FString Subject,Task,File,Notice;
 TArray<FSession> History;
 bool Active() const{return Phase!=EPhase::Idle;}
 bool Rest() const{return Phase==EPhase::Rest;}
 double Elapsed(double Now)const{return Bank+(Paused?0.0:FMath::Max(0.0,Now-Start));}
 static FString Format(int Seconds){
  return FString::Printf(TEXT("%02d:%02d:%02d"),Seconds/3600,(Seconds/60)%60,Seconds%60);
 }
 FString Time(double Now)const{
  int32 Sec=Active()?FMath::FloorToInt(Elapsed(Now)):0;
  return Format(Pomodoro?FMath::Max(0,(Rest()?300:1500)-Sec):Sec);
 }
 bool Read(){
  if(!FPaths::FileExists(File))return true;
  FString Raw;
  TArray<TSharedPtr<FJsonValue>> Values;
  if(!FFileHelper::LoadFileToString(Raw,*File)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Values))return false;
  TArray<FSession> Rows;bool Damaged=false;
  for(const auto& V:Values){
   const TSharedPtr<FJsonObject>* O=nullptr;FSession S;
   if(!V->TryGetObject(O)||!(*O)->TryGetStringField(TEXT("subject"),S.Subject)||!(*O)->TryGetNumberField(TEXT("seconds"),S.Seconds)||S.Seconds<1){Damaged=true;continue;}
   (*O)->TryGetStringField(TEXT("token"),S.Token);
   Damaged|=!(*O)->TryGetStringField(TEXT("task"),S.Task);
   Damaged|=!(*O)->TryGetStringField(TEXT("stamp"),S.Stamp);
   Damaged|=!(*O)->TryGetBoolField(TEXT("pomo"),S.Pomodoro);
   Rows.Add(S);
  }
  if(Damaged&&!BackupDamaged(File))return false;
  History=MoveTemp(Rows);return true;
 }
 bool Write(){
  if(Invalid)return false;
  FString Raw;auto W=TJsonWriterFactory<>::Create(&Raw);W->WriteArrayStart();
  for(const FSession& S:History){
   W->WriteObjectStart();W->WriteValue(TEXT("token"),S.Token);W->WriteValue(TEXT("subject"),S.Subject);W->WriteValue(TEXT("task"),S.Task);
   W->WriteValue(TEXT("stamp"),S.Stamp);W->WriteValue(TEXT("seconds"),S.Seconds);W->WriteValue(TEXT("pomo"),S.Pomodoro);W->WriteObjectEnd();
  }
  W->WriteArrayEnd();FString Tmp=File+TEXT(".tmp");
  return W->Close()&&FFileHelper::SaveStringToFile(Raw,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&IFileManager::Get().Move(*File,*Tmp,true);
 }
 FString CheckFile,Token,Link;
 bool Checkpoint(double Clock){
  if(CheckFile.IsEmpty()||Invalid)return true;
  if(!Active())return !FPaths::FileExists(CheckFile)||IFileManager::Get().Delete(*CheckFile);
  FString Raw;
  auto W=TJsonWriterFactory<>::Create(&Raw);
  W->WriteObjectStart();W->WriteValue(TEXT("time"),Elapsed(Clock));W->WriteValue(TEXT("rest"),Rest());
  W->WriteValue(TEXT("pomo"),Pomodoro);W->WriteValue(TEXT("token"),Token);W->WriteValue(TEXT("link"),Link);
  W->WriteValue(TEXT("subject"),Subject);W->WriteValue(TEXT("task"),Task);W->WriteObjectEnd();
  FString Tmp=CheckFile+TEXT(".tmp");
  bool OK=W->Close()&&FFileHelper::SaveStringToFile(Raw,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&IFileManager::Get().Move(*CheckFile,*Tmp,true);
  if(!OK)Notice=TEXT("Oturum yedeği yazılamadı.");
  return OK;
 }
 bool Recover(){
  if(Invalid||!FPaths::FileExists(CheckFile))return false;
  FString Raw;TSharedPtr<FJsonObject> O;
  bool Break=false,ModeP=false;double Sec=0;FString Id,Sub,Name;
  if(!FFileHelper::LoadFileToString(Raw,*CheckFile)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),O)||!O.IsValid()
   ||!O->TryGetStringField(TEXT("token"),Id)||Id.IsEmpty()||!O->TryGetStringField(TEXT("subject"),Sub)||!O->TryGetStringField(TEXT("task"),Name)
   ||!O->TryGetBoolField(TEXT("pomo"),ModeP)||!O->TryGetBoolField(TEXT("rest"),Break)||!O->TryGetNumberField(TEXT("time"),Sec)||Sec<0||Sec>MAX_int32){
   if(!BackupDamaged(CheckFile))Invalid=true;
   return false;
  }
  if(!Break&&History.ContainsByPredicate([&](const FSession& Row){return Row.Token==Id;}))return false;
  Token=Id;Subject=Sub;Task=Name;Pomodoro=ModeP;Bank=Sec;Paused=true;
  O->TryGetStringField(TEXT("link"),Link);Phase=Break?EPhase::Rest:EPhase::Work;
  Notice=TEXT("Yarım oturum duraklatılmış olarak kurtarıldı.");return true;
 }
 void Begin(double Now){
  if(Active()||Invalid)return;
  Subject.TrimStartAndEndInline();
  if(Subject.IsEmpty())Subject=Task.IsEmpty()?TEXT("Serbest çalışma"):Task;
  Phase=EPhase::Work;Start=Now;Bank=0;Paused=Failed=false;Notice.Empty();Token=FGuid::NewGuid().ToString();Checkpoint(Now);
 }
 void Finish(double Now){
  if(!Active())return;
  if(Rest()){Phase=EPhase::Idle;Paused=false;Notice=TEXT("Mola bitti. Yeni bir oturum başlatabilirsin.");Checkpoint(Now);return;}
  double T=Elapsed(Now);
  bool Full=Pomodoro&&T>=1500;
  int Seconds=Full?1500:FMath::FloorToInt(T);
  if(Seconds>0){
   auto Stamp=FDateTime::Now()-FTimespan::FromSeconds(Full?T-1500:0);
   History.Insert(FSession{Subject,Task,Stamp.ToString(TEXT("%d.%m.%Y   %H:%M")),Seconds,Pomodoro,Token},0);
   if(!Write()){History.RemoveAt(0);Bank=T;Paused=Failed=true;Notice=TEXT("Kayıt başarısız. Yeniden dene.");Checkpoint(Now);return;}
  }
  Paused=Failed=false;Bank=0;
  if(Full&&T<1800){Phase=EPhase::Rest;Start=Now-(T-1500);Notice=TEXT("25 dakika kaydedildi. Mola başladı.");}
  else{Phase=EPhase::Idle;Notice=Seconds?Format(Seconds)+TEXT(" kütüphaneye kaydedildi."):TEXT("Bir saniyeden kısa oturum kaydedilmedi.");}
  Checkpoint(Now);
 }
 bool Update(double Now){
  if(!Active()||Paused||!Pomodoro||Elapsed(Now)<(Rest()?300:1500))return false;
  Finish(Now);return true;
 }
 void Pause(double Now){
  if(!Active()||Failed||Update(Now))return;
  if(!Paused)Bank=Elapsed(Now);else Start=Now;
  Paused=!Paused;Checkpoint(Now);
 }
};
}
