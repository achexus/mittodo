// View state belongs to the desk. Only the session clock owns elapsed time.
FStudy Study;
FString FilterSubject;
FSlateVectorImageBrush Books{FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Library.svg")),FVector2D(480,600)};
FSlateVectorImageBrush ScopeArt{FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Focus.svg")),FVector2D(480,600)};
FSlateRoundedBoxBrush Night{C(TEXT("10363C")),0.f},Cream{C(TEXT("FAF6EA")),0.f},Lagoon{C(TEXT("529DA3")),0.f},Gold{C(TEXT("F9C574")),5.f};
FButtonStyle Destination,Menu,Current;
static double Now(){return FPlatformTime::Seconds();}
static FLinearColor Ivory(){return C(TEXT("FFF8E9"));}
static FLinearColor Honey(){return C(TEXT("FFCD80"));}
bool InQuiz()const{return Panel==EPanel::Questions||Panel==EPanel::Result;}
void PrepareCastle(){
 Destination=Buttons[0];Menu=Buttons[0];Current=Buttons[0];
 Destination.SetNormal(FSlateRoundedBoxBrush(C(TEXT("11343A")),10.f,C(TEXT("FFD491")),1.6f))
  .SetHovered(FSlateRoundedBoxBrush(C(TEXT("176352")),10.f,Honey(),2.f))
  .SetPressed(FSlateRoundedBoxBrush(Green,10.f));
 Menu.SetHovered(FSlateRoundedBoxBrush(C(TEXT("275358")),7.f)).SetPressed(FSlateRoundedBoxBrush(Green,7.f));
 Current=Menu;Current.SetNormal(FSlateRoundedBoxBrush(C(TEXT("285459")),7.f));
 bool Demo=FParse::Param(FCommandLine::Get(),TEXT("MythPreview"));
 Study.File=FPaths::ProjectSavedDir()/(Demo?TEXT("PreviewStudy.json"):TEXT("Study.json"));
 if(Demo){
  Study.History={{TEXT("Geometri"),TEXT("Üçgenler"),TEXT("18.12.2026   11:20"),1500,true},{TEXT("İngilizce"),TEXT("Okuma alıştırması"),TEXT("18.12.2026   10:15"),1924,false},{TEXT("Geometri"),TEXT("Açı soruları"),TEXT("17.12.2026   18:40"),1500,true}};
 }else {
  DraftFile=FPaths::ProjectSavedDir()/TEXT("TaskDraft.json");
  Study.Invalid=!Study.Read();Study.CheckFile=FPaths::ProjectSavedDir()/TEXT("ActiveSession.json");
  Study.Recover();
 }
}
void Go(EPanel Where){
 if(Panel==EPanel::Tasks&&Dirty){Guard();return;}
 if(Panel==EPanel::Castle&&Where!=Panel)ReleaseWalk();
 Panel=Where;
 if(Where==EPanel::Tasks){if(!RestoreDraft())Pick(Selected);}
 else if(Where==EPanel::Castle)Castle();
 else if(Where==EPanel::Library)Library();
 else if(Where==EPanel::Focus)FocusRoom();
 if(GetParentWidget().IsValid())FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);
}
void FromTask(){
 if(!Guard()||Selected<0||Study.Active())return;
 Study.Link=Data.Items[Selected].Id;Study.Task=Data.Items[Selected].Name;Study.Subject.Empty();Study.Notice.Empty();Go(EPanel::Focus);
}
Widget NavLink(FString S,EPanel P){
 return SNew(SButton).ButtonStyle(Panel==P?&Current:&Menu).ContentPadding(FMargin(13,9))
  .OnClicked_Lambda([this,P]{Go(P);return FReply::Handled();})[Label(S,11,P==Panel?Honey():Ivory(),P==Panel)];
}
Widget Dynamic(TFunction<FString()> Get,int Size=11,FLinearColor Col=Ink){
 return SNew(STextBlock).Font(Font(Size,true)).ColorAndOpacity(Col).OverflowPolicy(ETextOverflowPolicy::Ellipsis).Text_Lambda([Get,Until=0.,Cached=FText::GetEmpty()]() mutable {double T=Now();if(T>=Until){Cached=Txt(Get());Until=T+.12;}return Cached;});
}
Widget Frame(Widget Body){
 auto Bar=SNew(SHorizontalBox);
 Bar->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,28,0)[Label(TEXT("MythTodo"),17,Honey(),true)];
 Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[NavLink(TEXT("Kale"),EPanel::Castle)];
 Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[NavLink(TEXT("Görevler"),EPanel::Tasks)];
 Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[NavLink(TEXT("Kütüphane"),EPanel::Library)];
 Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[NavLink(TEXT("Odak odası"),EPanel::Focus)];
 Bar->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
 if(Quiz::Valid(Confirmed)){
  auto R=Quiz::Score(Confirmed);
  Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SButton).ButtonStyle(&Menu).ContentPadding(FMargin(10,9)).ToolTipText(Txt(TEXT("Titan profilini aç")))
   .OnClicked_Lambda([this]{Review();return FReply::Handled();})[Label(FString(Quiz::Houses[R.House.Trait])+TEXT("   /   ")+Quiz::Parents[R.Parent()],11,Ivory(),true)]];
 }
 auto Foot=SNew(SHorizontalBox);
 Foot->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(FString::Printf(TEXT("%d açık görev"),Count(1)),11,Green,true)];
 Foot->AddSlot().FillWidth(1).Padding(22,0).VAlign(VAlign_Center)[Dynamic([this]()->FString{
  if(Study.Invalid)return TEXT("Çalışma kaydı okunamadı. Dosya korundu.");
  if(Study.Failed)return Study.Notice;
  if(Study.Active())return (Study.Rest()?FString(TEXT("Mola")):Study.Subject)+(Study.Paused?TEXT("   ·   Duraklatıldı"):TEXT(""));
  if(!Study.Notice.IsEmpty())return Study.Notice;
  return FString::Printf(TEXT("%d kayıtlı çalışma"),Study.History.Num());
 },10,Muted)];
 if(Panel!=EPanel::Focus)Foot->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SButton).ButtonStyle(&Buttons[2]).ContentPadding(FMargin(16,7))
  .OnClicked_Lambda([this]{Go(EPanel::Focus);return FReply::Handled();})
  [Dynamic([this]()->FString{return Study.Active()?Study.Time(Now())+TEXT("   /   Sayaca dön"):FString(TEXT("Çalışmaya başla"));},11,Green)]];
 return SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(64)[SNew(SBorder).BorderImage(&Night).Padding(24,0)[Bar]]]
  +SVerticalBox::Slot().FillHeight(1)[Body]
  +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(56)[SNew(SBorder).BorderImage(&Cream).Padding(24,0)[Foot]]];
}
#include "WalkUI.inl"
Widget Room(Widget Content,const FString& Name,const FString& Meta){
 return Frame(SNew(SHorizontalBox)
 +SHorizontalBox::Slot().FillWidth(.34f)[SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1)[SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)
    [SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(Panel==EPanel::Library?&Books:&ScopeArt)]]]
  +SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(&Night).Padding(25,24)[SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Label(Name,20,Ivory(),true)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[Paragraph(Meta,11,Honey())]]]]
 +SHorizontalBox::Slot().FillWidth(.66f)[SNew(SBorder).BorderImage(&Paper).Padding(35,26)[Content]]);
}
void FocusRoom(){
 auto Box=SNew(SVerticalBox);
 auto Add=[Box](Widget W,float Gap=14){Box->AddSlot().AutoHeight().Padding(0,0,0,Gap)[W];};
 bool bRunning=Study.Active();
 if(!bRunning){
  Add(Label(TEXT("Ne çalışacaksın?"),18,Ink,true));
  Add(SNew(SEditableTextBox).Style(&EditStyle).Font(Font(12)).Text(Txt(Study.Subject)).HintText(Txt(TEXT("Ders veya konu yaz")))
   .OnTextChanged_Lambda([this](const FText& V){Study.Subject=V.ToString();}));
  if(!Study.Task.IsEmpty()){
   Add(SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(TEXT("Görev   /   ")+Study.Task,11,Green,true)]
    +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("Bağı kaldır"),5,[this]{Study.Link.Empty();Study.Task.Empty();FocusRoom();})]);
  }else Add(Btn(TEXT("Listeden görev seç"),5,[this]{Go(EPanel::Tasks);},Green));
  Add(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1)[Btn(TEXT("Pomodoro   ·   25 / 5"),Study.Pomodoro?2:5,[this]{Study.Pomodoro=true;FocusRoom();})]
   +SHorizontalBox::Slot().FillWidth(1).Padding(8,0,0,0)[Btn(TEXT("Kronometre"),Study.Pomodoro?5:2,[this]{Study.Pomodoro=false;FocusRoom();})]);
 }else{
  Add(Label(Study.Rest()?TEXT("Mola"):Study.Subject,20,Ink,true));
  if(!Study.Task.IsEmpty()&&Study.Task!=Study.Subject)Add(Label(Study.Task,12,Muted));
  Add(Label(Study.Paused?TEXT("Duraklatıldı"):Study.Rest()?TEXT("Dinlenme zamanı"):Study.Pomodoro?TEXT("Pomodoro sürüyor"):TEXT("Kronometre çalışıyor"),12,Green,true));
 }
 if(bRunning){
  auto Dial=SNew(SVerticalBox);
  Dial->AddSlot().AutoHeight().HAlign(HAlign_Center)[Dynamic([this]{return Study.Time(Now());},50,Ivory())];
  if(Study.Pomodoro){
   Dial->AddSlot().AutoHeight().Padding(0,19,0,12)[SNew(SBox).HeightOverride(7)[SNew(SProgressBar)
    .FillColorAndOpacity(Honey()).Percent_Lambda([this]()->TOptional<float>{return FMath::Clamp(float(Study.Elapsed(Now())/(Study.Rest()?300.:1500.)),0.f,1.f);})]];
   Dial->AddSlot().AutoHeight().HAlign(HAlign_Center)[Label(Study.Rest()?TEXT("5 dakika mola"):TEXT("25 dakika odak"),11,Honey(),true)];
  }
  Add(SNew(SBorder).BorderImage(&Night).Padding(35,35)[Dial],18);
 }else Add(Dynamic([this]{return Study.Time(Now());},33,Ink),16);
 if(Study.Invalid)Add(Label(TEXT("Çalışma geçmişi okunamadı."),12,Red));
 else if(!bRunning)Add(Btn(TEXT("Başlat"),1,[this]{Study.Begin(Now());FocusRoom();}));
 else{
  auto Actions=SNew(SHorizontalBox);
  if(!Study.Failed)Actions->AddSlot().FillWidth(1).Padding(0,0,9,0)[Btn(Study.Paused?TEXT("Devam et"):TEXT("Duraklat"),1,[this]{Study.Pause(Now());FocusRoom();})];
  Actions->AddSlot().FillWidth(1)[Btn(Study.Failed?TEXT("Yeniden kaydet"):Study.Rest()?TEXT("Molayı bitir"):TEXT("Bitir ve kaydet"),5,[this]{Study.Finish(Now());FocusRoom();})];
  Add(Actions);
 }
 if(!Study.Link.IsEmpty()&&(!Study.Active()||Study.Rest())){
  int Index=Data.Items.IndexOfByPredicate([this](const FItem& T){return T.Id==Study.Link&&!T.Done;});
  if(Index>=0&&!Study.History.IsEmpty()&&Study.History[0].Token==Study.Token&&Study.History[0].Task==Study.Task)
   Add(Btn(TEXT("Bağlı görevi tamamla"),2,[this,Index]{Toggle(Index,false);FocusRoom();},Green));
 }
 Add(Paragraph(bRunning?TEXT("Diğer odalara geçebilirsin. Uygulamayı kapatmadan önce çalışmanı bitir."):TEXT("Açık bir görevi bağlamak için görev ayrıntılarından “Bu göreve odaklan” seçeneğini kullan."),10,Muted));
 ChildSlot[Room(SNew(SScrollBox)+SScrollBox::Slot()[Box],TEXT("Odak odası"),Study.Pomodoro?TEXT("25 dakika odak   /   5 dakika mola"):TEXT("Serbest çalışma"))];
}
void Library(){
 auto List=SNew(SScrollBox);
 int Total=0,Shown=0;
 for(const auto& S:Study.History)if(FilterSubject.IsEmpty()||S.Subject==FilterSubject){Total+=S.Seconds;Shown++;}
 if(Study.History.IsEmpty())List->AddSlot().Padding(0,24)[Paragraph(TEXT("Bitirdiğin çalışmalar burada görünür. Ders adını yazarak ilk oturumunu başlatabilirsin."),12,Muted)];
 for(const auto& S:Study.History){
  if(!FilterSubject.IsEmpty()&&S.Subject!=FilterSubject)continue;
  auto Info=SNew(SVerticalBox);
  Info->AddSlot().AutoHeight()[SNew(SButton).ButtonStyle(&Buttons[0]).HAlign(HAlign_Left).ContentPadding(FMargin(0)).ToolTipText(Txt(TEXT("Bu konuyu filtrele"))).OnClicked_Lambda([this,S]{FilterSubject=FilterSubject==S.Subject?FString():S.Subject;Library();return FReply::Handled();})[Label(S.Subject,13,Ink,true)]];
  if(!S.Task.IsEmpty()&&S.Task!=S.Subject)Info->AddSlot().AutoHeight().Padding(0,4)[Label(S.Task,11,Green)];
  Info->AddSlot().AutoHeight().Padding(0,6,0,0)[Label(S.Stamp+(S.Pomodoro?TEXT("   /   Pomodoro"):TEXT("   /   Kronometre")),10,Muted)];
  auto Row=SNew(SHorizontalBox);
  Row->AddSlot().FillWidth(1)[Info];
  Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12,0)[Label(FStudy::Format(S.Seconds),12,Green,true)];
  if(!Study.Active())Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Btn(TEXT("Tekrar çalış"),5,[this,S]{Study.Link.Empty();Study.Task=S.Task;Study.Subject=S.Subject;Study.Pomodoro=S.Pomodoro;Study.Notice.Empty();Go(EPanel::Focus);})];
  List->AddSlot().Padding(0,0,0,9)[SNew(SBorder).BorderImage(&Detail).Padding(16,15)[Row]];
 }
 auto Body=SNew(SVerticalBox);
 Body->AddSlot().AutoHeight().Padding(0,0,0,24)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(TEXT("Çalışma geçmişi"),18,Ink,true)]
  +SHorizontalBox::Slot().AutoWidth()[Btn(Study.Active()?TEXT("Sayaca dön"):TEXT("+   Yeni çalışma"),1,[this]{if(!Study.Active()){Study.Subject.Empty();Study.Link.Empty();Study.Task.Empty();}Go(EPanel::Focus);})]];
 if(!FilterSubject.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,0,0,12)[Btn(TEXT("Tüm konulara dön   /   ")+FilterSubject,2,[this]{FilterSubject.Empty();Library();},Green,true)];
 else if(Shown>0)Body->AddSlot().AutoHeight().Padding(0,0,0,12)[Label(TEXT("Bir konuya tıklayarak o konunun toplam süresini görebilirsin."),10,Muted)];
 Body->AddSlot().FillHeight(1)[List];
 ChildSlot[Room(Body,TEXT("Kütüphane"),FString::Printf(TEXT("%d oturum   /   %s toplam"),Shown,*FStudy::Format(Total)))];
}
virtual void Tick(const FGeometry& G,const double CurrentTime,const float Delta) override {
 SCompoundWidget::Tick(G,CurrentTime,Delta);Travel(Delta);
}
double NextCheck=0;
bool PreviewInterrupted=false;
void ClockTick(){
 if(Study.Active()&&!Study.Paused&&Now()>=NextCheck){Study.Checkpoint(Now());NextCheck=Now()+3.;}
 if(Study.Update(Now())){
  if(Panel==EPanel::Focus)FocusRoom();
  else if(Panel==EPanel::Library)Library();
 }
}

bool StudyTests(){
 FStudy S;
 S.File=FPaths::ProjectSavedDir()/(FGuid::NewGuid().ToString()+TEXT(".study"));
 S.Subject=TEXT("Ölçüm");S.Task=TEXT("Üçgenler");S.Begin(10);
 S.Pause(70);bool OK=S.Time(170)==TEXT("00:24:00")&&!S.Update(6000);
 S.Pause(7000);OK&=!S.Update(8439.99)&&S.Update(8443)&&S.Rest()&&S.Time(8443)==TEXT("00:04:57");
 OK&=S.History.Num()==1&&S.History[0].Seconds==1500;
 S.Pause(8445);S.Pause(8500);OK&=S.Update(8795)&&!S.Active()&&S.History.Num()==1;
 S.Pomodoro=false;S.Begin(10000);S.Pause(10010.5);S.Pause(10050);S.Finish(10081.6);
 OK&=S.History.Num()==2&&S.History[0].Seconds==42;
 S.Pomodoro=true;S.Begin(11000);S.Finish(11067);S.Begin(12000);S.Update(14000);
 FStudy R;R.File=S.File;
 OK&=R.Read()&&R.History.Num()==4&&R.History[0].Seconds==1500&&R.History[1].Seconds==67&&R.History[2].Task==S.Task&&R.History[2].Subject==S.Subject&&!R.History[2].Pomodoro;
 IFileManager::Get().Delete(*S.File);
 if(FParse::Param(FCommandLine::Get(),TEXT("MythPreview"))){
  auto Old=Study;Go(EPanel::Tasks);Pick(0);FromTask();OK&=Panel==EPanel::Focus&&Study.Task==Data.Items[0].Name;
  Study.Begin(Now());double Epoch=Study.Start;
  Go(EPanel::Library);Go(EPanel::Castle);Go(EPanel::Tasks);Go(EPanel::Focus);OK&=Study.Active()&&Study.Start==Epoch;
  Study=Old;Go(EPanel::Castle);
 }
 return OK;
}






