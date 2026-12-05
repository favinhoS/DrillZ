#include "map_sf.hpp"
#include "player.hpp"
#include <cstdio>
#include <cmath>
extern std::vector<float> g_lastPos;
static void bbox(const char* tag, Player& p){
  g_lastPos.clear(); p.Draw();
  float mn[3]={1e9,1e9,1e9}, mx[3]={-1e9,-1e9,-1e9}; bool nan=false;
  for(size_t i=0;i<g_lastPos.size();i+=3) for(int c=0;c<3;c++){ float v=g_lastPos[i+c]; if(std::isnan(v)||std::isinf(v)) nan=true; mn[c]=fmin(mn[c],v); mx[c]=fmax(mx[c],v);} 
  printf("%-14s pos=(%.2f,%.2f,%.2f) yaw=%.2f sp=%.2f | corpo: altura=%.2f (y %.2f..%.2f) larg=%.2f prof=%.2f %s\n",tag,p.pos.x,p.pos.y,p.pos.z,p.yaw,p.speed(),mx[1]-mn[1],mn[1],mx[1],mx[0]-mn[0],mx[2]-mn[2],nan?"** NaN **":"ok");
}
int main(){
  MapSF map; if(!map.Load("assets/map_sf")){printf("FALHA mapa\n");return 1;}
  Player pl; if(!pl.Load("assets/player")){printf("FALHA player\n");return 1;}
  float sx,sz; map.FindNear(map.house.x,map.house.z,0.8f,60.f,sx,sz); printf("spawn livre em (%.2f, %.2f), casa em (%.2f,%.2f)\n",sx,sz,map.house.x,map.house.z); pl.Spawn(map,sx,sz,0.f);
  InputState in; float dt=1.f/60;
  for(int i=0;i<90;i++) pl.Update(dt,in,0.f,map); bbox("parado",pl);
  float z0=pl.pos.z; in.moveY=1.f;
  for(int i=0;i<150;i++) pl.Update(dt,in,0.f,map); bbox("correndo(-Z)",pl);
  printf("   deslocamento em Z: %.2f m em 2.5 s (esperado ~ -%.1f)\n",pl.pos.z-z0,5.5f*2.5f*0.9f);
  in.moveY=0; for(int i=0;i<60;i++) pl.Update(dt,in,0.f,map); bbox("parou",pl);
  InputState j; j.jump=true; pl.Update(dt,j,0.f,map); float ymax=pl.pos.y; float y0=map.HeightAt(pl.pos.x,pl.pos.z);
  for(int i=0;i<60;i++){ pl.Update(dt,InputState{},0.f,map); ymax=fmax(ymax,pl.pos.y);} 
  printf("pulo: altura maxima %.2f m acima do chao (%.2f), voltou ao chao: %s\n",ymax-y0,y0,fabs(pl.pos.y-map.HeightAt(pl.pos.x,pl.pos.z))<0.01?"sim":"NAO");
  InputState c; c.crouchToggle=true; pl.Update(dt,c,0.f,map); for(int i=0;i<40;i++) pl.Update(dt,InputState{},0.f,map); bbox("agachado",pl);
  c.crouchToggle=true; pl.Update(dt,c,0.f,map); InputState k; k.deadToggle=true; pl.Update(dt,k,0.f,map); for(int i=0;i<200;i++) pl.Update(dt,InputState{},0.f,map); bbox("morto",pl);
  // colisao: anda para o leste contra a casa a partir da frente dela
  Player p2; p2.Load("assets/player"); k=InputState{}; p2.Spawn(map,sx,sz,0.f);
  InputState w; w.moveY=1; float minD=1e9; for(int i=0;i<400;i++){ p2.Update(dt,w,0.f,map);} 
  printf("andou 400 quadros para -Z: parou em z=%.2f (casa z=%.2f, meia-profundidade %.2f)\n",p2.pos.z,map.house.z,map.house.hz);
  return 0; }
