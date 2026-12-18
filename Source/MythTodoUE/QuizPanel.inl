// Members of SDesk. Only confirmed answers are persisted, never task state.
enum class EPanel {Tasks,Questions,Result,Castle,Focus,Library};
EPanel Panel=EPanel::Tasks;
int Step=0;
FString Answers,Confirmed,ProfileFile,QuizError;
bool bReview=false;
FSlateRoundedBoxBrush Track{C(TEXT("D9E4E7")),4.f},Fill{Green,4.f},Card{White,16.f,C(TEXT("E0E9EC")),1.f};
virtual bool SupportsKeyboardFocus() const override{return true;}
void InitializeProfile(){
 const bool Demo=FParse::Param(FCommandLine::Get(),TEXT("MythPreview"));
 ProfileFile=FPaths::ProjectSavedDir()/(Demo?TEXT("PreviewAnswers.v1"):TEXT("Answers.v1"));
 if(!Quiz::Read(ProfileFile,Confirmed))BeginQuiz();else Go(EPanel::Castle);
}
void BeginQuiz(){
 Step=0;Answers=TEXT("----------");QuizError.Empty();bReview=false;
 Panel=EPanel::Questions;ShowQuiz();
}
void ExitQuiz(){
 Go(EPanel::Castle);

}
void Choose(int K){
 if(Panel!=EPanel::Questions)return;
 Answers[Step]='0'+K;ShowQuiz();
}
void Advance(){
 if(Panel==EPanel::Questions){
  if(Answers[Step]=='-')return;
  if(Step<9)++Step;
  else Panel=EPanel::Result;
  ShowQuiz();return;
 }
 if(!bReview){
  if(!Quiz::Save(ProfileFile,Answers)){QuizError=TEXT("Profil kaydedilemedi. Klasör izinlerini kontrol et.");ShowQuiz();return;}
  Confirmed=Answers;
 }
 ExitQuiz();
}
void Previous(){
 if(Panel==EPanel::Result&&!bReview){Panel=EPanel::Questions;Step=9;}
 else if(Step>0)--Step;
 ShowQuiz();
}
void Review(){
 if(!Guard())return;
 Answers=Confirmed;Panel=EPanel::Result;bReview=true;QuizError.Empty();ShowQuiz();
}
Widget Paragraph(const FString& S,int Size,FLinearColor Col,bool Bold=false){
 return SNew(STextBlock).Font(Font(Size,Bold)).Text(Txt(S)).AutoWrapText(true).ColorAndOpacity(Col);
}
void Evidence(TSharedRef<SVerticalBox> Body,const Quiz::FVote& Vote,const TCHAR* Kind,const TCHAR* Name,const TCHAR* Description){
 const auto& Scene=Quiz::Scenes[Vote.First];
 FString Reason=FString::Printf(TEXT("%s    ·    %d / 5"),Kind,Vote.Total);
 if(Vote.Tied)Reason+=TEXT("    ·    Eşitliği iki liderden önce seçtiğin belirledi.");
 Body->AddSlot().AutoHeight().Padding(0,0,0,6)[Label(Reason,10,Muted,true)];
 Body->AddSlot().AutoHeight().Padding(0,0,0,5)[Label(Name,18,Green,true)];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Paragraph(Description,12,Ink)];
 Body->AddSlot().AutoHeight().Padding(0,0,0,20)[Paragraph(FString::Printf(TEXT("%s   ·   “%s”"),Scene.Topic,Scene.Options[Answers[Vote.First]-'0']),11,Muted)];
}
void ShowQuiz(){
 const bool Asking=Panel==EPanel::Questions;
 auto Left=SNew(SVerticalBox);
 Left->AddSlot().AutoHeight().Padding(0,0,0,45)[Label(TEXT("MythTodo"),19,Green,true)];
 Left->AddSlot().AutoHeight().Padding(0,0,0,13)[Label(TEXT("TİTAN PROFİLİ"),10,Muted,true)];
 Left->AddSlot().AutoHeight().Padding(0,0,0,18)[Label(Asking?FString::Printf(TEXT("Soru %d / 10"),Step+1):TEXT("Sonucun"),19,Ink,true)];
 auto Meter=SNew(SHorizontalBox);
 for(int I=0;I<10;I++)Meter->AddSlot().FillWidth(1).Padding(0,0,4,0)[SNew(SBox).HeightOverride(6)[SNew(SBorder).BorderImage(Answers[I]!='-'?&Fill:&Track).Padding(0)]];
 Left->AddSlot().AutoHeight().Padding(0,0,0,22)[Meter];
 Left->AddSlot().AutoHeight()[Paragraph(Asking?TEXT("Her durumda sana en yakın seçeneği işaretle. Yanıtlarını sonuç ekranına kadar değiştirebilirsin."):TEXT("Beş yanıt sınıfını, diğer beş yanıt o sınıftaki ilahi ebeveynini belirledi."),11,Muted)];
 Left->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
 if(!Confirmed.IsEmpty()&&!bReview)Left->AddSlot().AutoHeight().Padding(0,0,0,16)[Btn(TEXT("Testten vazgeç"),5,[this]{ExitQuiz();})];
 if(Asking){
  Left->AddSlot().AutoHeight().Padding(0,3)[Label(TEXT("1  /  2  /  3     Seç"),10,Muted)];
  Left->AddSlot().AutoHeight().Padding(0,3)[Label(TEXT("Enter           İlerle"),10,Muted)];
 }
 auto Body=SNew(SVerticalBox);
 auto Actions=SNew(SHorizontalBox);
 if(Asking){
  const auto& Q=Quiz::Scenes[Step];
  Body->AddSlot().AutoHeight().Padding(0,0,0,12)[Label(Q.Topic,12,Green,true)];
  Body->AddSlot().AutoHeight().Padding(0,0,0,24)[Paragraph(Q.Prompt,18,Ink,true)];
  for(int K=0;K<3;K++){
   const bool Picked=Answers[Step]=='0'+K;
   Body->AddSlot().AutoHeight().Padding(0,0,0,10)
    [SNew(SButton).ButtonStyle(&Buttons[Picked?2:5]).ContentPadding(FMargin(16,15))
      .OnClicked_Lambda([this,K]{Choose(K);return FReply::Handled();})
      [SNew(SHorizontalBox)
       +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,17,0)[Label(FString::FromInt(K+1),12,Green,true)]
       +SHorizontalBox::Slot().FillWidth(1)[Paragraph(Q.Options[K],12,Picked?Green:Ink,Picked)]]];
  }
 }else{
  const auto R=Quiz::Score(Answers);
  Evidence(Body,R.House,TEXT("TİTAN SINIFIN"),Quiz::Houses[R.House.Trait],Quiz::ClassText[R.House.Trait]);
  Evidence(Body,R.Facet,TEXT("İLAHİ EBEVEYNİN"),Quiz::Parents[R.Parent()],Quiz::ParentText[R.Parent()]);
 }
 if(!QuizError.IsEmpty())Body->AddSlot().AutoHeight()[Paragraph(QuizError,10,Red)];
 if(bReview)Actions->AddSlot().AutoWidth()[Btn(TEXT("Testi yeniden çöz"),5,[this]{BeginQuiz();})];
 else if(Step>0)Actions->AddSlot().AutoWidth()[Btn(TEXT("Geri"),5,[this]{Previous();})];
 Actions->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
 auto Next=Btn(Asking?(Step==9?TEXT("Sonucumu gör"):TEXT("İleri")):(bReview?TEXT("Kaleye dön"):TEXT("Kaydet ve kaleye geç")),1,[this]{Advance();});
 Next->SetEnabled(!Asking||Answers[Step]!='-');
 Actions->AddSlot().AutoWidth()[SNew(SBox).MinDesiredWidth(116)[Next]];
 Body->AddSlot().AutoHeight().Padding(0,18,0,0)[Actions];
 ChildSlot[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(262)[SNew(SBorder).BorderImage(&Sidebar).Padding(28,35)[Left]]]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SBorder).BorderImage(&Detail).Padding(24).HAlign(HAlign_Center).VAlign(VAlign_Center)
   [SNew(SBox).WidthOverride(744)[SNew(SScrollBox)+SScrollBox::Slot()[SNew(SBorder).BorderImage(&Card).Padding(32)[Body]]]]]];
 if(GetParentWidget().IsValid())FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);
}
FReply QuizKeys(const FKeyEvent& E){
 if(E.IsRepeat())return FReply::Handled();
 const auto K=E.GetKey();
 if(K==EKeys::One||K==EKeys::NumPadOne)Choose(0);
 else if(K==EKeys::Two||K==EKeys::NumPadTwo)Choose(1);
 else if(K==EKeys::Three||K==EKeys::NumPadThree)Choose(2);
 else if(K==EKeys::Enter)Advance();
 else if(K==EKeys::Left&&!bReview)Previous();
 else if(K==EKeys::Escape&&!Confirmed.IsEmpty())ExitQuiz();
 else return FReply::Unhandled();
 return FReply::Handled();
}
bool CheckQuiz(){
 FString Report;
 bool OK=Quiz::Verify(Report);
 const FString Real=ProfileFile,Old=Confirmed;
 ProfileFile=FPaths::ProjectSavedDir()/(FGuid::NewGuid().ToString()+TEXT(".check"));
 Confirmed.Empty();BeginQuiz();Advance();OK&=Step==0;
 for(int I=0;I<10;I++){Choose(I%3);Advance();}
 OK&=Panel==EPanel::Result;
 Previous();OK&=Step==9&&Answers[9]=='0';Choose(2);Advance();Advance();
 FString SavedAnswers;
 OK&=Quiz::Read(ProfileFile,SavedAnswers)&&SavedAnswers==TEXT("0120120122")&&Panel==EPanel::Castle;
 Review();BeginQuiz();Choose(2);ExitQuiz();
 OK&=Quiz::Read(ProfileFile,SavedAnswers)&&SavedAnswers==Confirmed;
 BeginQuiz();for(int I=0;I<10;I++){Choose(1);Advance();}Advance();
 OK&=Quiz::Read(ProfileFile,SavedAnswers)&&SavedAnswers==TEXT("1111111111");
 IFileManager::Get().Delete(*ProfileFile);
 ProfileFile=Real;Confirmed=Old;
 if(Old.IsEmpty())BeginQuiz();else ExitQuiz();
 Report+=OK?TEXT("Profil akışı, geri, değiştirme, tekrar, iptal, yazma ve okuma: PASS\n"):TEXT("FAIL\n");
 FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("QuizReport.txt")),FFileHelper::EEncodingOptions::ForceUTF8);
 return OK;
}

