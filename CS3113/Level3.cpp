/**
* Author: Guanqiao Chen
* Assignment: Rise of the AI
* Date due: 2025-11-08, 11:59pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "Level3.h"

Level3::Level3() : Scene { {0.0f}, nullptr } {}
Level3::Level3(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

Level3::~Level3() { shutdown(); }

// Pre‑baked tile layout for Level 3 (30 x 10)
static constexpr unsigned int LEVEL3_DATA[LEVEL3_WIDTH * LEVEL3_HEIGHT] = {
    // row 0
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    // row 1 – outer top wall
    0, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20,  0,
    // row 2 – upper platforms
    0, 20,  0,  0,  0,  0,  0,  0, 22, 22, 22,  0,  0,  0,  0,  0, 22, 22, 22,  0,  0,  0,  0,  0,  0,  0,  0,  0, 20,  0,
    // row 3 – central elevated room
    0, 20,  0,  0, 24, 24, 24,  0,  0,  0,  0,  0, 24, 24, 24,  0,  0,  0,  0,  0, 24, 24, 24,  0,  0,  0,  0,  0, 20,  0,
    // row 4 – corridor
    0, 20,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 20,  0,
    // row 5 – decorative pillars
    0, 20,  0, 22,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0, 22,  0, 22, 20,  0,
    // row 6 – lower corridor
    0, 20,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 20,  0,
    // row 7 – outer bottom wall
    0, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20,  0,
    // row 8
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    // row 9
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

void Level3::initialise()
{
    mGameState.nextSceneID = 0;

    for (int i = 0; i < LEVEL3_WIDTH * LEVEL3_HEIGHT; ++i)
        mLevelData[i] = LEVEL3_DATA[i];

    mGameState.bgm = LoadMusicStream("assets/game/looped_background_music.wav");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);

    mGameState.jumpSound = LoadSound("assets/game/player_jump_sound.wav");

    mGameState.map = new Map(
        LEVEL3_WIDTH, LEVEL3_HEIGHT,
        (unsigned int *) mLevelData,
        "assets/game/Dungeon_Tileset.png",
        TILE_DIMENSION,
        10, 10,  
        mOrigin
    );

    std::map<Direction, std::vector<int>> playerAnimationAtlas = {
        {DOWN,  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9}},
        {RIGHT, {10, 11, 12, 13, 14, 15, 16, 17, 18, 19}},
        {UP,    {20, 21, 22, 23, 24, 25, 26, 27, 28, 29}},
        {LEFT,  {10, 11, 12, 13, 14, 15, 16, 17, 18, 19}}
    };

    mGameState.xochitl = new Entity(
        {mOrigin.x - 500.0f, mOrigin.y - 150.0f},
        {120.0f, 120.0f},
        "assets/game/player.png",
        ATLAS,
        {10.0f, 6.0f},
        playerAnimationAtlas,
        PLAYER
    );
    mGameState.xochitl->setDirection(DOWN); 
    mGameState.xochitl->setFrameSpeed(Entity::DEFAULT_FRAME_SPEED);
    mGameState.xochitl->setColliderDimensions({60.0f, 60.0f});
    mGameState.xochitl->setAcceleration({0.0f, 0.0f});
    mGameState.xochitl->setSpeed(200);

    mGameState.camera = { 0 };
    mGameState.camera.target = mGameState.xochitl->getPosition();
    mGameState.camera.offset = mOrigin;
    mGameState.camera.rotation = 0.0f;
    mGameState.camera.zoom = 1.0f;
}

void Level3::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    // Update player
    mGameState.xochitl->update(
        deltaTime,
        nullptr,
        mGameState.map,
        nullptr,
        0
    );

    // Camera follows player
    Vector2 currentPlayerPosition = { mGameState.xochitl->getPosition().x, mOrigin.y };
    panCamera(&mGameState.camera, &currentPlayerPosition);
}

void Level3::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    mGameState.map->render();
    mGameState.xochitl->render();
}

void Level3::shutdown()
{
    delete mGameState.xochitl;
    delete mGameState.map;

    UnloadMusicStream(mGameState.bgm);
    UnloadSound(mGameState.jumpSound);
}

