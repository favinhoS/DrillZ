#include "raylib.h"
#include "rlgl.h"
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <vector>
std::vector<float> g_lastPos;  // posicoes do ultimo Draw (todas as malhas)
int g_drawCalls = 0;
void* MemAlloc(unsigned int n){ return calloc(1,n); }
unsigned char* LoadFileData(const char* p,int* n){ FILE* f=fopen(p,"rb"); if(!f){*n=0;return nullptr;} fseek(f,0,SEEK_END); long s=ftell(f); fseek(f,0,SEEK_SET); unsigned char* d=(unsigned char*)malloc(s?s:1); size_t r=fread(d,1,s,f); (void)r; fclose(f); *n=(int)s; return d; }
void UnloadFileData(unsigned char* d){ free(d); }
char* LoadFileText(const char* p){ int n; unsigned char* d=LoadFileData(p,&n); if(!d) return nullptr; char* t=(char*)malloc(n+1); memcpy(t,d,n); t[n]=0; free(d); return t; }
void UnloadFileText(char* t){ free(t); }
bool FileExists(const char* p){ FILE* f=fopen(p,"rb"); if(f){fclose(f);return true;} return false; }
void TraceLog(int,const char* fmt,...){ va_list a; va_start(a,fmt); vprintf(fmt,a); printf("\n"); va_end(a); }
void UploadMesh(Mesh*,bool){} void UnloadMesh(Mesh){}
Material LoadMaterialDefault(){ Material m{}; m.maps=(MaterialMap*)calloc(12,sizeof(MaterialMap)); return m; }
void UnloadMaterial(Material){}
Texture2D LoadTexture(const char*){ Texture2D t{}; t.id=1; return t; }
void UnloadTexture(Texture2D){} void SetTextureWrap(Texture2D,int){} void SetTextureFilter(Texture2D,int){}
std::vector<Matrix> g_mats;
void DrawMesh(Mesh,Material,Matrix m){ g_drawCalls++; g_mats.push_back(m); }
void UpdateMeshBuffer(Mesh,int idx,const void* d,int sz,int){ if(idx==0){ const float* f=(const float*)d; g_lastPos.insert(g_lastPos.end(),f,f+sz/4);} }
void rlDisableBackfaceCulling(){} void rlEnableBackfaceCulling(){}

void rlDisableDepthMask(){} void rlEnableDepthMask(){}

void BeginBlendMode(int){} void EndBlendMode(){} void DrawCylinderEx(Vector3,Vector3,float,float,int,Color){} void DrawSphere(Vector3,float,Color){} void DrawCube(Vector3,float,float,float,Color){}

void DrawSphereEx(Vector3,float,int,int,Color){} void DrawCylinder(Vector3,float,float,float,int,Color){} void DrawCircle3D(Vector3,float,Vector3,float,Color){}
Vector2 GetWorldToScreen(Vector3,Camera3D){return {0,0};} int MeasureText(const char*,int){return 0;} void DrawCircle(int,int,float,Color){} void DrawRectangleLines(int,int,int,int,Color){}
double GetTime(){return 0;} int GetRandomValue(int a,int){return a;}
void DrawText(const char*,int,int,int,Color){} void DrawRectangle(int,int,int,int,Color){}

void DrawLine3D(Vector3,Vector3,Color){} void DrawCubeWires(Vector3,float,float,float,Color){}

void InitAudioDevice(){} bool IsAudioDeviceReady(){return false;} void CloseAudioDevice(){} Sound LoadSoundFromWave(Wave){return Sound{1};} void UnloadWave(Wave){} void UnloadSound(Sound){}
void SetSoundVolume(Sound,float){} void SetSoundPitch(Sound,float){} void PlaySound(Sound){}

void BeginScissorMode(int,int,int,int){} void EndScissorMode(){} Vector2 GetMousePosition(){return {0,0};} Vector2 GetMouseDelta(){return {0,0};} bool IsMouseButtonReleased(int){return false;}
Texture2D LoadTextureFromImage(Image){return Texture2D{};} void UnloadImage(Image){} void DrawTexturePro(Texture2D,Rectangle,Rectangle,Vector2,float,Color){} void DrawTriangle(Vector2,Vector2,Vector2,Color){}
bool IsMouseButtonPressed(int){return false;}
void EnableCursor(){}
int GetCharPressed(){return 0;}
