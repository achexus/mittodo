#include "CoreMinimal.h"
#include "QuizChecks.h"
#include "Study.h"
#include "Walk.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace Myth {
struct FItem {
 FString Name, Notes;
 bool Done=false, Star=false;
 FString Id=FGuid::NewGuid().ToString();
};
struct FList {
 TArray<FItem> Items;
 FString File=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Tasks.json"));
 bool Read(bool AllowBlank=false){
  if(!FPaths::FileExists(File)) return true;
  FString Raw;
  TArray<TSharedPtr<FJsonValue>> Values;
  if(!FFileHelper::LoadFileToString(Raw,*File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Values)) return false;
  TArray<FItem> Parsed;bool Damaged=false;int Index=0;
  for(auto V:Values){
   const TSharedPtr<FJsonObject>* Obj=nullptr;
   FItem T;
   ++Index;
   if(!V->TryGetObject(Obj)||!(*Obj)->TryGetStringField(TEXT("name"),T.Name)||(!AllowBlank&&T.Name.TrimStartAndEnd().IsEmpty())){Damaged=true;continue;}
   Damaged|=!(*Obj)->TryGetStringField(TEXT("notes"),T.Notes);
   Damaged|=!(*Obj)->TryGetBoolField(TEXT("done"),T.Done);
   Damaged|=!(*Obj)->TryGetBoolField(TEXT("star"),T.Star);
   if(!(*Obj)->TryGetStringField(TEXT("id"),T.Id)||T.Id.IsEmpty())T.Id=FString::Printf(TEXT("old-%d-%u"),Index,FCrc::StrCrc32(*T.Name));
   Parsed.Add(T);
  }
  if(Damaged&&!BackupDamaged(File))return false;
  Items=MoveTemp(Parsed);
  return true;
 }
 bool Write(){
  FString Raw;
  auto W=TJsonWriterFactory<>::Create(&Raw);
  W->WriteArrayStart();
  for(const auto& T:Items){
   W->WriteObjectStart();
   W->WriteValue(TEXT("id"),T.Id);W->WriteValue(TEXT("name"),T.Name); W->WriteValue(TEXT("notes"),T.Notes);
   W->WriteValue(TEXT("done"),T.Done); W->WriteValue(TEXT("star"),T.Star);
   W->WriteObjectEnd();
  }
  W->WriteArrayEnd();
  FString Tmp=File+TEXT(".tmp");
  return W->Close() && FFileHelper::SaveStringToFile(Raw,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && IFileManager::Get().Move(*File,*Tmp,true);
 }
};
}
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SWindow.h"
namespace Myth {
static FLinearColor C(const TCHAR* Hex){return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));}
static FText Txt(const FString& V){return FText::FromString(V);}
static FSlateFontInfo Font(int32 Size,bool Bold=false){return FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",Size);}
const auto Ink=C(TEXT("192E3E")), Muted=C(TEXT("627585")), Green=C(TEXT("00765F")), White=FLinearColor::White, Red=C(TEXT("B53A35"));
using Widget=TSharedRef<SWidget>;
class SDesk : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SDesk){} SLATE_END_ARGS()
 FList Data;
 int32 Mode=0, Selected=-1;
 bool Dirty=false,Confirm=false,Locked=false;
 FItem Draft;
 FString Message;
 TSharedPtr<SEditableTextBox> NameBox;
 using FRowID=TSharedPtr<int32>;
 TSharedPtr<SListView<FRowID>> Rows;
 TArray<FRowID> VisibleTasks;
 TSharedPtr<SEditableTextBox> SearchBox;
 FString Query;
 static FString Fold(FString S){
  return S.Replace(TEXT("İ"),TEXT("i"),ESearchCase::CaseSensitive).Replace(TEXT("I"),TEXT("i"),ESearchCase::CaseSensitive)
   .Replace(TEXT("ı"),TEXT("i"),ESearchCase::CaseSensitive).Replace(TEXT("Ğ"),TEXT("ğ")).Replace(TEXT("Ş"),TEXT("ş"))
   .Replace(TEXT("Ö"),TEXT("ö")).Replace(TEXT("Ü"),TEXT("ü")).Replace(TEXT("Ç"),TEXT("ç")).ToLower();
 }
 void Filter(){
  VisibleTasks.Reset();
  FString Key=Fold(Query.TrimStartAndEnd());
  for(int I=0;I<Data.Items.Num();I++){
   const auto& T=Data.Items[I];
   if(Matches(I,Mode)&&(Key.IsEmpty()||Fold(T.Name).Contains(Key)||Fold(T.Notes).Contains(Key)))VisibleTasks.Add(MakeShared<int32>(I));
  }
 }
 void Search(const FText& Value){
  Query=Value.ToString();Filter();
  if(Rows){Rows->SetScrollOffset(0);Rows->RequestListRefresh();}
 }
 FButtonStyle Buttons[6];
 FSlateRoundedBoxBrush Dot{White,6.5f};
 FSlateRoundedBoxBrush OpenRing{White,11.f,C(TEXT("90A5AC")),1.6f}, CompleteRing{Green,11.f}, Amber{C(TEXT("FFF1D6")),6.f};
 FEditableTextBoxStyle EditStyle;
 FSlateRoundedBoxBrush Sidebar{C(TEXT("F0F4F7")),0.f}, Paper{White,0.f}, Detail{C(TEXT("F8FAFB")),0.f}, Line{C(TEXT("DFE7EB")),0.f}, Active{C(TEXT("E0F4EC")),8.f};
 const FString Modes[4]={TEXT("Tüm görevler"),TEXT("Yapılacaklar"),TEXT("Önemli"),TEXT("Tamamlananlar")};
#include "QuizPanel.inl"
#include "Citadel.inl"
 void Construct(const FArguments&){
  FLinearColor Colors[]={FLinearColor::Transparent,Green,C(TEXT("D5EEE6")),White,C(TEXT("FFEAE7")),C(TEXT("E7EDF1"))};
  for(int i=0;i<6;++i){
   auto Hover=i==1?C(TEXT("00614F")):i==4?C(TEXT("FFD7D3")):C(TEXT("CDE7E3"));
   Buttons[i].SetNormal(FSlateRoundedBoxBrush(Colors[i],7.f)).SetHovered(FSlateRoundedBoxBrush(Hover,7.f)).SetPressed(FSlateRoundedBoxBrush(Hover,7.f)).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
  }
  Buttons[3].SetNormal(Amber);
  EditStyle=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
  auto Edge=FSlateRoundedBoxBrush(White,7.f,C(TEXT("CCD7DD")),1.f);
  EditStyle.SetBackgroundImageNormal(Edge).SetBackgroundImageHovered(Edge).SetBackgroundImageFocused(FSlateRoundedBoxBrush(White,7.f,Green,1.5f)).SetForegroundColor(Ink).SetFocusedForegroundColor(Ink).SetPadding(FMargin(10,9));
  if(FParse::Param(FCommandLine::Get(),TEXT("MythPreview"))){
   Data.File=FPaths::ProjectSavedDir()/TEXT("Preview.json");
   Data.Items={{TEXT("Haftalık planı gözden geçir"),TEXT("Öncelikleri belirle ve perşembe günkü toplantı için notları hazırla."),false,true},{TEXT("Kargoyu teslim al"),TEXT("Saat 18.00’den önce"),false,false},{TEXT("Diş hekiminden randevu al"),TEXT(""),false,true},{TEXT("Kitapları kütüphaneye bırak"),TEXT(""),false,false},{TEXT("Market alışverişi"),TEXT("Kahve, meyve ve yoğurt"),true,false},{TEXT("Elektrik faturasını öde"),TEXT(""),true,false}};
  } else Locked=!Data.Read();
  if(Locked) Message=TEXT("Kayıt okunamadı. Dosya korundu.");
  Pick(Data.Items.Num()?0:-1);
  PrepareCastle();InitializeProfile();
 }
 Widget Label(FString S,int Size=11,FLinearColor Color=Ink,bool Bold=false){
  return SNew(STextBlock).Text(Txt(S)).Font(Font(Size,Bold)).ColorAndOpacity(Color).OverflowPolicy(ETextOverflowPolicy::Ellipsis);
 }
 Widget Btn(FString S,int Style,TFunction<void()> Fn,FLinearColor Col=Ink,bool Left=false,FString Tip=TEXT("")){
  return SNew(SButton).ButtonStyle(&Buttons[Style]).ContentPadding(FMargin(10,9)).HAlign(Left?HAlign_Left:HAlign_Center).VAlign(VAlign_Center)
   .ToolTipText(Txt(Tip)).OnClicked_Lambda([Fn](){Fn();return FReply::Handled();})[Label(S,11,Style==1?White:Col,Style==1||Style==2)];
 }
 bool Matches(int I,int M) const {
  const auto& T=Data.Items[I];
  return M==0||(M==1&&!T.Done)||(M==2&&T.Star)||(M==3&&T.Done);
 }
 int Count(int M) const {int N=0;for(int I=0;I<Data.Items.Num();I++) N+=Matches(I,M);return N;}
 bool Guard(){
  if(Locked)return false;
  if(Dirty){Message=TEXT("Önce kaydet veya vazgeç.");return false;}
  return true;
 }
 FString DraftFile;
 void WriteDraft(){
  if(DraftFile.IsEmpty()||Locked||!Dirty)return;
  FList Backup;Backup.File=DraftFile;Backup.Items.Add(Draft);
  if(!Backup.Write())Message=TEXT("Taslak diske yazılamadı.");
 }
 bool RestoreDraft(){
  if(Locked||DraftFile.IsEmpty()||!FPaths::FileExists(DraftFile))return false;
  FList Backup;Backup.File=DraftFile;
  if(!Backup.Read(true)||Backup.Items.Num()!=1)return false;
  Draft=Backup.Items[0];Selected=Data.Items.IndexOfByPredicate([this](const FItem& T){return T.Id==Draft.Id;});
  Dirty=true;Confirm=false;Message=TEXT("Taslak geri yüklendi.");Render();return true;
 }
 void Pick(int I){
  if(Dirty&&!DraftFile.IsEmpty())IFileManager::Get().Delete(*DraftFile);
  Selected=I; Draft=I<0?FItem{}:Data.Items[I];Dirty=Confirm=false;
  if(!Locked) Message.Empty();
  Render();
 }
 void First(){
  for(int I=0;I<Data.Items.Num();I++)if(Matches(I,Mode)){Pick(I);return;}
  Pick(-1);
 }
 void NewTask(){
  if(!Guard())return;
  Pick(-1);
  FSlateApplication::Get().SetKeyboardFocus(NameBox,EFocusCause::SetDirectly);
 }
 bool Commit(TArray<FItem> Previous){
  if(Data.Write())return true;
  Data.Items=MoveTemp(Previous);Message=TEXT("Dosyaya yazılamadı.");return false;
 }
 void Save(){
  if(Locked)return;
  Draft.Name.TrimStartAndEndInline();
  if(Draft.Name.IsEmpty()){Message=TEXT("Görev adı gerekli.");return;}
  auto Old=Data.Items;
  int I=Selected;
  if(I<0){Data.Items.Insert(Draft,0);I=0;Query.Empty();if(Rows)Rows->SetScrollOffset(0);}else Data.Items[I]=Draft;
  if(Commit(MoveTemp(Old))){if(Study.Link==Draft.Id)Study.Task=Draft.Name;if(!Matches(I,Mode))Mode=0;Pick(I);}
 }
 bool EndLinked(int I){
  if(Study.Link.IsEmpty()||Data.Items[I].Id!=Study.Link)return true;
  if(Study.Active()&&!Study.Rest())Study.Finish(Now());
  if(Study.Failed){Message=Study.Notice;return false;}
  if(Study.Subject==Study.Task)Study.Subject.Empty();
  Study.Link.Empty();Study.Task.Empty();Study.Checkpoint(Now());return true;
 }
 void Toggle(int I,bool Star){
  if(!Guard()||!Data.Items.IsValidIndex(I))return;
  if(!Star&&!Data.Items[I].Done&&!EndLinked(I))return;
  auto Old=Data.Items;
  bool& B=Star?Data.Items[I].Star:Data.Items[I].Done;B=!B;
  if(Commit(MoveTemp(Old))){if(Matches(I,Mode))Pick(I);else First();}
 }
 void Remove(){
  if(!Guard()||Selected<0)return;
  if(!Confirm){Confirm=true;Message=TEXT("Onaylamak için tekrar sil.");return;}
  if(!EndLinked(Selected))return;
  auto Old=Data.Items;Data.Items.RemoveAt(Selected);
  if(Commit(MoveTemp(Old)))First();
 }
 virtual FReply OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E) override{
  PreviewInterrupted=true;
  if(InQuiz())return QuizKeys(E);
  if(E.IsControlDown()&&E.GetKey()==EKeys::F){
   if(Panel!=EPanel::Tasks)Go(EPanel::Tasks);
   if(SearchBox)FSlateApplication::Get().SetKeyboardFocus(SearchBox,EFocusCause::SetDirectly);
   return FReply::Handled();
  }
  if(Panel==EPanel::Tasks&&E.GetKey()==EKeys::Escape&&SearchBox&&SearchBox->HasFocusedDescendants()){
   SearchBox->SetText(FText::GetEmpty());Search(FText::GetEmpty());return FReply::Handled();
  }
  if(E.IsAltDown()){
   if(E.GetKey()==EKeys::One)Go(EPanel::Castle);
   else if(E.GetKey()==EKeys::Two)Go(EPanel::Tasks);
   else if(E.GetKey()==EKeys::Three)Go(EPanel::Library);
   else if(E.GetKey()==EKeys::Four)Go(EPanel::Focus);
   else return FReply::Unhandled();
   return FReply::Handled();
  }
  if(Panel==EPanel::Castle&&!(E.IsControlDown()&&E.GetKey()==EKeys::N))return WalkKey(E);
  if(E.GetKey()==EKeys::Tab&&!Dirty){Go(EPanel::Castle);return FReply::Handled();}
  if(Panel!=EPanel::Tasks){
   if(E.IsControlDown()&&E.GetKey()==EKeys::N){Go(EPanel::Tasks);NewTask();return FReply::Handled();}
   if(E.GetKey()==EKeys::Escape){Go(EPanel::Castle);return FReply::Handled();}
   return FReply::Unhandled();
  }
  if(E.IsControlDown()&&E.GetKey()==EKeys::N)NewTask();
  else if(E.IsControlDown()&&E.GetKey()==EKeys::S)Save();
  else if(E.GetKey()==EKeys::Escape)Pick(Selected);
  else return SCompoundWidget::OnPreviewKeyDown(G,E);
  return FReply::Handled();
 }
 void Changed(){Dirty=true;Confirm=false;Message=TEXT("Kaydedilmemiş değişiklikler");WriteDraft();}

 bool AuditTests(){
  const FString Dir=FPaths::ProjectSavedDir()/TEXT("Checks")/FGuid::NewGuid().ToString();
  IFileManager::Get().MakeDirectory(*Dir,true);
  FList Original=Data;FStudy Old=Study;
  FList T;T.File=Dir/TEXT("tasks.json");
  FFileHelper::SaveStringToFile(TEXT(R"([{"name":"ilk"},null,{"name":"son","done":true}])"),*T.File);
  bool OK=T.Read()&&T.Items.Num()==2&&T.Items[1].Done&&!T.Items[0].Star;
  FStudy S;S.File=Dir/TEXT("study.json");S.CheckFile=Dir/TEXT("active.json");
  FFileHelper::SaveStringToFile(TEXT(R"([{"subject":"ders","seconds":95},{"subject":"x","seconds":0}])"),*S.File);
  OK&=S.Read()&&S.History.Num()==1;
  TArray<FString> Backups;IFileManager::Get().FindFiles(Backups,*(Dir/TEXT("*.bak")),true,false);OK&=Backups.Num()==2;
  FString A;FFileHelper::SaveStringToFile(TEXT("0120120120\r\n"),*(Dir/TEXT("answer")));
  OK&=Quiz::Read(Dir/TEXT("answer"),A)&&A.Len()==10;
  S.Subject=TEXT("Kurtarma");S.Begin(100);S.Checkpoint(201);
  FStudy R;R.File=S.File;R.CheckFile=S.CheckFile;
  OK&=R.Read()&&R.Recover()&&R.Paused&&R.Elapsed(710)==101;
  R.Pause(720);R.Update(2119);OK&=R.Rest()&&R.History.Num()==2;
  R.Finish(2121);OK&=!FPaths::FileExists(R.CheckFile);
  if(T.Items.Num()==2){
   Data=T;
   Data.Items[0].Notes=TEXT("ÇALIŞMA İŞİ");Query=TEXT("çalışma işi");Filter();OK&=VisibleTasks.Num()==1;
   Query=TEXT("SON");Filter();OK&=VisibleTasks.Num()==1&&*VisibleTasks[0]==1;
   Mode=1;Filter();OK&=VisibleTasks.IsEmpty();Mode=0;Query.Empty();
   FList Small=Data;Data.Items.SetNum(3000);Filter();OK&=VisibleTasks.Num()==3000;Data=Small;
   DraftFile=Dir/TEXT("draft.json");Pick(0);
   Draft.Notes=TEXT("Kayıt");Changed();Remove();OK&=Dirty&&!Confirm&&Data.Items.Num()==2;
   Dirty=false;Draft.Notes.Empty();OK&=RestoreDraft()&&Draft.Notes==TEXT("Kayıt");
   Save();OK&=!FPaths::FileExists(DraftFile);
   Study=R;Study.Link=Data.Items[0].Id;Study.Task=Data.Items[0].Name;
   Study.Begin(Now()-20);Toggle(0,false);OK&=!Study.Active()&&Study.Link.IsEmpty()&&Study.History.Num()==3;
  }
  DraftFile.Empty();Data=Original;Study=Old;First();
  return OK;
 }
 bool TestFlows(){
  auto Original=Data;
  Data.File=FPaths::ProjectSavedDir()/TEXT("Flow-")+FGuid::NewGuid().ToString()+TEXT(".json");
  Data.Items.Reset(); Pick(-1);
  Draft.Name=TEXT("   "); Save();
  bool OK=Data.Items.IsEmpty();
  Draft.Name=TEXT("  Çalışma  "); Draft.Notes=TEXT("İzmir\nÖğle"); Save();
  OK &= Data.Items.Num()==1 && Selected==0;
  if(OK){
   Draft.Name=TEXT("Görüşme"); Changed(); Save();
   Toggle(0,true); Toggle(0,false);
   FList Reload; Reload.File=Data.File;
   OK &= Reload.Read() && Reload.Items.Num()==1 && Reload.Items[0].Name==TEXT("Görüşme") && Reload.Items[0].Notes==TEXT("İzmir\nÖğle") && Reload.Items[0].Star && Reload.Items[0].Done;
   OK &= Count(2)==1 && Count(3)==1 && Count(1)==0;
   Toggle(0,false); OK &= Count(1)==1;
   Remove(); OK &= Data.Items.Num()==1; Remove();
   OK &= Reload.Read() && Reload.Items.Num()==0;
  }
  IFileManager::Get().Delete(*Data.File);
  Data=Original; First();
  return OK;
 }
 void Render(){
  float Offset=Rows.IsValid()?Rows->GetScrollOffset():0;
  auto Nav=SNew(SVerticalBox);
  Nav->AddSlot().AutoHeight().Padding(9,0,0,31)[Label(TEXT("Görevler"),17,Green,true)];
  Nav->AddSlot().AutoHeight().Padding(0,0,0,28)[Btn(TEXT("+   Yeni görev"),1,[this]{NewTask();})];
  Nav->AddSlot().AutoHeight().Padding(10,0,0,10)[Label(TEXT("LİSTELER"),9,Muted,true)];
  for(int M=0;M<4;++M){
   Nav->AddSlot().AutoHeight().Padding(0,2)[Btn(Modes[M]+FString::Printf(TEXT("   %d"),Count(M)),M==Mode?2:0,[this,M]{if(Guard()){Mode=M;Rows->SetScrollOffset(0);First();}},M==Mode?Green:Ink,true)];
  }
  Nav->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
  Nav->AddSlot().AutoHeight().Padding(10,4)[Label(TEXT("Ctrl + N     Yeni görev"),10,Muted)];
  Nav->AddSlot().AutoHeight().Padding(10,4)[Label(TEXT("Ctrl + S     Kaydet"),10,Muted)];
  Nav->AddSlot().AutoHeight().Padding(10,4)[Label(TEXT("Esc           Vazgeç"),10,Muted)];
  auto Center=SNew(SVerticalBox);
  Center->AddSlot().AutoHeight()[Label(Modes[Mode],21,Ink,true)];
  Center->AddSlot().AutoHeight().Padding(0,7,0,24)[Label(FString::Printf(TEXT("%d görevden %d tanesi tamamlandı"),Data.Items.Num(),Count(3)),11,Muted)];
  Filter();
  Center->AddSlot().AutoHeight().Padding(0,0,0,10)
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().FillWidth(1)[SAssignNew(SearchBox,SEditableTextBox).Style(&EditStyle).Font(Font(11))
     .HintText(Txt(TEXT("Başlık veya notlarda ara   ·   Ctrl+F"))).Text(Txt(Query)).SelectAllTextWhenFocused(true)
     .OnTextChanged_Lambda([this](const FText& V){Search(V);})]
    +SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[Btn(TEXT("Temizle"),5,[this]{SearchBox->SetText(FText::GetEmpty());Search(FText::GetEmpty());})]];
  Center->AddSlot().AutoHeight()[SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Muted)
   .Visibility_Lambda([this]{return VisibleTasks.IsEmpty()?EVisibility::Visible:EVisibility::Collapsed;})
   .Text_Lambda([this]{return Txt(Query.IsEmpty()?TEXT("Bu listede görev yok."):TEXT("Eşleşen görev bulunamadı."));})];
  Center->AddSlot().FillHeight(1)[SAssignNew(Rows,SListView<FRowID>).ListItemsSource(&VisibleTasks).SelectionMode(ESelectionMode::None)
   .OnGenerateRow_Lambda([this](FRowID Id,const TSharedRef<STableViewBase>& Owner)->TSharedRef<ITableRow>{
   const int32 I=*Id;
   if(!Data.Items.IsValidIndex(I))return SNew(STableRow<FRowID>,Owner);
   auto& T=Data.Items[I];
   auto Row=SNew(SHorizontalBox);
   Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
    [SNew(SButton).ButtonStyle(&Buttons[0]).ContentPadding(FMargin(8)).ToolTipText(Txt(T.Done?TEXT("Yeniden aç"):TEXT("Tamamla"))).OnClicked_Lambda([this,I]{Toggle(I,false);return FReply::Handled();})
     [SNew(SBox).WidthOverride(21).HeightOverride(21)
      [SNew(SBorder).BorderImage(T.Done?&CompleteRing:&OpenRing).Padding(4)
       [SNew(SImage).Image(&Dot).ColorAndOpacity(White).Visibility(T.Done?EVisibility::Visible:EVisibility::Hidden)]]]];
   auto Texts=SNew(SVerticalBox);
   Texts->AddSlot().AutoHeight()[Label(T.Name,12,T.Done?Muted:Ink,I==Selected)];
   if(!T.Notes.IsEmpty())Texts->AddSlot().AutoHeight().Padding(0,4,0,0)[Label(T.Notes.Left(100).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\r"),TEXT("")),10,Muted)];
   Row->AddSlot().FillWidth(1)[SNew(SButton).ButtonStyle(&Buttons[0]).ContentPadding(FMargin(5,10)).HAlign(HAlign_Fill).VAlign(VAlign_Center).OnClicked_Lambda([this,I]{if(Guard())Pick(I);return FReply::Handled();})[Texts]];
   Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Btn(T.Star?TEXT("Önemli"):TEXT("+ Önem"),T.Star?3:0,[this,I]{Toggle(I,true);},T.Star?C(TEXT("9B5C04")):Muted,false,T.Star?TEXT("Önemi kaldır"):TEXT("Önemli olarak işaretle"))];
   return SNew(STableRow<FRowID>,Owner).Padding(FMargin(0,3))
    [SNew(SBox).MinDesiredHeight(60)[SNew(SBorder).BorderImage(I==Selected?&Active:&Paper).Padding(5,2)[Row]]];
  })];
  Rows->SetScrollOffset(Offset);
  auto Form=SNew(SVerticalBox);
  Form->AddSlot().AutoHeight().Padding(0,4,0,25)[Label(Selected<0?TEXT("Yeni görev"):TEXT("Görev ayrıntıları"),15,Ink,true)];
  Form->AddSlot().AutoHeight().Padding(0,0,0,8)[Label(TEXT("Görev adı"),10,Muted,true)];
  Form->AddSlot().AutoHeight()[SAssignNew(NameBox,SEditableTextBox).Style(&EditStyle).Font(Font(11)).Text(Txt(Draft.Name)).HintText(Txt(TEXT("Ne yapacaksın?")))
    .OnTextChanged_Lambda([this](const FText& V){Draft.Name=V.ToString();Changed();})
    .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type How){if(How==ETextCommit::OnEnter)Save();})];
  Form->AddSlot().AutoHeight().Padding(0,22,0,8)[Label(TEXT("Notlar"),10,Muted,true)];
  Form->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(150)[SNew(SMultiLineEditableTextBox).Style(&EditStyle).Font(Font(11)).AutoWrapText(true).Text(Txt(Draft.Notes)).HintText(Txt(TEXT("Ayrıntı ekle…")))
   .OnTextChanged_Lambda([this](const FText& V){Draft.Notes=V.ToString();Changed();})]];
  Form->AddSlot().AutoHeight().Padding(0,15,0,8)[SNew(SButton).ButtonStyle(&Buttons[5]).ContentPadding(FMargin(10,9)).OnClicked_Lambda([this]{Draft.Star=!Draft.Star;Changed();return FReply::Handled();})
   [SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Green).Text_Lambda([this]{return Txt(Draft.Star?TEXT("Önemli   ·   Kaldır"):TEXT("+   Önemli olarak işaretle"));})]];
  Form->AddSlot().AutoHeight().Padding(0,8,0,14)[SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Muted).Text_Lambda([this]{return Txt(Message);})];
  Form->AddSlot().AutoHeight()[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1)[Btn(TEXT("Kaydet"),1,[this]{Save();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)[Btn(TEXT("Vazgeç"),5,[this]{Pick(Selected);})]];
  if(Selected>=0&&!Draft.Done)Form->AddSlot().AutoHeight().Padding(0,10,0,0)[SNew(SButton).ButtonStyle(&Buttons[2]).HAlign(HAlign_Center).ContentPadding(FMargin(9)).OnClicked_Lambda([this]{if(Study.Active())Go(EPanel::Focus);else FromTask();return FReply::Handled();})[Dynamic([this]()->FString{return Study.Active()?TEXT("Sayaca dön"):TEXT("Bu göreve odaklan");},11,Green)]];
  if(Selected>=0)Form->AddSlot().AutoHeight().Padding(0,16,0,0)[SNew(SButton).ButtonStyle(&Buttons[4]).HAlign(HAlign_Center).ContentPadding(FMargin(9)).OnClicked_Lambda([this]{Remove();return FReply::Handled();})[Dynamic([this]()->FString{return Confirm?TEXT("Silmek için tekrar tıkla"):TEXT("Görevi sil");},11,Red)]];
  ChildSlot[Frame(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(212)[SNew(SBorder).BorderImage(&Sidebar).Padding(16,29)[Nav]]]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(SBorder).BorderImage(&Paper).Padding(28,28)[Center]]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(324)[SNew(SBorder).BorderImage(&Detail).Padding(23,24)[SNew(SScrollBox)+SScrollBox::Slot()[Form]]]])];
 }
};
}
class FMythModule:public FDefaultGameModuleImpl {
 FTSTicker::FDelegateHandle ClockHandle,StartupHandle,PreviewHandle;
 FDelegateHandle ExitHandle;
public:
 virtual void ShutdownModule() override{
  FTSTicker::GetCoreTicker().RemoveTicker(ClockHandle);
  FTSTicker::GetCoreTicker().RemoveTicker(StartupHandle);
  FTSTicker::GetCoreTicker().RemoveTicker(PreviewHandle);
  FCoreDelegates::OnPreExit.Remove(ExitHandle);
 }
 virtual void StartupModule() override{
  if(!IsRunningGame())return;
  StartupHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float){
   if(!GEngine||!GEngine->GameViewport||!GEngine->GameViewport->GetWorld())return true;
   auto* V=GEngine->GameViewport.Get();
   auto* PC=V->GetWorld()->GetFirstPlayerController();
   if(!PC||!V->GetWindow().IsValid())return true;
   auto Desk=SNew(Myth::SDesk);
   Desk->Land.Build(PC);
   if(Desk->Panel==Myth::SDesk::EPanel::Castle)Desk->Castle();
   if(FParse::Param(FCommandLine::Get(),TEXT("MythTest"))&&FParse::Param(FCommandLine::Get(),TEXT("MythPreview"))){bool WalkOK=Desk->Land.Tests();bool Linked=Desk->WalkIntegration();UE_LOG(LogTemp,Display,TEXT("WALK_LINK %s"),Linked?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("WALK_TEST %s"),WalkOK?TEXT("PASS"):TEXT("FAIL"));bool AuditOK=Desk->AuditTests();UE_LOG(LogTemp,Display,TEXT("AUDIT_TEST %s"),AuditOK?TEXT("PASS"):TEXT("FAIL"));bool Passed=Desk->TestFlows();bool QuizOK=Desk->CheckQuiz();bool StudyOK=Desk->StudyTests();UE_LOG(LogTemp,Display,TEXT("STUDY_TEST %s"),StudyOK?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("QUIZ_TEST %s"),QuizOK?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("MYTH_TEST %s"),Passed?TEXT("PASS"):TEXT("FAIL"));}
   V->AddViewportWidgetContent(Desk,100);
   if(V->GetWindow()->IsWindowMinimized())V->GetWindow()->Restore();
   V->GetWindow()->SetTitle(FText::FromString(TEXT("MythTodo")));
   PC->bShowMouseCursor=true;
   PC->SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetWidgetToFocus(Desk->Panel==Myth::SDesk::EPanel::Tasks?StaticCastSharedPtr<SWidget>(Desk->NameBox):TSharedPtr<SWidget>(Desk)));
   TWeakPtr<Myth::SDesk> WeakDesk=Desk;
   ClockHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakDesk](float){
    auto View=WeakDesk.Pin();if(!View)return false;
    View->ClockTick();return true;
   }),.5f);
   ExitHandle=FCoreDelegates::OnPreExit.AddLambda([WeakDesk]{if(auto View=WeakDesk.Pin()){View->WriteDraft();View->Study.Checkpoint(View->Now());}});
   UE_LOG(LogTemp,Display,TEXT("MYTH_READY"));
   if(FParse::Param(FCommandLine::Get(),TEXT("MythPreview"))){
    using Page=Myth::SDesk::EPanel;
    Desk->Confirmed=TEXT("0011222200");Desk->Go(Page::Castle);
    PreviewHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Desk,Stage=0](float) mutable {
     if(Desk->PreviewInterrupted||!Desk->Land.Camera.IsValid())return false;
     auto& L=Desk->Land;
     const TCHAR* Files[]={TEXT("Exterior.png"),TEXT("Hall.png"),TEXT("Sun.png"),TEXT("Earth.png"),TEXT("Sea.png"),TEXT("Books.png"),TEXT("Village.png"),TEXT("Home.png"),TEXT("Inside.png")};
     if(Stage==18){if(FParse::Param(FCommandLine::Get(),TEXT("MythExit")))FPlatformMisc::RequestExit(false);return false;}
     if(Stage%2==0){
      int I=Stage/2;
      if(I==0){L.Pos={-2240,0};L.Yaw=0;L.Pitch=11;}
      if(I==1){L.Pos={135,0};L.Yaw=0;L.Pitch=7;}
      if(I>=2&&I<=5){auto T=Myth::FWalk::Class(I-2);L.Pos=L.At(T,90);L.Yaw=T.Rotator().Yaw;L.Pitch=4;}
      if(I==6){L.Pos={-1130,0};L.Yaw=180;L.Pitch=4;}
      if(I==7){auto T=L.Home(L.Owner);L.Pos=L.At(T,-1160);L.Yaw=T.Rotator().Yaw;L.Pitch=8;}
      if(I==8){auto T=L.Home(L.Owner);L.Pos=L.At(T,-215);L.Pitch=0;L.Unlock();L.Move(L.At(T,125)-L.Pos);}
      L.Apply();
     }else FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Files[Stage/2]),false,false);
     ++Stage;return true;
    }),.85f);
   }
   return false;
  }),0.2f);
 }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FMythModule,MythTodoUE,"MythTodoUE");













