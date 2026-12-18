FWalk Land;
TSet<FKey> Held;
bool Captured=false;
FString LocationName()const{
 int I=Land.Room();
 if(I==3)return TEXT("Kütüphane");
 if(I>=0)return FString(Quiz::Houses[I])+TEXT(" sınıfı");
 if(Land.Owner>=0&&Land.Inside(Land.Pos,Land.Owner))return FString(Quiz::Parents[Land.Owner])+TEXT(" evi");
 return Land.Pos.X>0?TEXT("Büyük salon"):TEXT("Kale meydanı");
}
FString Hint()const{
 if(Land.CanOpen())return FString(TEXT("E  /  Tıkla     "))+Quiz::Parents[Land.Owner]+TEXT(" kapısını aç");
 if(Land.Room()==3)return TEXT("E   Kütüphaneyi aç");
 if(Land.Room()>=0)return TEXT("E   Odak odasını aç");
 if(Land.Owner>=0&&Land.Inside(Land.Pos,Land.Owner))return TEXT("E   Görevlerini aç");
 if(Land.Pos.X>0)return TEXT("Girişten solda güneş ve dalga   /   Sağda dağ ve kitap");
 if(Land.Owner<0)return TEXT("Ana kapıdan içeri gir");
 auto T=FWalk::Home(Land.Owner);
 auto D=FWalk::At(T,0)-Land.Pos;
 double A=FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))-Land.Yaw);
 FString Dir=FMath::Abs(A)<24?TEXT("İleride"):FMath::Abs(A)>140?TEXT("Arkanda"):A<0?TEXT("Solda"):TEXT("Sağda");
 return FString::Printf(TEXT("%s evi   ·   %s   %d m   ·   Altın giriş"),Quiz::Parents[Land.Owner],*Dir,FMath::RoundToInt(D.Size()/100));
}
void ReleaseWalk(){
 Held.Empty();Land.Moving=false;Captured=false;
 if(HasMouseCapture())FSlateApplication::Get().ReleaseAllPointerCapture();
}
void Castle(){
 if(Land.Camera.IsValid()&&Quiz::Valid(Confirmed)){Land.Access(Quiz::Score(Confirmed).Parent());Land.Apply();}
 auto Screen=SNew(SOverlay);
 Screen->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24,22)
 [SNew(SBorder).BorderImage(&Night).Padding(16,10)
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Dynamic([this]{return LocationName();},14,Honey())]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[Dynamic([this]{return Hint();},10,Ivory())]]];
 Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
 [SNew(SBox).WidthOverride(8).HeightOverride(8)[SNew(SBorder).BorderImage(&Reticle).Padding(0)]];
 Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,19)
 [SNew(SBorder).BorderImage(&Night).Padding(17,10)
  [Dynamic([this]()->FString{return Captured?TEXT("WASD   Yürü      Shift   Koş      E   Etkileşim      Tab   Menü      Esc   Fareyi bırak"):TEXT("Tıkla   Fareyle bak      WASD   Yürü      Oklar   Bak      E   Etkileşim      Tab   Menü");},11,Ivory())]];
 Screen->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20)
 [SNew(SBorder).BorderImage(&Night).Padding(14,9)[Dynamic([this]()->FString{
  if(!Study.Active())return FString::Printf(TEXT("%d açık görev   /   Tab"),Count(1));
  return (Study.Rest()?FString(TEXT("Mola   ")):Study.Paused?FString(TEXT("Duraklatıldı   ")):FString(TEXT("Odak   ")))+Study.Time(Now());
 },11,Ivory())]];
 ChildSlot[Screen];
}
FSlateRoundedBoxBrush Reticle{White,4.f,Ink,1.5f};
void Use(){
 if(Land.Unlock())return;
 int I=Land.Room();
 if(I==3)Go(EPanel::Library);
 else if(I>=0)Go(EPanel::Focus);
 else if(Land.Owner>=0&&Land.Inside(Land.Pos,Land.Owner))Go(EPanel::Tasks);
}
virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)override{
 PreviewInterrupted=true;
 if(Panel!=EPanel::Castle||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
 if(Land.CanOpen())Land.Unlock();
 if(Panel!=EPanel::Castle)return FReply::Handled().ReleaseMouseCapture();
 Captured=true;
 return FReply::Handled().SetUserFocus(SharedThis(this)).UseHighPrecisionMouseMovement(SharedThis(this)).LockMouseToWidget(SharedThis(this));
}
virtual void OnMouseCaptureLost(const FCaptureLostEvent& E)override{Captured=false;Held.Empty();SCompoundWidget::OnMouseCaptureLost(E);}
virtual FCursorReply OnCursorQuery(const FGeometry& G,const FPointerEvent& E)const override{
 if(Panel==EPanel::Castle&&Captured)return FCursorReply::Cursor(EMouseCursor::None);
 return SCompoundWidget::OnCursorQuery(G,E);
}
virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E)override{
 if(Panel!=EPanel::Castle||!Captured)return FReply::Unhandled();
 auto D=E.GetCursorDelta();Land.Yaw+=D.X*.13;Land.Pitch=FMath::Clamp(Land.Pitch-D.Y*.13,-74.,76.);
 return FReply::Handled();
}
virtual void OnFocusLost(const FFocusEvent& E)override{Held.Empty();SCompoundWidget::OnFocusLost(E);}
virtual FReply OnKeyUp(const FGeometry& G,const FKeyEvent& E)override{
 Held.Remove(E.GetKey());return Panel==EPanel::Castle?FReply::Handled():SCompoundWidget::OnKeyUp(G,E);
}
FReply WalkKey(const FKeyEvent& E){
 auto K=E.GetKey();
 if(K==EKeys::Escape){ReleaseWalk();return FReply::Handled().ReleaseMouseCapture().ReleaseMouseLock();}
 if(E.IsRepeat())return FReply::Handled();
 if(K==EKeys::Tab){Go(EPanel::Tasks);return FReply::Handled().ReleaseMouseCapture().ReleaseMouseLock();}
 if(K==EKeys::E){Use();if(Panel!=EPanel::Castle)return FReply::Handled().ReleaseMouseCapture().ReleaseMouseLock();}
 else if(K==EKeys::W||K==EKeys::A||K==EKeys::S||K==EKeys::D||K==EKeys::LeftShift||K==EKeys::RightShift||K==EKeys::Up||K==EKeys::Down||K==EKeys::Left||K==EKeys::Right)Held.Add(K);
 else return FReply::Unhandled();
 return FReply::Handled();
}
void Travel(float Delta){
 if(!Land.Camera.IsValid()||Panel!=EPanel::Castle)return;
 double Dt=FMath::Min(Delta,.1f);
 auto Axis=[this](FKey A,FKey B){return int(Held.Contains(A))-int(Held.Contains(B));};
 Land.Yaw+=Axis(EKeys::Right,EKeys::Left)*99*Dt;
 Land.Pitch=FMath::Clamp(Land.Pitch+Axis(EKeys::Up,EKeys::Down)*70*Dt,-74.,76.);
 FVector2D Forward=FWalk::XY(FRotator(0,Land.Yaw,0).Vector());
 FVector2D D=Forward*Axis(EKeys::W,EKeys::S)+FVector2D(-Forward.Y,Forward.X)*Axis(EKeys::D,EKeys::A);
 if(!D.IsNearlyZero()||Land.Moving)Land.Move(D.GetSafeNormal()*Dt*((Held.Contains(EKeys::LeftShift)||Held.Contains(EKeys::RightShift))?960:535));
 Land.Apply();
}
bool WalkIntegration(){
 const auto Keep=Confirmed;
 bool OK=true;
 const TCHAR* ClassPaths[]={TEXT("01220"),TEXT("12001"),TEXT("20112")};
 const TCHAR* FacetPaths[]={TEXT("20112"),TEXT("01220"),TEXT("12001")};
 for(int I=0;I<9;I++){
  Confirmed.Empty();
  for(int K=0;K<5;K++){Confirmed.AppendChar(ClassPaths[I/3][K]);Confirmed.AppendChar(FacetPaths[I%3][K]);}
  Go(EPanel::Castle);
  OK&=Land.Owner==I&&!Land.Open&&Land.Pos.X<0;
  auto T=Land.Home(I);
  Land.Pos=Land.At(T,-260);Land.Yaw=T.Rotator().Yaw;Land.Pitch=0;Use();
  OK&=Land.Open;Held.Add(EKeys::W);for(int N=0;N<10;N++)Travel(.1f);Held.Empty();
  OK&=Land.Inside(Land.Pos,I);
  Use();OK&=Panel==EPanel::Tasks;
 }
 Land.Access(-1);Go(EPanel::Castle);
 Held.Add(EKeys::W);
 for(int N=0;N<59;N++)Travel(.1f);
 Held.Empty();OK&=Land.Pos.X>890;
 Held.Add(EKeys::A);
 for(int N=0;N<19;N++)Travel(.1f);
 Held.Empty();OK&=Land.Room()==0;
 Use();OK&=Panel==EPanel::Focus;
 Go(EPanel::Castle);OK&=Land.Room()==0;
 Land.Access(-1);Confirmed=Keep;
 if(Quiz::Valid(Confirmed))Go(EPanel::Castle);else BeginQuiz();
 return OK;
}

