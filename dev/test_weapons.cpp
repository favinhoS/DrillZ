#include "map_sf.hpp"
#include "vehicle.hpp"
#include "weapons.hpp"
#include "player.hpp"
#include <cstdio>
#include <cmath>
#include <random>
extern std::vector<Matrix> g_mats; extern int g_drawCalls;
static int shots=0;
int main(){
  MapSF map; if(!map.Load("assets/map_sf")){printf("FALHA mapa\n");return 1;}
  CarSystem cars; cars.Load("assets/cars");
  WeaponSystem w; w.Init();
  printf("inventario inicial: %d arma(s), %s %d/%d (esperado AK-47 30/90)\n",w.Count(),w.Def().name,w.State().cur,w.State().res);

  // ---- 1) cadencia, pente, recarga automatica ----
  V3 muz{0,20,0}, aim{0,20,-50}; float dt=1.f/60; int fired=0; float tFirstEmpty=-1; float t=0; float reloadStart=-1, reloadEnd=-1;
  for(int i=0;i<60*8;i++){ t+=dt;
    FireResult r=w.Fire(muz,aim,0,false); if(r.fired) fired++;
    if(tFirstEmpty<0 && w.State().cur==0) tFirstEmpty=t;
    if(reloadStart<0 && w.ReloadLeft()>0) reloadStart=t;
    if(reloadStart>=0 && reloadEnd<0 && w.ReloadLeft()<=0) reloadEnd=t;
    w.Update(dt,map,&cars,nullptr);
    if(reloadEnd>=0 && i>0 && fired>=30+1) break; }
  printf("AK: %d tiros ate o pente zerar em %.2f s (esperado 30 tiros em ~3.0 s com rate .1)\n",30,tFirstEmpty);
  printf("recarga automatica: comecou em t=%.2f (esperado ~tFirstEmpty+0.35=%.2f), terminou em t=%.2f (duracao %.2f, esperado 2.2)\n",reloadStart,tFirstEmpty+0.35f,reloadEnd,reloadEnd-reloadStart);
  printf("apos recarregar: %d / %d (esperado 30 / 60 ou menos 1 se ja atirou)\n",w.State().cur,w.State().res);

  // ---- 2) recarga parcial ----
  WeaponSystem w2; w2.Init(); w2.Give("pist"); w2.Select(1); for(int i=0;i<30;i++) w2.Update(dt,map,&cars,nullptr);
  w2.Fire(muz,aim,0,false); // 14/60
  for(int i=0;i<60;i++) w2.Update(dt,map,&cars,nullptr);
  w2.StartReload(); for(int i=0;i<150;i++) w2.Update(dt,map,&cars,nullptr);
  printf("pistola apos 1 tiro e recarga: %d / %d (esperado 15 / 59)\n",w2.State().cur,w2.State().res);
  WeaponSystem w3; w3.Init(); w3.Give("rev"); w3.Select(1); for(int i=0;i<30;i++) w3.Update(dt,map,&cars,nullptr); for(int k=0;k<60;k++){ w3.Fire(muz,aim,0,false); for(int i=0;i<40;i++) w3.Update(dt,map,&cars,nullptr);} 
  printf("revolver apos 60 tentativas (42 balas no total): %d / %d\n",w3.State().cur,w3.State().res);

  // ---- 3) escopeta: 8 balins com espalhamento ----
  WeaponSystem w4; w4.Init(); w4.Give("shot"); w4.Select(1); for(int i=0;i<30;i++) w4.Update(dt,map,&cars,nullptr);
  FireResult r=w4.Fire(muz,aim,0,false);
  printf("escopeta: tiro=%d, balas no ar=%d (esperado 8)\n",(int)r.fired,w4.bulletCount());
  // ---- 4) bala contra o chao e contra uma caixa ----
  WeaponSystem w5; w5.Init();
  V3 g0{0,0,0}; float gx=map.house.x, gz=map.house.z; float sx,sz; map.FindNear(gx,gz,0.8f,60.f,sx,sz);
  V3 from{sx,map.HeightAt(sx,sz)+3.f,sz}, to{sx,map.HeightAt(sx,sz)-10.f,sz}; (void)g0;
  w5.Fire(from,to,0,false); int hit0=0; for(int i=0;i<60 && w5.bulletCount()>0;i++) w5.Update(dt,map,&cars,nullptr);
  printf("tiro para baixo: balas restantes=%d, ultimo acerto=%d (esperado 0 balas, acerto=2 chao)\n",w5.bulletCount(),w5.lastHit);
  // caixa: acha uma caixa alta e atira horizontalmente na face -x a partir de 8 m
  int bi=-1; for(size_t i=0;i<map.boxes.size();i++){auto&b=map.boxes[i]; if(b[4]>-50&&b[5]-b[4]>4&&b[2]>2&&b[3]>2){bi=(int)i;break;}}
  auto&B=map.boxes[bi]; V3 bf{B[0]-B[2]-8.f,(B[4]+B[5])*0.5f,B[1]}, bt{B[0],(B[4]+B[5])*0.5f,B[1]};
  WeaponSystem w6; w6.Init(); w6.Fire(bf,bt,0,false); int n=0; while(w6.bulletCount()>0&&n++<200) w6.Update(dt,map,&cars,nullptr);
  printf("tiro horizontal contra caixa %d: ultimo acerto=%d (esperado 1=caixa; 2=chao se o terreno estiver mais alto), %d quadros\n",bi,w6.lastHit,n);

  // ---- 5) corpo a corpo ----
  WeaponSystem w7; w7.Init(); w7.Give("knife"); w7.Select(1); for(int i=0;i<30;i++) w7.Update(dt,map,&cars,nullptr); int swings=0; float sw_range=0;
  w7.onMelee=[&](const V3&,const V3&,float rng,float){swings++;sw_range=rng;};
  for(int i=0;i<60;i++){ w7.Fire(muz,aim,0,false); w7.Update(dt,map,&cars,nullptr);} 
  printf("faca em 1 s segurando: %d golpes (esperado 3-4 com rate .32 a 60 fps), alcance %.1f (esperado 1.7)\n",swings,sw_range);

  // ---- 6) modelos e matriz da arma ----
  WeaponSystem w8; w8.Init(); w8.GiveAll(); g_mats.clear();
  for(int s=0;s<w8.Count();s++){ w8.Select(s); w8.DrawHeld(w8.HeldMatrix({0,0,0},0,0)); }
  printf("armas no inventario: %d, DrawMesh por arma: %d chamadas\n",w8.Count(),(int)g_mats.size());
  w8.Select(0); M4 H=w8.HeldMatrix({1,2,3},kPi/2,0); V3 mz=w8.MuzzleWorld(H);
  printf("AK apontando para -X (yaw 90): ponta do cano em (%.3f,%.3f,%.3f) (esperado x=%.3f)\n",mz.x,mz.y,mz.z,1-0.65f*WeaponSystem::kHeldScale);

  // ---- 7) grade espacial vs forca bruta ----
  std::mt19937 rng(7); std::uniform_real_distribution<float> ux(-230,230),uz(-325,325),uy(-5,60); int bad=0,inside=0;
  for(int i=0;i<40000;i++){ float x=ux(rng),z=uz(rng),y=uy(rng); bool brute=false;
    for(auto&b:map.boxes){ if(b[4]<-50)continue; if(fabs(x-b[0])<b[2]&&fabs(z-b[1])<b[3]&&y>b[4]&&y<b[5]){brute=true;break;} }
    bool g=map.PointInBox(x,y,z); if(g!=brute) bad++; if(g) inside++; }
  printf("PointInBox (grade) vs forca bruta em 40000 pontos: %d divergencias (esperado 0), %d pontos dentro\n",bad,inside);

  // ---- 8) AimPoint ----
  V3 cam{sx,map.HeightAt(sx,sz)+10.f,sz}; float a=-0.6f; V3 dir{0,std::sin(a),-std::cos(a)};
  V3 ap=WeaponSystem::AimPoint(cam,dir,0.f,map,&cars);
  printf("AimPoint olhando 34 graus para baixo: (%.1f,%.1f,%.1f) chao ali=%.2f\n",ap.x,ap.y,ap.z,map.HeightAt(ap.x,ap.z));

  // ---- 9) sprint com folego ----
  Player p; p.Load("assets/player"); p.Spawn(map,sx,sz,0.f); InputState in; in.moveY=1; in.sprintHeld=true;
  // procura direcao livre: gira camera ate achar 60 m livres
  float cyaw=0; for(int k=0;k<16;k++){ bool ok=true; for(float d=2;d<60;d+=1){ if(!map.IsFree(sx-sin(k*0.39f)*d,sz-cos(k*0.39f)*d,0.9f)){ok=false;break;} } if(ok){cyaw=k*0.39f;break;} }
  printf("sprint (camYaw=%.2f): ",cyaw);
  for(int i=1;i<=420;i++){ p.Update(dt,in,cyaw,map,false); if(i%60==0&&i<=420) printf("t=%ds sp=%.1f sta=%.0f%s | ",i/60,p.speed(),p.stamina(),p.sprinting()?"*":""); }
  printf("\n(* = sprintando; esperado ~9.5 m/s ate o folego acabar em ~4.5 s, depois 6 m/s)\n");
  return 0; }
