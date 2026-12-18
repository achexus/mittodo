#pragma once
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "MythQuiz.h"
namespace Myth {
// Geometry in centimetres. Local +X runs through each threshold, +Y points right.
struct FWalk {
 using V=FVector;
 using P=FVector2D;
 static constexpr int Stone=0xD6B890,Shade=0xA07C64,Light=0xF9DEB0,Dark=0x243442,Roof=0x254965,Teal=0x327782,Wood=0x743C29,Oak=0xAE6840,Gold=0xFEB447,White=0xFFF3C5;
 static constexpr int Hues[]={0xD88818,0x147355,0x155DAB,0x812F45};
 static constexpr int Colors[]={0xCE7410,0xB55519,0xCA9421,0x177564,0x385F34,0x66903B,0x1757A1,0x087D94,0x343E83};
 TWeakObjectPtr<AActor> Root=nullptr;
 TWeakObjectPtr<ACameraActor> Camera=nullptr;
 TWeakObjectPtr<UWorld> World=nullptr;
 TMap<int,TArray<FTransform>> Groups;
 TArray<FBox2D> Blocks;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Doors[9]={};
 TWeakObjectPtr<UInstancedStaticMeshComponent> Markers[9]={};
 TWeakObjectPtr<UPointLightComponent> Porch[9]={};
 FTransform Frame=FTransform::Identity;
 FRandomStream Rand{371};
 int Owner=-1;
 bool Open=false;
 P Pos{-2240,0};
 double Yaw=0,Pitch=11;
 double WalkDist=0;
 bool Moving=false;
 static FTransform Home(int I){
  if(I==8)return FTransform(FRotator(0,180,0),V(-6840,0,0));
  return FTransform(FRotator(0,I%2?90:-90,0),V(-1690-1350*(I/2),I%2?1880:-1880,0));
 }
 static FTransform Class(int I){return FTransform(FRotator(0,I%2?90:-90,0),V(I<2?920:2460,I%2?565:-565,0));}
 static P XY(V A){return P(A.X,A.Y);}
 static P Local(const FTransform& T,P A){return XY(T.InverseTransformPosition(V(A,0)));}
 static P At(const FTransform& T,double X,double Y=0){return XY(T.TransformPosition(V(X,Y,0)));}
 static FLinearColor RGB(int Color){return FLinearColor::FromSRGBColor(FColor(Color>>16,(Color>>8)&255,Color&255));}
 template<class T> T* Part(V Where){
  T* C=NewObject<T>(Root.Get());
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Root->GetRootComponent());
  C->SetRelativeLocation(Frame.TransformPosition(Where));C->RegisterComponent();return C;
 }
 TStrongObjectPtr<UStaticMesh> Mesh[5];
 TStrongObjectPtr<UMaterialInterface> Mat;
 UInstancedStaticMeshComponent* Batch(int Key,const TArray<FTransform>& Instances){
  auto* B=Part<UInstancedStaticMeshComponent>(V::ZeroVector);
  B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  B->SetStaticMesh(Mesh[Key>>24].Get());
  auto* M=UMaterialInstanceDynamic::Create(Mat.Get(),B);M->SetVectorParameterValue(TEXT("Color"),RGB(Key&0xffffff));
  B->SetMaterial(0,M);B->AddInstances(Instances,false,true,false);return B;
 }
 FTransform Make(V C,V D,FRotator R=FRotator::ZeroRotator)const{
  return FTransform(Frame.GetRotation()*R.Quaternion(),Frame.TransformPosition(C),D/100.);
 }
 void Shape(int Type,V C,V D,int K,FRotator R=FRotator::ZeroRotator){
  Groups.FindOrAdd((Type<<24)|K).Add(Make(C,D,R));
 }
 void Block(double X,double Y,double A,double B){
  P C=At(Frame,X,Y);P Half=(XY(Frame.TransformVector(V(A,0,0))).GetAbs()+XY(Frame.TransformVector(V(0,B,0))).GetAbs())*.5;
  Blocks.Emplace(C-Half,C+Half);
 }
 void Box(double X,double Y,double Z,double A,double B,double H,int K,bool Solid=false){
  Shape(0,V(X,Y,Z+H*.5),V(A,B,H),K);
  if(Solid)Block(X,Y,A,B);
 }
 void Round(double X,double Y,double Z,double D,double H,int K,int Type=1){Shape(Type,V(X,Y,Z+H*.5),V(D,D,H),K);}
 TArray<TWeakObjectPtr<UPointLightComponent>> Indoor[9];
 int Building=-1;
 UPointLightComponent* Lamp(double X,double Y,double Z,float Power=2800,float Radius=600){
  auto* L=Part<UPointLightComponent>(V(X,Y,Z));L->SetCastShadows(false);L->SetLightColor(FLinearColor(1,.62f,.29f));
  if(Building>=0)Indoor[Building].Add(L);
  L->MaxDrawDistance=2100.f;L->MaxDistanceFadeRange=420.f;L->SetIntensity(Power);L->SetAttenuationRadius(Radius);return L;
 }
 void Lighting(){
  auto* Sun=Part<UDirectionalLightComponent>(V(0,0,4200));
  Sun->SetWorldRotation(FRotator(-36,32,0));Sun->SetIntensity(6.3f);Sun->SetAtmosphereSunLight(true);
  Sun->SetLightColor(FLinearColor(1,.87f,.68f));Sun->SetDynamicShadowDistanceMovableLight(7500);Sun->SetLightSourceAngle(2.f);
  Part<USkyAtmosphereComponent>(V::ZeroVector);
  auto* Fog=Part<UExponentialHeightFogComponent>(V(0,0,50));Fog->SetFogDensity(.018f);Fog->SetStartDistance(1800);
  auto* Sky=Part<USkyLightComponent>(V(0,0,1000));Sky->SetIntensity(1.2f);Sky->SetLowerHemisphereColor(FLinearColor(.15f,.14f,.18f));Sky->RecaptureSky();
  auto& PP=Camera->GetCameraComponent()->PostProcessSettings;
  PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=PP.bOverride_AutoExposureBias=true;
  PP.AutoExposureMinBrightness=PP.AutoExposureMaxBrightness=1.f;PP.AutoExposureBias=-.25f;
  PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.28f;
 }
 // A raised embroidered device on each double-tailed cloth.
 void Banner(double X,double Y,double Z,double S,int House,int Icon){
  int K=Icon<0?Hues[House]:Colors[Icon];
  auto B=[&](double U,double H,double A,double D,int C,double Depth){Box(X+Depth,Y+U*S,Z+H*S,4,A*S,D*S,C);};
  B(0,-71,102,145,Gold,3);B(0,-69,95,143,K,0);
  B(0,72,124,5,Gold,-3);
  for(int J:{-1,1}){
   Round(X-3,Y+J*62*S,Z+69*S,10*S,10*S,Gold,3);
   for(int I=0;I<6;I++)B(J*25,-75-I*4,48-I*8,5,K,1);
  }
  auto L=[&](double A,double D,double E,double F,double W=6.){
   V From(X-4,Y+A*S,Z+D*S),To(X-4,Y+E*S,Z+F*S);
   Shape(0,(From+To)*.5,V((To-From).Size()+S*2,W*S,W*S),White,(To-From).Rotation());
  };
  auto Ring=[&](double U,double H,double R){for(int I=0;I<16;I++){double A=I*PI/8,B2=A+PI/8;L(U+R*cos(A),H+R*sin(A),U+R*cos(B2),H+R*sin(B2),4);}};
  if(Icon<0){
   if(House==0){Ring(0,0,16);for(int I=0;I<12;I++){double A=I*PI/6;L(23*cos(A),23*sin(A),36*cos(A),36*sin(A),4);}}
   if(House==1){L(-36,-22,-6,26);L(-6,26,28,-22);L(3,-18,22,9);L(22,9,38,-19);L(-14,10,5,10,4);}
   if(House==2)for(int H:{-23,-4,15})for(int I=-36;I<36;I+=6)L(I,H+7*sin(I*.16),I+6,H+7*sin((I+6)*.16),5);
   if(House==3){for(int J:{-1,1}){L(0,-24,32*J,-13);L(32*J,-13,32*J,24);L(32*J,24,0,14);}L(0,14,0,-24);}
   return;
  }
  switch(Icon){
   case 0: for(int J:{-1,1}){L(0,-26,23*J,-12);L(23*J,-12,29*J,30);L(26*J,18,0,18);L(10*J,17,10*J,-17,3);}L(0,-32,0,18,3);break;
   case 1: for(int J:{-1,1}){Ring(14*J,7,11);L(31*J,29,0,13);L(24*J,-9,0,-31);}L(0,4,0,-9);break;
   case 2:L(15,37,-16,0,12);L(-16,0,14,0,10);L(14,0,-14,-34,10);break;
   case 3:L(-22,-28,16,21,10);L(-3,35,33,7,17);break;
   case 4:for(int J:{-1,1}){L(27*J,32,-25*J,-28);L(3*J,-24,25*J,-5);}break;
   case 5:L(0,-35,0,30);for(int I=0;I<4;I++)for(int J:{-1,1})L(0,I*13-20,J*(22-I*3),I*13-5,7);break;
   case 6:L(0,-36,0,34);for(int J:{-1,1}){L(0,-9,J*24,0);L(J*24,0,J*24,26);L(J*24,26,J*16,17,4);}break;
   case 7:Ring(0,25,7);L(0,-34,0,16);for(int J:{-1,1})for(int I=0;I<3;I++)L(0,7-I*10,J*(34-I*7),22-I*11,5);break;
   case 8:Ring(0,19,15);L(0,4,0,-34);L(0,-30,19,-30);L(0,-18,12,-18);break;
  }
 }

 void Arch(double X,double Y,double R,double H,double T,double Depth,int K){
  for(int J:{-1,1})Box(X,Y+J*(R+T*.5),0,Depth,T,H,K);
  for(int I=0;I<19;I++){
   double A=(I+.5)*PI/19;
   Shape(0,V(X,Y+(R+T*.5)*cos(A),H+(R+T*.5)*sin(A)),V(Depth,T,2*(R+T)*sin(PI/38)),I==9?Gold:K,FRotator(0,0,-A*180/PI));
  }
 }
 void Column(double X,double Y,double H,double D){
  Round(X,Y,0,D,H,Light);Block(X,Y,D+28,D+28);
  for(double Z:{0.,30.,H-70,H-28})Round(X,Y,Z,D+27,24,Stone);
  for(double Z:{57.,H-81})Round(X,Y,Z,D+8,9,Gold);
 }
 void Torch(double X,double Y,double Z){
  Box(X,Y,Z-18,26,26,45,Dark);
  Box(X-4,Y,Z-10,25,29,27,White);
  Round(X,Y,Z+27,45,24,Gold,2);Lamp(X-35,Y,Z,900,330);
 }
 void Window(double X,double Y,double Z,double W,double H){
  Box(X,Y,Z,12,W+24,H+22,Shade);
  Box(X-6,Y,Z+11,12,W,H,Teal);Box(X-14,Y,Z,8,8,H+16,Light);Box(X-14,Y,Z+H*.65,9,W,8,Light);
  Box(X-15,Y,Z-10,30,W+38,18,Light);
 }
 void Tower(double X,double Y,double D,double H,bool Spire=true,bool Solid=true){
  Round(X,Y,0,D,H,Stone);if(Solid)Block(X,Y,D*.99,D*.99);
  for(double Z:{0.,H*.38,H*.72,H-92,H-41})Round(X,Y,Z,D+34,32,Light);
  for(int I=0;I<16;I++){
   double A=I*PI/8;
   auto Band=[&](double Z,double W,double Size,int K,double Offset){
    Shape(0,V(X+cos(A)*(D*.5+Offset),Y+sin(A)*(D*.5+Offset),Z),V(30,W,Size),K,FRotator(0,A*180/PI,0));
   };
   Band(H-38,50,81,Light,8);
   if(I%2==0){Band(H*.55,35,135,Dark,-7);Band(H*.55,12,96,Gold,-3);}
  }
  if(Spire){
   Round(X,Y,H,D*1.26,D*1.15,Roof,2);
   for(int I=0;I<5;I++)Round(X,Y,H+D*I*.2,D*(1.27-I*.219),14,I?Teal:Gold);
   Round(X,Y,H+D*1.14,14,170,Gold);Round(X,Y,H+D*1.14+154,31,31,Gold,3);
   Box(X,Y+64,H+D*1.14+65,8,126,76,0xB33435);
   Box(X,Y+136,H+D*1.14+82,8,23,42,0xB33435);
  }else for(int I=0;I<16;I++)Shape(0,V(X+cos(I*PI/8)*D/2,Y+sin(I*PI/8)*D/2,H+40),V(62,62,84),Light);
 }
 void Tree(double X,double Y,double H,bool Collision=true){
  Round(X,Y,0,36,H*.5,Wood);
  if(Collision)Block(X,Y,66,66);
  for(int I=0;I<3;I++)Round(X,Y,H*(.16+I*.22),H*(.54-.105*I),H*.53,I==0?0x174947:I==1?0x226051:0x438360,2);
 }
 void Tiles(double X,double Y,int NX,int NY,double Size,int K,int Other){
  for(int I=0;I<NX;I++)for(int J=0;J<NY;J++)Shape(4,V(X+(I+.5)*Size,Y+(J+.5)*Size,0),V(Size-1.8,Size-1.8,1),(I+J)%2?K:Other);
 }
 void Grounds(){
  Box(0,0,-50,50000,50000,40,0x5E9056);
  Box(-3550,0,-16,7040,950,13,Shade);
  Tiles(-6900,-400,69,8,100,0xCBA984,0xDBBF99);
  for(int J:{-1,1}){
   Box(-3430,J*420,-10,6900,35,16,Light);
   for(int I=0;I<4;I++){
    double X=-1690-1350*I;
    Box(X,J*1160,-13,330,1490,13,Stone);
    for(int K:{-1,1}){
     Tree(X+K*480,J*960,Rand.FRandRange(376,690));
     Tree(X+K*380,J*1610,430);
     Box(X+K*417,J*672,0,394,380,48,Shade,true);
     Box(X+K*417,J*672,48,404,390,18,Light);
     for(int L=0;L<14;L++)Round(X+K*417+Rand.FRandRange(-140,140),J*672+Rand.FRandRange(-120,120),59,95,Rand.FRandRange(65,125),L%2?0x34704D:0x548940,2);
     for(int L=0;L<24;L++){
      double BX=X+K*417+Rand.FRandRange(-155,155),BY=J*672+Rand.FRandRange(-130,130),BZ=Rand.FRandRange(118,164);
      Box(BX,BY,63,5,5,BZ-55,0x2E673F);Shape(0,V(BX,BY,BZ+6),V(17,17,17),L%3?0xE0A632:0xC95251,FRotator(38,L*25,23));
     }
    }
   }
   for(int I=1;I<9;I++){
    double X=-470-I*700;
    Box(X,455*J,0,78,78,110,Shade,true);Box(X,455*J,110,95,95,24,Light);Round(X,J*455,134,49,69,Gold);
    Round(X,J*455,202,89,74,0x267060,2);
   }
   Box(-4050,J*3390,0,8580,72,245,Shade,true);
   Box(-4050,J*3390,245,8600,90,21,Light);
   Box(0,J*2890,0,110,1940,405,Stone,true);
  }
  Box(-8250,0,0,60,6900,320,Stone,true);
  for(int I=0;I<85;I++){
   double A=I*.074;
   Round(-2200+12500*cos(A),11800*sin(A),-250,5000,Rand.FRandRange(1700,5100),I%2?0x5D8490:0x476B79,2);
   Tree(-2000+7900*cos(A),4700*sin(A),Rand.FRandRange(640,1900),false);
  }
 }
 void CastleShell(){
  Box(1690,0,-26,3540,4000,22,Dark);
  Tiles(0,-1960,24,28,140,0xBC9D80,0xC8AD8D);
  Box(3370,0,0,80,3980,1100,Stone,true);
  Box(1680,0,930,3380,1150,120,Wood);
  for(int J:{-1,1}){
   Box(1680,J*1980,0,3460,70,1120,Stone,true);
   Box(1680,J*1270,645,3360,1420,390,Wood);
   Box(0,J*1120,0,115,1760,1060,Stone,true);
   for(int I=0;I<15;I++)Box(0,J*(265+120*I),1060,128,74,93,Light);
   for(int I=0;I<6;I++)Window(-62,J*(860+I*147),545,69,256);
   for(int H:{0,96,459,860,990})Box(-65,1100*J,H,36,1750,36,H?Light:Shade);
   for(int R=0;R<16;R++)for(int N=0;N<22;N++){
    double Y=J*(278+N*77+(R%2)*30);
    if(Rand.FRand()<.28)Box(-58,Y,28+R*59,5,72,54,Rand.FRand()<.5?0xC5A885:0xE0BF94);
   }
   Tower(-315,J*1850,590,1240);
   Tower(-285,J*565,487,1100);
   Frame=FTransform(V(0,0,1010));Tower(720,J*898,405,480,true,false);
   Tower(1750,J*675,570,810,true,false);Frame=FTransform::Identity;
   Banner(-555,J*563,535,2.42,J<0?0:2,-1);
   Column(-114,J*270,540,88);Torch(-172,J*275,280);
  }
  Frame=FTransform(V(0,0,970));Tower(1950,0,690,1210,true,false);Frame=FTransform::Identity;
  // The keep stands above the hall, leaving the vaulted route open below.
  Box(0,0,677,125,512,451,Stone);
  Arch(-75,0,237,445,58,168,Light);
  for(int J:{-1,1}){
   Box(-66,J*368,452,45,240,278,Stone);
   Banner(-93,J*140,883,1.18,1,-1);
   Box(-55,J*183,586,132,127,110,Shade);
   Box(-55,J*213,496,130,62,105,Shade);
  }
  Box(-70,0,1066,148,635,49,Light);
  for(int J=-3;J<=3;J++)Box(-65,J*93,1115,150,57,78,Light);
  // Long brass-inlaid runner and transverse aisle.
  Box(1650,0,0,3290,370,2,0x8C2934);
  for(int J:{-1,1})for(int K:{148,170})Box(1650,J*K,2,3300,7,1,Gold);
  for(int X:{360,1550,3010}){
   for(int J:{-1,1})Column(X,J*442,777,109);
   Arch(X,0,387,530,66,82,Light);
   Box(X,0,903,82,1100,40,Oak);
   Round(X,0,509,7,423,Dark);Round(X,0,498,190,18,Gold);
   for(int K=0;K<8;K++)Round(X+80*cos(K*PI/4),80*sin(K*PI/4),515,17,61,White);
   Lamp(X,0,422,18500,710);
   for(int J:{-1,1}){
    Box(X,J*466,760,108,187,165,Shade);
    Box(X,J*466,737,121,202,26,Gold);
   }
  }
  for(int J:{-1,1}){Column(3180,J*319,890,95);Torch(3090,J*319,237);}
  Round(3244,0,0,234,70,Light);
  for(int J=0;J<4;J++)Round(3244,0,68+J*59,215-J*38,60,J%2?Light:Gold);
  Round(3244,0,304,116,116,Gold,3);Block(3244,0,215,215);
  Banner(3310,0,598,2.2,0,-1);
 }

 void Desk(double X,double Y,int Hue){
  Box(X,Y,87,96,165,12,Oak,true);
  for(int J:{-1,1})for(int K:{-1,1})Box(X+J*38,Y+K*67,0,11,12,87,Wood);
  Box(X-90,Y,44,45,130,12,Wood,true);
  for(int J:{-1,1})Box(X-90,Y+J*50,0,25,14,44,Wood);
  Box(X,Y,99,46,62,5,White);Box(X,Y+53,99,52,34,11,Hue);
 }
 void Shelf(double X,double Y,double W){
  int ColorsBook[]={0x8C3935,0x37574B,0xC88A30,0x366977,0x724552};
  Box(X,Y,0,38,W,352,Wood,true);
  for(int J:{-1,1})Box(X-18,Y+J*(W/2-5),0,50,13,365,Oak);
  for(int I=0;I<6;I++){
   Box(X-21,Y,16+I*56,59,W,10,Oak);
   for(int N=0;N<(W-22)/18;N++){
    double H=Rand.FRandRange(28,46);
    double D=Y-W*.5+20+18*N;
    Box(X-34,D,26+I*56,25,16,H,ColorsBook[Rand.RandRange(0,4)]);
    Box(X-47,D,26+I*56+H*.62,2,14,4,Gold);
   }
  }
  Box(X-16,Y,348,71,W+12,21,Oak);
 }
 void Classroom(int I){
  Frame=Class(I);int Hue=Hues[I];
  const double Left=I<2?920:780,Right=I<2?780:890;
  for(int J:{-1,1}){
   double W=((I%2?J>0:J<0)?Left:Right)-164;
   Box(0,J*(164+W/2),0,55,W,938,Stone,true);
   Box(-34,J*(164+W/2),0,18,W,100,Shade);
   Column(-36,J*257,632,65);Torch(-88,J*256,245);
   Box(1095,J*565,0,636,39,370,Oak,true);
   Box(1095,J*565,370,636,54,23,Gold);
  }
  Box(0,0,425,55,336,510,Stone);
  Arch(-52,0,153,272,32,75,Light);
  Banner(-94,0,554,1.46,I,-1);
  for(int J:{-1,1}){
   Box(-36,J*435,650,22,480,19,Gold);Box(-36,J*435,674,30,480,46,Shade);
   Box(-39,J*395,117,21,435,13,Light);
   Lamp(600,J*310,292,3300,475);
  }
  Box(687,0,2,1360,297,2,Hue);
  for(int J:{-1,1})Box(690,J*129,4,1360,5,1,Gold);
  if(I<2)Box(693,I==0?780:-780,0,1390,58,681,Stone,true);
  for(int X:{200,684,1174}){
   Box(X,0,591,57,1580,54,Oak);
   Round(X,0,427,6,167,Wood);
   Round(X,0,401,77,35,Gold);
   Lamp(X,0,385,9900,675);
  }
  for(int J:{-1,1}){
   if(I==3){Shelf(1260,J*410,382);Shelf(715,J*512,289);Shelf(296,J*521,310);}
   else {
    Window(1352,J*450,160,181,300);
    for(int X:{402,746,1090})Desk(X,J*286,Hue);
    if(I==1){Block(1165,J*463,116,128);for(int K=0;K<3;K++)Round(1170,J*(435+42*K),0,58,110+42*K,0x476F44,2);}
    if(I==2){Block(1250,J*437,78,231);for(int K=0;K<3;K++)Round(1250,J*(361+76*K),0,78,115+62*K,Teal,3);}
   }
   if(I==3)Desk(940,J*246,Hue);
   if(I==1){Tree(1050,J*456,311);Tree(515,J*540,245);}
   if(I==0){Round(1100,J*450,0,97,140,Stone);Block(1100,J*450,97,97);Round(1100,J*450,140,96,96,Gold,3);}
   if(I==2){Box(690,J*535,0,1010,105,70,Teal,true);Box(690,J*535,70,1010,111,12,Light);
    for(int N=0;N<18;N++)Round(270+N*52,J*535,82,39,102+54*sin(N*.66),0x458CAC);}
   Banner(-68,J*441,286,1.6,I,-1);
   if(I!=3)Banner(1220,J*242,324,1.64,I,-1);
  }
  Box(1353,0,100,49,400,362,Oak);
  Box(1320,0,114,23,372,331,Dark);
  Banner(1294,0,282,1.92,I,-1);
  if(I==0){Round(1160,0,128,113,113,Gold,3);Round(1160,0,0,65,128,Light);Block(1160,0,100,100);}
  if(I==1){for(int K=-1;K<=1;K++)Round(1160,K*48,0,67,K==0?205:127,0x356C55,2);Block(1160,0,100,160);}
  if(I==2){Round(1160,0,0,175,86,Stone);Round(1160,0,86,158,5,0x26B6D1);Block(1160,0,175,175);}
  if(I==3)Desk(1140,0,Hue);
  Frame=FTransform::Identity;
 }
 void House(int I){
  Building=I;Frame=Home(I);int Hue=Colors[I];
  double H=490+(I%3)*45;
  Box(477,0,-14,1040,1010,14,Oak);
  Box(960,0,0,55,1020,H,Light,true);
  for(int J:{-1,1}){
   Box(480,J*478,0,980,45,H,Stone,true);
   Box(0,J*300,0,58,388,H,Stone,true);
   Box(-32,J*468,0,40,63,H,Wood);
   Window(-34,J*312,132,128,145);
   Box(-46,J*312,93,66,165,36,Wood);
   for(int K=0;K<8;K++)Round(-59,J*312+K*18-67,129,30,27,K%2?Hue:0x3B743E,3);
   Box(-34,J*114,0,45,32,297,Wood);
   Box(-40,J*164,0,48,31,345,Hue,true);
   Box(-44,J*164,0,68,58,51,Light);Box(-42,J*164,268,66,58,12,Gold);
   for(int K=0;K<2;K++)Box(-42,J*(215+K*198),124,24,17,153,Wood);
   for(int K=0;K<=3;K++)Box(-42,J*315,18+K*17,20,291,12,Shade);
   Box(-49,J*308,330,22,257,15,Hue);
   Round(-91,J*231,0,70,79,Oak);Round(-91,J*231,76,90,96,0x3E7942,3);Block(-91,J*231,70,70);
   Box(-55,J*170,312,39,80,29,Gold);
   Box(481,J*459,42,920,30,158,Wood);
   if(J>0)Banner(865,J*302,235,1.44,I/3,I);
   Box(470,J*455,202,972,42,14,Oak);Box(470,J*455,34,972,42,14,Oak);
   for(int K=1;K<4;K++)Box(K*240,J*443,0,28,38,H,Oak,true);
  }
  Box(0,0,289,57,222,H-289,Stone);
  Box(475,0,H,1108,1110,54,Wood);
  Box(-59,0,H-24,47,1054,48,Hue);
  int RoofHue=I/3==0?0x95452D:I/3==1?0x245648:0x294A67;
  int Layers=I%3==2?12:8;
  for(int N=0;N<Layers;N++)Box(479,0,H+45+N*34,1140-N*(I%3==1?18:67),1150-918*N/Layers,38,N==0?Hue:RoofHue);
  Box(485,0,H+44+Layers*34,1100-Layers*(I%3==1?18:67),232,23,Hue);
  Box(731,296,H+89,122,117,451,Shade);Box(731,296,H+540,143,136,44,Light);
  Box(-49,0,H-63,38,1002,16,Wood);
  for(int K=-4;K<=4;K++)Box(-58,K*116,H-72,73,21,74,Wood);
  Banner(-107,0,405,1.1,I/3,I);
  Banner(916,0,245,2,I/3,I);
  Desk(680,208,Hue);Shelf(845,-311,220);
  Box(441,0,0,772,200,3,Hue);
  for(int J:{-1,1})Box(441,J*86,3,772,7,2,Gold);
  Lamp(480,0,330,10500,560);
  Round(465,0,380,7,H-380,Wood);Round(465,0,351,90,35,Gold);Round(465,0,335,69,19,White);
  Torch(873,-135,200);Torch(873,135,200);
  Building=-1;Porch[I]=Lamp(-178,0,222,2200,526);
  TArray<FTransform> Door,Trim;
  Door.Add(Make(V(0,0,145),V(51,218,290)));
  for(int J:{-1,1}){
   Door.Add(Make(V(-36,J*90,146),V(20,12,283)));
   for(int Z:{42,224})Door.Add(Make(V(-36,J*54,Z),V(18,100,15)));
   Trim.Add(Make(V(-64,J*106,143),V(19,14,287)));
  }
  Trim.Add(Make(V(-64,0,282),V(18,220,17)));
  for(int J=0;J<4;J++)Trim.Add(Make(V(-174-J*138,0,3),V(62,92,7)));
  Frame=FTransform::Identity;
  Doors[I]=Batch(Wood,Door);Markers[I]=Batch(Gold,Trim);
 }
 void Access(int I){
  if(Owner!=I){Owner=I;Open=false;Pos=P(-2240,0);Yaw=0;Pitch=11;}
  for(int J=0;J<9;J++){
   if(!Doors[J].IsValid()||!Markers[J].IsValid()||!Porch[J].IsValid())continue;
   for(auto& LampRef:Indoor[J])if(LampRef.IsValid())LampRef->SetVisibility(Open&&J==Owner);
   Doors[J]->SetVisibility(!(Open&&J==Owner));Markers[J]->SetVisibility(J==Owner);Porch[J]->SetVisibility(J==Owner);
  }
 }
 bool Inside(P Q,int I)const{P A=Local(Home(I),Q);return A.X>0&&A.X<965&&FMath::Abs(A.Y)<485;}
 bool Free(P Q)const{
  if(Q.X>3430||Q.X<-8250||FMath::Abs(Q.Y)>3390)return false;
  for(const auto& R:Blocks)if(R.ComputeSquaredDistanceToPoint(Q)<34*34)return false;
  for(int I=0;I<9;I++)if(I!=Owner||!Open){
   auto A=Local(Home(I),Q);
   if(A.X>=-62&&A.X<=971&&FMath::Abs(A.Y)<490)return false;
  }
  return true;
 }
 void Move(P D){
  int Steps=FMath::Max(1,FMath::CeilToInt(D.Size()/12.));
  D/=Steps;P Old=Pos;
  for(int N=0;N<Steps;N++){
   if(Free(Pos+P(D.X,0)))Pos.X+=D.X;
   if(Free(Pos+P(0,D.Y)))Pos.Y+=D.Y;
  }
  if(Open&&Owner>=0&&Local(Home(Owner),Pos).X< -290){Open=false;Access(Owner);}
  WalkDist+=(Old-Pos).Size();Moving=(Old-Pos).Size()>.1;
 }
 int Room()const{
  for(int I=0;I<4;I++){P A=Local(Class(I),Pos);if(A.X>0&&A.X<1390&&FMath::Abs(A.Y)<780)return I;}
  return -1;
 }
 bool CanOpen()const{
  if(Owner<0||Open)return false;
  auto T=Home(Owner);P A=Local(T,Pos);
  if(A.X>=0||A.X< -280||FMath::Abs(A.Y)>157)return false;
  V Ray=FrameLook();
  V LocalRay=T.InverseTransformVector(Ray);
  if(LocalRay.X<.25)return false;
  double Hit=-A.X/LocalRay.X;
  return FMath::Abs(A.Y+LocalRay.Y*Hit)<109&&FMath::Abs(166+LocalRay.Z*Hit-145)<145;
 }
 bool Unlock(){
  if(!CanOpen())return false;
  Open=true;Access(Owner);return true;
 }
 V FrameLook()const{return FRotator(Pitch,Yaw,0).Vector();}
 void Apply(){
  if(!Camera.IsValid()||!World.IsValid())return;
  if(Camera->GetActorLocation().Equals(V(Pos,166),.001)&&!Moving&&Camera->GetActorRotation().Equals(FRotator(Pitch,Yaw,0),.001))return;
  Camera->SetActorLocationAndRotation(V(Pos,166+(Moving?1.8*sin(WalkDist*.047):0)),FRotator(Pitch,Yaw,0));
 }

 void Build(APlayerController* PC){
  World=PC->GetWorld();
  Root=World->SpawnActor<AActor>();
  auto* Base=NewObject<USceneComponent>(Root.Get());Root->SetRootComponent(Base);Base->RegisterComponent();
  Camera=World->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->SetFieldOfView(91);Camera->GetCameraComponent()->bConstrainAspectRatio=false;
  PC->bAutoManageActiveCameraTarget=false;
  if(APawn* Pawn=PC->GetPawn()){Pawn->DisableInput(PC);Pawn->SetActorHiddenInGame(true);Pawn->SetActorEnableCollision(false);}
  PC->SetViewTarget(Camera.Get());
  const TCHAR* Names[]={TEXT("Cube"),TEXT("Cylinder"),TEXT("Cone"),TEXT("Sphere"),TEXT("Plane")};
  for(int I=0;I<5;I++)Mesh[I].Reset(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Names[I])));
  Mat.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial")));
  Lighting();Grounds();CastleShell();
  for(int I=0;I<4;I++)Classroom(I);
  for(int I=0;I<9;I++)House(I);
  for(auto& Pair:Groups)Batch(Pair.Key,Pair.Value);
  Groups.Empty();
  Access(-1);Apply();
 }
 bool Tests(){
  bool Pass=true;
  Frame=FTransform(FRotator(0,45,0));Block(0,0,100,100);
  Pass&=Blocks.Last().GetExtent().Equals(P(70.710678,70.710678),.001);
  Blocks.RemoveAt(Blocks.Num()-1);Frame=FTransform::Identity;
  Pos=P(-2240,0);Move(P(3000,0));Pass&=Pos.X>745;
  UE_LOG(LogTemp,Display,TEXT("Gate %.0f"),Pos.X);
  for(int I=0;I<4;I++){
   auto T=Class(I);Pos=At(T,-565);Move(At(T,600)-Pos);
   Pass&=Room()==I&&Local(T,Pos).X>580;
   UE_LOG(LogTemp,Display,TEXT("Room %d: %.0f %.0f"),I,Pos.X,Pos.Y);
   Move(At(T,-565)-Pos);Pass&=Room()==-1;
  }
  Pos=P(-470,1170);Move(P(850,0));Pass&=Pos.X<0;
  int Allows=0,Denied=0;
  for(int I=0;I<9;I++)for(int J=0;J<9;J++){
   Access(-1);Access(I);
   auto T=Home(J);Pos=At(T,-270);Yaw=T.Rotator().Yaw;Pitch=0;
   bool Used=Unlock();Move(At(T,320)-Pos);
   Pass&=Doors[J]->IsVisible()==(I!=J)&&Markers[J]->IsVisible()==(I==J);
   if(Used&&Inside(Pos,J)&&I==J)Allows++;
   if(!Used&&!Inside(Pos,J)&&I!=J)Denied++;
  }
  Access(0);Pass&=!Open&&!Inside(Pos,8)&&Doors[8]->IsVisible();
  for(int J=0;J<9;J++){
   auto T=Home(J);Access(-1);Access(J);Yaw=T.Rotator().Yaw;Pitch=0;
   Pos=At(T,-700);Pass&=!Unlock();Pos=At(T,-222);Yaw+=180;Pass&=!Unlock();Yaw-=180;
   Move(At(T,200)-Pos);Pass&=!Inside(Pos,J);Pos=At(T,-222);Pass&=Unlock();
   Move(At(T,360)-Pos);Pass&=Inside(Pos,J);Move(At(T,-315)-Pos);Pass&=!Inside(Pos,J)&&!Open;
  }
  UE_LOG(LogTemp,Display,TEXT("HOUSE_MATRIX allowed=%d denied=%d"),Allows,Denied);
  for(int I=0;I<9;I++){
   Access(-1);Access(I);auto T=Home(I);
   if(I!=8)Move(P(T.GetLocation().X-Pos.X,0));
   auto Goal=At(T,-250);Move(Goal-Pos);Pass&=(Pos-Goal).Size()<1;
   Yaw=T.Rotator().Yaw;Pitch=0;Pass&=Unlock();
   Move(At(T,352)-Pos);Pass&=Inside(Pos,I);
  }
  Access(-1);return Pass&&Allows==9&&Denied==72;
 }
};
}






