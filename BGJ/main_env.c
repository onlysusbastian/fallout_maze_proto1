#include "raylib.h"
#include "raymath.h"
//#include "rcamera.h"

//----------------------------------------------------------------------------------
// Defines and Macros
//----------------------------------------------------------------------------------
#define GRAVITY         32.0f
#define MAX_SPEED       20.0f
#define CROUCH_SPEED     5.0f
#define JUMP_FORCE      12.0f
#define MAX_ACCEL      150.0f
#define FRICTION         0.86f
#define AIR_DRAG         0.98f
#define CONTROL         15.0f
#define CROUCH_HEIGHT    0.0f
#define STAND_HEIGHT     1.0f
#define BOTTOM_HEIGHT    0.5f

//----------------------------------------------------------------------------------
// Types and Structures
//----------------------------------------------------------------------------------
typedef struct {
    Vector3 position;
    Vector3 velocity;
    Vector3 dir;
    bool isGrounded;
} Body;

//for detecting the game over flag
static bool game_over = false;


typedef struct {
    float health;
    float energy;
    float immunity;
} Stats;

typedef enum { PICKUP_CIGARETTE, PICKUP_FOOD, PICKUP_MEDICINE } PickupType;

typedef struct {
    Vector3 position;
    PickupType type;
    bool active;
} Pickup;

//----------------------------------------------------------------------------------
// Global Variables
//----------------------------------------------------------------------------------
static Vector2 sensitivity = { 0.001f, 0.001f };

static Body player = { 0 };
static Stats stats = { 100.0f, 100.0f, 0.0f };

static Vector2 lookRotation = { 0 };
static float headTimer = 0.0f;
static float walkLerp = 0.0f;
static float headLerp = STAND_HEIGHT;
static Vector2 lean = { 0 };

static Pickup pickups[3] = {
    {{5, 1, 5}, PICKUP_CIGARETTE, true},
    {{-5, 1, -5}, PICKUP_FOOD, true},
    {{0, 1, -8}, PICKUP_MEDICINE, true}
};

//----------------------------------------------------------------------------------
// Function declarations
//----------------------------------------------------------------------------------
static void DrawLevel(void);
static void UpdateCameraAngle(Camera* camera);
static void UpdateBody(Body* body, float rot, char side, char forward, bool jumpPressed, bool crouchHold);

//----------------------------------------------------------------------------------
// Main
//----------------------------------------------------------------------------------
int main(void)
{
    const int screenWidth = 1920;
    const int screenHeight = 1080;

    InitWindow(screenWidth, screenHeight, "brackey demo");

    Camera camera = { 0 };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.position = (Vector3){ 0.0f, BOTTOM_HEIGHT + headLerp, 0.0f };

    UpdateCameraAngle(&camera);
    DisableCursor();
    SetTargetFPS(60);

    // Main loop
    while (!WindowShouldClose())
    {
        float delta = GetFrameTime();

        // Mouse look
        Vector2 mouseDelta = GetMouseDelta();
        lookRotation.x -= mouseDelta.x * sensitivity.x;
        lookRotation.y += mouseDelta.y * sensitivity.y;

        // Movement input
        char sideway = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
        char forward = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
        bool crouching = IsKeyDown(KEY_LEFT_CONTROL);
        UpdateBody(&player, lookRotation.x, sideway, forward, IsKeyPressed(KEY_SPACE), crouching);

        // Drain energy if moving
        if(!game_over){
            if (forward != 0 || sideway != 0) {
                stats.energy -= 5.0f * delta;
                if (stats.energy < 0) stats.energy = 0;
            }
            if (stats.health <= 0 || stats.energy <= 0)
            {
                game_over = true;
            }
        }
        // Update head + camera position
        headLerp = Lerp(headLerp, (crouching ? CROUCH_HEIGHT : STAND_HEIGHT), 20.0f * delta);
        camera.position = (Vector3){
            player.position.x,
            player.position.y + (BOTTOM_HEIGHT + headLerp),
            player.position.z,
        };

        if (player.isGrounded && ((forward != 0) || (sideway != 0))) {
            headTimer += delta * 3.0f;
            walkLerp = Lerp(walkLerp, 1.0f, 10.0f * delta);
            camera.fovy = Lerp(camera.fovy, 55.0f, 5.0f * delta);
        }
        else {
            walkLerp = Lerp(walkLerp, 0.0f, 10.0f * delta);
            camera.fovy = Lerp(camera.fovy, 60.0f, 5.0f * delta);
        }

        lean.x = Lerp(lean.x, sideway * 0.02f, 10.0f * delta);
        lean.y = Lerp(lean.y, forward * 0.015f, 10.0f * delta);

        // Pickup collision
        for (int i = 0; i < 3; i++) {
            if (pickups[i].active && Vector3Distance(player.position, pickups[i].position) < 2.0f) {
                switch (pickups[i].type) {
                case PICKUP_CIGARETTE:
                    stats.energy += 20;
                    stats.health -= 10;
                    break;
                case PICKUP_FOOD:
                    if (GetRandomValue(0, 100) < 20) stats.health -= 30;
                    else stats.health += 25;
                    break;
                case PICKUP_MEDICINE:
                    stats.immunity += 1;
                    stats.energy -= 15;
                    stats.health -= 10;
                    break;
                }
                if (stats.health < 0) stats.health = 0;
                if (stats.energy < 0) stats.energy = 0;
                pickups[i].active = false;
            }
        }

        UpdateCameraAngle(&camera);

        // Drawing
        BeginDrawing();
        ClearBackground(RAYWHITE);

        BeginMode3D(camera);
        DrawLevel();
        // Draw pickups
        for (int i = 0; i < 3; i++) {
            if (!pickups[i].active) continue;
            Color c = RED;
            if (pickups[i].type == PICKUP_FOOD) c = GREEN;
            if (pickups[i].type == PICKUP_MEDICINE) c = BLUE;
            DrawCube(pickups[i].position, 1, 1, 1, c);
            DrawCubeWires(pickups[i].position, 1, 1, 1, BLACK);
        }
        EndMode3D();

        // HUD
        DrawRectangle(5, 5, 330, 75, Fade(SKYBLUE, 0.5f));
        DrawRectangleLines(5, 5, 330, 75, BLUE);
        DrawText("Move: WASD | Jump: Space | Crouch: Ctrl", 15, 15, 10, BLACK);
        DrawText(TextFormat("Vel: %06.3f", Vector2Length((Vector2) { player.velocity.x, player.velocity.z })), 15, 30, 10, BLACK);

        DrawRectangle(5, 85, 200, 70, Fade(LIGHTGRAY, 0.5f));
        DrawRectangleLines(5, 85, 200, 70, DARKGRAY);
        DrawText(TextFormat("Health: %.0f", stats.health), 15, 95, 20, RED);
        DrawText(TextFormat("Energy: %.0f", stats.energy), 15, 115, 20, ORANGE);
        DrawText(TextFormat("Immunity: %.0f", stats.immunity), 15, 135, 20, BLUE);

        if (game_over) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
            DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2, screenHeight / 2 - 60, 60, RED);
            DrawText("Press R to Restart", screenWidth / 2 - MeasureText("Press R to Restart", 30) / 2, screenHeight / 2 + 20, 30, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}

//----------------------------------------------------------------------------------
// Functions
//----------------------------------------------------------------------------------
void UpdateBody(Body* body, float rot, char side, char forward, bool jumpPressed, bool crouchHold)
{
    Vector2 input = (Vector2){ (float)side, (float)-forward };
    float delta = GetFrameTime();

    if (!body->isGrounded) body->velocity.y -= GRAVITY * delta;

    if (body->isGrounded && jumpPressed) {
        body->velocity.y = JUMP_FORCE;
        body->isGrounded = false;
    }

    Vector3 front = (Vector3){ sinf(rot), 0.f, cosf(rot) };
    Vector3 right = (Vector3){ cosf(-rot), 0.f, sinf(-rot) };

    Vector3 desiredDir = (Vector3){ input.x * right.x + input.y * front.x, 0.0f, input.x * right.z + input.y * front.z, };
    body->dir = Vector3Lerp(body->dir, desiredDir, CONTROL * delta);

    float decel = (body->isGrounded ? FRICTION : AIR_DRAG);
    Vector3 hvel = (Vector3){ body->velocity.x * decel, 0.0f, body->velocity.z * decel };

    float hvelLength = Vector3Length(hvel);
    if (hvelLength < (MAX_SPEED * 0.01f)) hvel = (Vector3){ 0 };

    float speed = Vector3DotProduct(hvel, body->dir);
    float maxSpeed = (crouchHold ? CROUCH_SPEED : MAX_SPEED);
    float accel = Clamp(maxSpeed - speed, 0.f, MAX_ACCEL * delta);
    hvel.x += body->dir.x * accel;
    hvel.z += body->dir.z * accel;

    body->velocity.x = hvel.x;
    body->velocity.z = hvel.z;

    body->position.x += body->velocity.x * delta;
    body->position.y += body->velocity.y * delta;
    body->position.z += body->velocity.z * delta;

    if (body->position.y <= 0.0f) {
        body->position.y = 0.0f;
        body->velocity.y = 0.0f;
        body->isGrounded = true;
    }
}

static void UpdateCameraAngle(Camera* camera)
{
    const Vector3 up = (Vector3){ 0.0f, 1.0f, 0.0f };
    const Vector3 targetOffset = (Vector3){ 0.0f, 0.0f, -1.0f };

    Vector3 yaw = Vector3RotateByAxisAngle(targetOffset, up, lookRotation.x);

    float maxAngleUp = Vector3Angle(up, yaw) - 0.001f;
    if (-(lookRotation.y) > maxAngleUp) { lookRotation.y = -maxAngleUp; }

    float maxAngleDown = Vector3Angle(Vector3Negate(up), yaw) * -1.0f + 0.001f;
    if (-(lookRotation.y) < maxAngleDown) { lookRotation.y = -maxAngleDown; }

    Vector3 right = Vector3Normalize(Vector3CrossProduct(yaw, up));
    float pitchAngle = -lookRotation.y - lean.y;
    pitchAngle = Clamp(pitchAngle, -PI / 2 + 0.0001f, PI / 2 - 0.0001f);
    Vector3 pitch = Vector3RotateByAxisAngle(yaw, right, pitchAngle);

    float headSin = sinf(headTimer * PI);
    const float stepRotation = 0.01f;
    camera->up = Vector3RotateByAxisAngle(up, pitch, headSin * stepRotation + lean.x);

    const float bobSide = 0.1f;
    const float bobUp = 0.15f;
    Vector3 bobbing = Vector3Scale(right, headSin * bobSide);
    bobbing.y = fabsf(cosf(headTimer * PI) * bobUp);

    camera->position = Vector3Add(camera->position, Vector3Scale(bobbing, walkLerp));
    camera->target = Vector3Add(camera->position, pitch);
}

static void DrawLevel(void)
{
    const int floorExtent = 25;
    const float tileSize = 5.0f;
    const Color tileColor1 = (Color){ 150, 200, 200, 255 };

    for (int y = -floorExtent; y < floorExtent; y++) {
        for (int x = -floorExtent; x < floorExtent; x++) {
            if ((y & 1) && (x & 1)) {
                DrawPlane((Vector3) { x* tileSize, 0.0f, y* tileSize }, (Vector2) { tileSize, tileSize }, tileColor1);
            }
            else if (!(y & 1) && !(x & 1)) {
                DrawPlane((Vector3) { x* tileSize, 0.0f, y* tileSize }, (Vector2) { tileSize, tileSize }, LIGHTGRAY);
            }
        }
    }

    const Vector3 towerSize = (Vector3){ 16.0f, 32.0f, 16.0f };
    const Color towerColor = (Color){ 150, 200, 200, 255 };

    Vector3 towerPos = (Vector3){ 16.0f, 16.0f, 16.0f };
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.x *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.z *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.x *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    DrawSphere((Vector3) { 300.0f, 300.0f, 0.0f }, 100.0f, RED);
}
