#include "map_sf.hpp"
#include "vehicle.hpp"
#include <cstdio>
#include <cmath>
extern std::vector<Matrix> g_mats;
extern int g_drawCalls;
int main(){
  MapSF map; if(!map.Load("assets/map_sf")){printf("FALHA mapa\n");return 1;}
  CarSystem cs; if(!cs.Load("assets/cars")){printf("FALHA carros\n");return 1;}
  float sx,sz; map.FindNear(map.house.x,map.house.z,0.8f,60.f,sx,sz);
  float cx,cz; map.FindNear(sx+8,sz+2,2.6f,40.f,cx,cz);
  int a=cs.Spawn(0,cx,cz,0.f,map); int b=cs.Spawn(1,cx+30,cz,0.f,map);
  printf("carro civil em (%.1f,%.1f) y=%.2f | viatura em (%.1f,%.1f)\n",cx,cz,cs.At(a).y,cx+30,cz);
  float dt=1.f/60; Car& c=cs.At(a);
  // 1) aceleracao em linha reta (pode bater: so mostra a evolucao)
  printf("-- aceleracao (th=1) --\n");
  for(int i=1;i<=240;i++){ cs.Step(c,dt,1.f,0.f,false,map); if(i%60==0) printf("  t=%ds v=%.1f m/s (%.0f km/h) pos=(%.1f,%.1f) yaw=%.2f\n",i/60,c.v,c.v*3.6f,c.x,c.z,c.yaw); }
  // 2) freio de mao
  for(int i=0;i<120;i++) cs.Step(c,dt,0.f,0.f,true,map);
  printf("freio de mao: v=%.2f (esperado 0)\n",c.v);
  // 3) curva para a direita
  float yaw0=c.yaw; for(int i=0;i<90;i++) cs.Step(c,dt,1.f,1.f,false,map);
  printf("curva direita (st=+1, 1.5s): yaw %.2f -> %.2f (esperado diminuir), v=%.1f\n",yaw0,c.yaw,c.v);
  // 4) re
  for(int i=0;i<60;i++) cs.Step(c,dt,0.f,0.f,true,map);
  for(int i=0;i<90;i++) cs.Step(c,dt,-1.f,0.f,false,map);
  printf("re (th=-1, 1.5s): v=%.2f (esperado negativo, min -8)\n",c.v);
  // 5) colisao: carro em campo aberto andando 15 s numa direcao; confere que nunca fica dentro de caixa
  Car& d=cs.At(b); int viol=0; float minv=99,maxv=-99;
  for(int i=0;i<900;i++){ cs.Step(d,dt,1.f,(i/200)%2?0.3f:-0.3f,false,map);
    for(int s=0;s<3;s++){ float px,pz; float cz3[3]={-1.35f,0,1.45f}; CarSystem::LocalXZ(d,0,cz3[s],px,pz); if(!map.IsFree(px,pz,0.9f)) { /* dentro da cidade? */ if(map.Inside(px,pz)) viol++; } }
    minv=fmin(minv,d.v); maxv=fmax(maxv,d.v); }
  printf("viatura 15 s com volante alternando: v em [%.1f,%.1f], quadros com circulo < 0.9 m de uma caixa: %d, pos final (%.1f,%.1f)\n",minv,maxv,viol,d.x,d.z);
  printf("pitch=%.3f roll=%.3f y=%.2f (terreno %.2f)\n",d.pitch,d.roll,d.y,map.HeightAt(d.x,d.z));
  // 6) BoxDistance / LocalXZ: ida e volta
  Car& e=cs.At(a); float px,pz; CarSystem::LocalXZ(e,0.f,e.model->zc,px,pz);
  printf("centro da caixa: dist=%.3f (esperado 0) | 3 m a frente do para-choque: ",cs.BoxDistance(e,px,pz));
  CarSystem::LocalXZ(e,0.f,e.model->zc-(e.model->hl+3.f),px,pz); printf("dist=%.3f (esperado 3.000)\n",cs.BoxDistance(e,px,pz));
  CarSystem::LocalXZ(e,e.model->hw+1.f,e.model->zc,px,pz); printf("1 m ao lado: dist=%.3f (esperado 1.000)\n",cs.BoxDistance(e,px,pz));
  printf("Nearest a 2 m do civil: %d (esperado %d) | a 80 m: %d (esperado -1)\n",cs.Nearest(px,pz,3.f),a,cs.Nearest(e.x+80,e.z,3.f));
  // 7) desenho: chamadas e matrizes
  g_mats.clear(); g_drawCalls=0; cs.Draw();
  printf("DrawMesh: %d chamadas (esperado 10 + 12 = 22)\n",g_drawCalls);
  // 1a matriz = body do carro 0: translacao deve ser a posicao do carro
  Matrix m=g_mats[0]; printf("body[0]: translacao (%.2f,%.2f,%.2f) | carro (%.2f,%.2f,%.2f)\n",m.m12,m.m13,m.m14,e.x,e.y,e.z);
  // a conversao M4 -> Matrix do raylib deve reproduzir a mesma transformacao (coluna-vetor)
  M4 B=cs.BaseMatrix(e); V3 pts[3]={{0.5f,0.3f,-1.f},{-0.7f,1.1f,2.f},{0.f,0.f,0.f}}; float maxerr=0;
  for(auto&q:pts){ V3 w=M4Point(B,q);
    float rx=m.m0*q.x+m.m4*q.y+m.m8*q.z+m.m12, ry=m.m1*q.x+m.m5*q.y+m.m9*q.z+m.m13, rz=m.m2*q.x+m.m6*q.y+m.m10*q.z+m.m14;
    maxerr=fmax(maxerr,fmax(fabs(rx-w.x),fmax(fabs(ry-w.y),fabs(rz-w.z)))); }
  printf("Matrix do raylib vs M4 (3 pontos): erro maximo %.6f\n",maxerr);
  // alguma peca desenhada perto do centro da roda 0 (tolerancia por causa de pitch/roll)
  V3 wc=M4Point(B,e.model->wheelC[0]); bool achou=false;
  for(auto&mm:g_mats) if(fabs(mm.m12-wc.x)<0.01f&&fabs(mm.m13-wc.y)<0.01f&&fabs(mm.m14-wc.z)<0.01f) achou=true;
  printf("peca desenhada exatamente no centro da roda 0 (%.2f,%.2f,%.2f): %s\n",wc.x,wc.y,wc.z,achou?"sim":"NAO");
  return 0; }
