#pragma once
typedef struct Vector2{float x,y;}Vector2; typedef struct Vector3{float x,y,z;}Vector3;
typedef struct Color{unsigned char r,g,b,a;}Color; typedef struct Matrix{float m0,m4,m8,m12,m1,m5,m9,m13,m2,m6,m10,m14,m3,m7,m11,m15;}Matrix;
typedef struct Texture{unsigned int id;int width,height,mipmaps,format;}Texture,Texture2D;
typedef struct Shader{unsigned int id;int*locs;}Shader;
typedef struct Mesh{int vertexCount,triangleCount;float*vertices;float*texcoords;float*texcoords2;float*normals;float*tangents;unsigned char*colors;unsigned short*indices;float*animVertices;float*animNormals;unsigned char*boneIds;float*boneWeights;Matrix*boneMatrices;int boneCount;unsigned int vaoId;unsigned int*vboId;}Mesh;
typedef struct MaterialMap{Texture2D texture;Color color;float value;}MaterialMap;
typedef struct Material{Shader shader;MaterialMap*maps;float params[4];}Material;
typedef struct Camera3D{Vector3 position,target,up;float fovy;int projection;}Camera3D;typedef Camera3D Camera;
enum{LOG_INFO=3,LOG_WARNING=4,LOG_ERROR=5};enum{MATERIAL_MAP_DIFFUSE=0};enum{TEXTURE_WRAP_REPEAT=0};enum{TEXTURE_FILTER_BILINEAR=1};
enum{FLAG_VSYNC_HINT=0x40,FLAG_MSAA_4X_HINT=0x20,FLAG_WINDOW_RESIZABLE=4};enum{CAMERA_PERSPECTIVE=0};
enum{KEY_W=87,KEY_S=83,KEY_D=68,KEY_A=65,KEY_SPACE=32,KEY_LEFT_CONTROL=341,KEY_LEFT_SHIFT=340,KEY_F1=290,KEY_F2=291};
#define RED Color{230,41,55,255}
#define YELLOW Color{253,249,0,255}
#define BLUE Color{0,121,241,255}
#define GREEN Color{0,228,48,255}
#define BLACK Color{0,0,0,255}
void*MemAlloc(unsigned int);unsigned char*LoadFileData(const char*,int*);void UnloadFileData(unsigned char*);
char*LoadFileText(const char*);void UnloadFileText(char*);bool FileExists(const char*);void TraceLog(int,const char*,...);
void UploadMesh(Mesh*,bool);void UnloadMesh(Mesh);Material LoadMaterialDefault();void UnloadMaterial(Material);
Texture2D LoadTexture(const char*);void SetTextureWrap(Texture2D,int);void SetTextureFilter(Texture2D,int);void DrawMesh(Mesh,Material,Matrix);
void SetConfigFlags(unsigned int);void InitWindow(int,int,const char*);void SetTargetFPS(int);const char*GetApplicationDirectory();
void CloseWindow();bool WindowShouldClose();float GetFrameTime();bool IsKeyDown(int);bool IsKeyPressed(int);Vector2 GetMouseDelta();
void UpdateCameraPro(Camera*,Vector3,Vector3,float);void BeginDrawing();void EndDrawing();void ClearBackground(Color);
void BeginMode3D(Camera3D);void EndMode3D();void DrawCubeWiresV(Vector3,Vector3,Color);void DrawCube(Vector3,float,float,float,Color);
void DrawFPS(int,int);void DrawText(const char*,int,int,int,Color);void DisableCursor();

enum{KEY_C=67,KEY_K=75,KEY_F3=292};
enum{TEXTURE_FILTER_POINT=0};
#define WHITE Color{255,255,255,255}
void UpdateMeshBuffer(Mesh,int,const void*,int,int);void UnloadTexture(Texture2D);
int GetTouchPointCount();int GetTouchPointId(int);Vector2 GetTouchPosition(int);int GetScreenWidth();int GetScreenHeight();
void DrawCircleV(Vector2,float,Color);void DrawCircleLines(int,int,float,Color);

enum{KEY_E=69};

enum{MOUSE_BUTTON_LEFT=0,MOUSE_BUTTON_RIGHT=1};enum{KEY_ONE=49,KEY_F=70,KEY_R=82,KEY_F5=294};enum{BLEND_ADDITIVE=1};
bool IsMouseButtonDown(int);float GetMouseWheelMove();void DrawRectangle(int,int,int,int,Color);
void BeginBlendMode(int);void EndBlendMode();void DrawCylinderEx(Vector3,Vector3,float,float,int,Color);void DrawSphere(Vector3,float,Color);

enum{KEY_Q=81};
void DrawSphereEx(Vector3,float,int,int,Color);void DrawCylinder(Vector3,float,float,float,int,Color);void DrawCircle3D(Vector3,float,Vector3,float,Color);
Vector2 GetWorldToScreen(Vector3,Camera3D);int MeasureText(const char*,int);void DrawCircle(int,int,float,Color);void DrawRectangleLines(int,int,int,int,Color);
double GetTime();int GetRandomValue(int,int);

void DrawLine3D(Vector3,Vector3,Color);void DrawCubeWires(Vector3,float,float,float,Color);

typedef struct Wave{unsigned frameCount,sampleRate,sampleSize,channels;void*data;}Wave;
typedef struct Sound{unsigned frameCount;}Sound;
void InitAudioDevice();bool IsAudioDeviceReady();void CloseAudioDevice();Sound LoadSoundFromWave(Wave);void UnloadWave(Wave);void UnloadSound(Sound);
void SetSoundVolume(Sound,float);void SetSoundPitch(Sound,float);void PlaySound(Sound);

typedef struct Rectangle{float x,y,width,height;}Rectangle;
typedef struct Image{void*data;int width,height,mipmaps,format;}Image;
enum{PIXELFORMAT_UNCOMPRESSED_R8G8B8A8=7};
void BeginScissorMode(int,int,int,int);void EndScissorMode();Vector2 GetMousePosition();Vector2 GetMouseDelta();bool IsMouseButtonReleased(int);
Texture2D LoadTextureFromImage(Image);void UnloadImage(Image);void DrawTexturePro(Texture2D,Rectangle,Rectangle,Vector2,float,Color);void DrawTriangle(Vector2,Vector2,Vector2,Color);void* MemAlloc(unsigned);
enum{KEY_ESCAPE=256,KEY_ENTER=257,KEY_DOWN=264,KEY_UP=265,KEY_TWO=50,KEY_THREE=51,KEY_B=66,KEY_H=72,KEY_G=71};
bool IsMouseButtonPressed(int);
void EnableCursor();
int GetCharPressed();
enum{KEY_BACKSPACE=259};
enum{KEY_F4=293};
