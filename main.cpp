#include "raylib/include/raylib.h"
#include <vector>
#include "raylib/include/raymath.h"
#include <stdio.h>
#include <limits>

using namespace std;

bool floatIsEqual(double a, double b, double epsilon = 1e-6f) {
    return std::fabs(a - b) <= epsilon;
}

class Cubie {
  public:
    Vector3 center;
    Vector3 vertices[8];
    bool isRotating = false;
    RayCollision selection;

    Cubie(Vector3 pos){
      center = pos;
      float half = 0.5;
      vertices[0] = {-half, -half, -half};
      vertices[1] = { half, -half, -half};
      vertices[2] = { half,  half, -half};
      vertices[3] = {-half,  half, -half};
      vertices[4] = {-half, -half,  half};
      vertices[5] = { half, -half,  half};
      vertices[6] = { half,  half,  half};
      vertices[7] = {-half,  half,  half};
    }

    void draw(){
      drawFace(vertices[1],vertices[0],vertices[3],vertices[2],ORANGE);
      drawFace(vertices[4],vertices[5],vertices[6],vertices[7],RED);
      drawFace(vertices[2],vertices[3],vertices[7],vertices[6],YELLOW);
      drawFace(vertices[5],vertices[4],vertices[0],vertices[1],WHITE);
      drawFace(vertices[1],vertices[2],vertices[6],vertices[5],GREEN);
      drawFace(vertices[3],vertices[0],vertices[4],vertices[7],BLUE);

      // outline
    }

    void drawFace(
      Vector3 a,
      Vector3 b,
      Vector3 c,
      Vector3 d,
      Color color
    ){
      float outlineThickness = 0.125f;  // Small inset amount    
    Vector3 faceCenter = (a + b + c + d) * 0.25f;
    Vector3 cntr = Vector3Normalize(faceCenter);
    //printf("center: %f %f %f\n",cntr.x,cntr.y,cntr.z);
    faceCenter -= Vector3({0,0,0})-faceCenter * 0.1; 
    Vector3 aInset = faceCenter + (a - faceCenter) * (1.0f - outlineThickness);
    Vector3 bInset = faceCenter + (b - faceCenter) * (1.0f - outlineThickness);
    Vector3 cInset = faceCenter + (c - faceCenter) * (1.0f - outlineThickness);
    Vector3 dInset = faceCenter + (d - faceCenter) * (1.0f - outlineThickness);
    
    a = center + a;
    b = center + b;
    c = center + c;
    d = center + d;
    aInset = center + aInset;
    bInset = center + bInset;
    cInset = center + cInset;
    dInset = center + dInset;
    
    DrawTriangle3D(a, b, c, BLACK);
    DrawTriangle3D(a, c, d, BLACK);
    auto faceCenterNorma = Vector3Normalize(faceCenter);
    //printf("center: %f %f %f\n",faceCenterNorma.x,faceCenterNorma.y,faceCenterNorma.z);
    DrawTriangle3D(aInset, bInset, cInset, Vector3Equals(selection.normal,faceCenterNorma)? ColorBrightness(color,-0.3) : color);
    DrawTriangle3D(aInset, cInset, dInset, Vector3Equals(selection.normal,faceCenterNorma)? ColorBrightness(color,-0.3) : color);
    }
};

class Rubix {
  public:
    const float ANIM_DURATION = 0.2;
    int n;
    bool isRotating = false;
    float animProgress = 0;
    vector<Cubie> cubies;
    Vector3 rotationAxis;

    Rubix(int n = 3){

      bool isOdd = n % 2;
      for(float i = -n/2; i < n/2 + isOdd; i++){
          for(float j = -n/2; j < n/2 + isOdd; j++){
              for(float k = -n/2; k < n/2 + isOdd; k++){
                  this->cubies.push_back(Cubie((Vector3){i,j,k}));
              }
          }
      }
    }

    void updateSelection(Camera3D& camera){
      for(auto& c : cubies){
        //c.selection.normal = {0,0,0};
        c.selection = {};
      }
      if(isRotating) return;

      Cubie* closestCubie = nullptr;
        RayCollision closestCollision;
        closestCollision.distance = numeric_limits<float>::max();
        for (auto& c : cubies){
            auto ray = GetScreenToWorldRay(GetMousePosition(), camera);
            auto collision = GetRayCollisionBox(ray,
                            (BoundingBox){(Vector3){ c.center.x - 0.5f, c.center.y - 0.5f, c.center.z - 0.5f },
                                          (Vector3){ c.center.x + 0.5f, c.center.y + 0.5f, c.center.z + 0.5f }});
            if (collision.hit && collision.distance < closestCollision.distance){
                closestCubie = &c;
                closestCollision = collision;
            }
            }
        if(closestCubie) closestCubie->selection = closestCollision;

    }

    void updateRotation(float dt){
      if(!isRotating) return;
      for(auto& cubie : cubies){
        if(!cubie.isRotating) continue;

        //cubie.center.x += 1;
        float deltaAngle = dt / ANIM_DURATION * 90;
        cubie.center = Vector3RotateByAxisAngle(cubie.center,rotationAxis,deltaAngle*DEG2RAD);
        for(auto& v : cubie.vertices){
          v = Vector3RotateByAxisAngle(v,rotationAxis,deltaAngle*DEG2RAD);
        }
      }
      animProgress += dt;
      if(animProgress >= ANIM_DURATION){
        // end rotation
        for(auto& cubie : cubies){
          cubie.isRotating = false;
          cubie.center.x = round(cubie.center.x);
          cubie.center.y = round(cubie.center.y);
          cubie.center.z = round(cubie.center.z);
          for(auto& v : cubie.vertices){
            v.x = round(v.x + 0.5) - 0.5;
            v.y = round(v.y + 0.5) - 0.5;
            v.z = round(v.z + 0.5) - 0.5;
          }
        }
        animProgress = 0;
        isRotating = false;
      }
    }

    void updateTurn(){
      if(isRotating) return;
      Cubie* cubie = nullptr;
      for(auto& c : cubies){
        if(c.selection.hit){ 
          cubie = &c;
          continue;
        }
      }
      if(!cubie) return;
      auto x = cubie->selection.normal.x;
      auto y = cubie->selection.normal.y;
      auto z = cubie->selection.normal.z;
      if(IsKeyDown(KEY_W)){
        startRotating(*cubie,{-z+y,0,x});
      }
      else if(IsKeyDown(KEY_S)){
        startRotating(*cubie,{z-y,0,-x});
      }
      else if(IsKeyDown(KEY_A)){
        startRotating(*cubie,{0,-1,0});
        // 
      }
      else if(IsKeyDown(KEY_D)){
        startRotating(*cubie,{0,1,0});
      }
      else if(IsKeyDown(KEY_E)){
        startRotating(*cubie,{-x,-y,-z});
      }
      else if(IsKeyDown(KEY_Q)){
        startRotating(*cubie,{x,y,z});
      }
      
      // whole cube rotation
      else if(IsKeyDown(KEY_I)){
        for(auto& cubie : cubies){
          startRotating(cubie,{-z,0,x});
        }
      }
      else if(IsKeyDown(KEY_K)){
        for(auto& cubie : cubies){
          startRotating(cubie,{z,0,-x});
        }
      }
      else if(IsKeyDown(KEY_J)){
        for(auto& cubie : cubies){
          startRotating(cubie,{0,-1,0});
        }
      }
      else if(IsKeyDown(KEY_L)){
        for(auto& cubie : cubies){
          startRotating(cubie,{0,1,0});
        }
      }
      else if(IsKeyDown(KEY_O)){
        for(auto& cubie : cubies){
          startRotating(cubie,{-x,-y,-z});
        }
      }
      else if(IsKeyDown(KEY_U)){
        for(auto& cubie : cubies){
          startRotating(cubie,{x,y,z});
        }
      }
    }

    void draw(){
        for(auto& cubie : cubies){
          cubie.draw();
        };
      };

    void startRotating(Cubie& cubie, Vector3 axis){
      isRotating = true;
      rotationAxis = axis;
      int targetDot = Vector3DotProduct(cubie.center,axis);
      for(Cubie& c : cubies){
        int dot = Vector3DotProduct(c.center,axis);
        if(floatIsEqual(dot,targetDot)){
          c.isRotating = true;
        }
      }
    }
};

void updateCamera(Camera& camera, Vector2& cameraRotation, float& cameraZoom){
  Vector2 delta = GetMouseDelta();
    cameraRotation.x += delta.x * 0.2f;
    cameraRotation.y += delta.y * 0.2f;
    // Clamp
    if (cameraRotation.y > 89.0f) cameraRotation.y = 89.0f;
    if (cameraRotation.y < -89.0f) cameraRotation.y = -89.0f;
        
    Vector3 pos = {0.0f, 0.0f, cameraZoom};
    pos = Vector3RotateByAxisAngle(pos, (Vector3){0, -1, 0}, cameraRotation.x * DEG2RAD);
    Vector3 axis = Vector3Normalize(Vector3CrossProduct(pos, (Vector3){0, 1, 0}));
    pos = Vector3RotateByAxisAngle(pos, axis, cameraRotation.y * DEG2RAD);
    
    camera.position = pos;
}

int main(){
    int WIDTH = 1920;
    int HEIGHT = 1080;
    int rubiksSize = 3;
      SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WIDTH,HEIGHT,"rubikova kostka");

    Camera3D camera = {
      .position = {0,0,0},
      .target = {0,0,0},
      .up = {0,1,0},
      .fovy = 75,
      .projection = CAMERA_PERSPECTIVE
    };
    Vector2 cameraRotation = {45,45};
    float cameraZoom = 5 + rubiksSize;
    updateCamera(camera,cameraRotation,cameraZoom);

    Rubix rubix(rubiksSize);
    while(!WindowShouldClose()){
      auto dt = GetFrameTime();
      //cameraZoom -= GetMouseWheelMoveV().y * 0.5;
      if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) updateCamera(camera,cameraRotation,cameraZoom);
      BeginDrawing();
      BeginMode3D(camera);

          ClearBackground(LIGHTGRAY);

          rubix.updateSelection(camera);
          rubix.updateTurn();
          rubix.updateRotation(dt);
          rubix.draw();

      EndMode3D();
      EndDrawing();
    }

    CloseWindow();
    return 0;
}