#pragma once
#include "MythQuiz.h"
namespace Myth::Quiz {
inline bool Verify(FString& Report){
 int H[3]={},P[9]={},Influence[10]={},Ties[2]={};
 int Errors=0;
 for(const auto& S:Scenes)if((1<<S.Votes[0] | 1<<S.Votes[1] | 1<<S.Votes[2])!=7)return false;
 for(int N=0;N<59049;++N){
  FString A=TEXT("0000000000");
  for(int I=0,X=N;I<10;I++,X/=3)A[I]+=(X%3);
  FResult R=Score(A);
  H[R.House.Trait]++;P[R.Parent()]++;
  if(R.Parent()!=Score(A).Parent())Errors++;
  for(int D=0;D<2;D++){
   int Counts[3]={},First[3]={10,10,10};
   for(int I=D;I<10;I+=2){
    int K=Scenes[I].Votes[A[I]-'0'];Counts[K]++;First[K]=FMath::Min(First[K],I);
   }
   int Best=0;
   for(int K=1;K<3;K++)if(Counts[K]*11-First[K]>Counts[Best]*11-First[Best])Best=K;
   auto V=D?R.Facet:R.House;
   if(V.Trait!=Best||V.First!=First[Best]||V.Total!=Counts[Best]||V.Tied!=(Counts[Best]==2))Errors++;
   Ties[D]+=V.Tied;
  }
  for(int I=0;I<10;I++){
   TCHAR Old=A[I];A[I]='0'+(Old-'0'+1)%3;
   auto Other=Score(A); A[I]=Old;
   if(I%2?R.House.Trait!=Other.House.Trait:R.Facet.Trait!=Other.Facet.Trait)Errors++;
   Influence[I]+=R.Parent()!=Other.Parent();
  }
 }
 Report=TEXT("MythTodo UE 5.7 | 59.049 eşit ağırlıklı dizi\n");
 for(int I=0;I<3;I++){Report+=FString::Printf(TEXT("%s: %d\n"),Houses[I],H[I]);Errors+=H[I]!=19683;}
 for(int I=0;I<9;I++){Report+=FString::Printf(TEXT("%s: %d\n"),Parents[I],P[I]);Errors+=P[I]!=6561;}
 Report+=FString::Printf(TEXT("2-2-1 eşitlikleri: sınıf %d, yönelim %d\n"),Ties[0],Ties[1]);
 for(int I=0;I<10;I++){Report+=FString::Printf(TEXT("%d. soru tek başına bir sonraki seçeneğe geçtiğinde sonucu değişen dizi: %d\n"),I+1,Influence[I]);Errors+=!Influence[I];}
 // Hand-authored routes in displayed order, independent of the lookup code.
 const TCHAR* ClassPaths[]={TEXT("01220"),TEXT("12001"),TEXT("20112")};
 const TCHAR* FacetPaths[]={TEXT("20112"),TEXT("01220"),TEXT("12001")};
 for(int I=0;I<9;I++){
  FString A;
  for(int J=0;J<5;J++){A.AppendChar(ClassPaths[I/3][J]);A.AppendChar(FacetPaths[I%3][J]);}
  auto R=Score(A);Errors+=R.Parent()!=I||R.House.Total!=5||R.Facet.Total!=5;
 }
 int HouseMask=0,FacetMask=0;
 for(const TCHAR* Path:{TEXT("0000000000"),TEXT("1111111111"),TEXT("2222222222")}){
  auto R=Score(Path);
  HouseMask|=1<<R.House.Trait; FacetMask|=1<<R.Facet.Trait;
 }
 Errors+=HouseMask!=7||FacetMask!=7;
 Report+=FString::Printf(TEXT("Sabit seçenek sırası (1, 2, 3) üç farklı sınıf ve yönelim: %s\n"),HouseMask==7&&FacetMask==7?TEXT("PASS"):TEXT("FAIL"));
 Errors+=Valid(TEXT("000000000x"))||Valid(TEXT("012"));
 Report+=FString::Printf(TEXT("9 tematik yol, tekrar, eşitlik, eksen bağımsızlığı ve dağılım kontrolleri. Hata: %d\n"),Errors);
 return !Errors;
}
}

