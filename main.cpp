/**
* Author: Guanqiao Chen
* Assignment: Rise of the AI
* Date due: 2025-11-08, 11:59pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "CS3113/MenuScene.h"
#include "CS3113/Level1.h"
#include "CS3113/Level2.h"
#include "CS3113/Level3.h"

// Global Constants
constexpr int SCREEN_WIDTH     = 2000,
              SCREEN_HEIGHT    = 1200,
              FPS              = 120,
              NUMBER_OF_LEVELS = 3;

constexpr Vector2 ORIGIN      = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };
            
constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;

// Global Variables
AppStatus gAppStatus   = RUNNING;
float gPreviousTicks   = 0.0f,
      gTimeAccumulator = 0.0f;

Scene *gCurrentScene = nullptr;
MenuScene *gMenuScene = nullptr;
Level1 *gLevel1 = nullptr;
Level2 *gLevel2 = nullptr;
Level3 *gLevel3 = nullptr;

int gCurrentLevel = 0; 

Sound gWalkSound;
Sound gJumpSound;
Sound gDeathSound;

// Function Declarations
void switchToScene(Scene *scene);
void initialise();
void processInput();
void update();
void render();
void shutdown();

void switchToScene(Scene *scene)
{   
    gCurrentScene = scene;
    gCurrentScene->initialise();
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Adventure Quest");
    InitAudioDevice();

    // Load sound effects
    gWalkSound = LoadSound("assets/game/player_walk_sound.wav");
    gJumpSound = LoadSound("assets/game/player_jump_sound.wav");
    gDeathSound = LoadSound("assets/game/player_death_sound.wav");

    // Create scenes
    gMenuScene = new MenuScene(ORIGIN, "#1a1a2e");
    gLevel1 = new Level1(ORIGIN, "#16213e");
    gLevel2 = new Level2(ORIGIN, "#0f3460");
    gLevel3 = new Level3(ORIGIN, "#533483");

    switchToScene(gMenuScene);

    SetTargetFPS(FPS);
}

void processInput() 
{
    if (gCurrentLevel == 0) return; // Menu handles its own input

    Entity *player = gCurrentScene->getState().xochitl;
    player->resetMovement();

    // Top-down style controls: WASD to move in 4 directions.
    if (IsKeyDown(KEY_A))
    {
        player->moveLeft();
    }
    if (IsKeyDown(KEY_D))
    {
        player->moveRight();
    }
    if (IsKeyDown(KEY_W))
    {
        player->moveUp();
    }
    if (IsKeyDown(KEY_S))
    {
        player->moveDown();
    }

    if (GetLength(player->getMovement()) > 1.0f) 
        player->normaliseMovement();

    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;
}

void update() 
{
    float ticks = (float) GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks  = ticks;

    deltaTime += gTimeAccumulator;

    if (deltaTime < FIXED_TIMESTEP)
    {
        gTimeAccumulator = deltaTime;
        return;
    }

    while (deltaTime >= FIXED_TIMESTEP)
    {
        gCurrentScene->update(FIXED_TIMESTEP);
        deltaTime -= FIXED_TIMESTEP;
    }

    if (gCurrentLevel != 0)
    {
        Entity* player = gCurrentScene->getState().xochitl;
        const float EPS = 1e-2f;
        
        if (player != nullptr) 
        {
            bool grounded = player->isCollidingBottom();
            bool movingX  = fabsf(player->getVelocity().x) > EPS;
        
            if (grounded && movingX) {
                if (!IsSoundPlaying(gWalkSound)) PlaySound(gWalkSound);
            } else {
                if (IsSoundPlaying(gWalkSound))  StopSound(gWalkSound);
            }
        }
    }

    // Handle scene transitions
    int nextSceneID = gCurrentScene->getState().nextSceneID;
    
    if (nextSceneID != 0)
    {
        if (IsSoundPlaying(gWalkSound)) StopSound(gWalkSound);

        if (nextSceneID == 1 && gCurrentLevel == 0) // Start game from menu
        {
            gCurrentLevel = 1;
            switchToScene(gLevel1);
        }
        else if (nextSceneID > 0) // Go to next level
        {
            gCurrentLevel = nextSceneID;
            switch (nextSceneID)
            {
                case 1:
                    switchToScene(gLevel1);
                    break;
                case 2:
                    switchToScene(gLevel2);
                    break;
                case 3:
                    switchToScene(gLevel3);
                    break;
            }
        }
    }

}

void render()
{
    BeginDrawing();
    
    if (gCurrentLevel == 0)
    {
        // Menu rendering
        gCurrentScene->render();
    }
    else
    {
        // Game rendering
        BeginMode2D(gCurrentScene->getState().camera);
        gCurrentScene->render();
        EndMode2D();
    }
    
    EndDrawing();
}

void shutdown() 
{
    delete gMenuScene;
    delete gLevel1;
    delete gLevel2;
    delete gLevel3;

    UnloadSound(gWalkSound);
    UnloadSound(gJumpSound);
    UnloadSound(gDeathSound);

    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        render();
    }

    shutdown();

    return 0;
}
