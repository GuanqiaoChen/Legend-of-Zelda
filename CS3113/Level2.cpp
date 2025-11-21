/**
* Author: Guanqiao Chen
* Assignment: Rise of the AI
* Date due: 2025-11-08, 11:59pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "Level2.h"

Level2::Level2() : Scene { {0.0f}, nullptr } {}
Level2::Level2(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

Level2::~Level2() { shutdown(); }

// Pre‑baked tile layout for Level 2 (30 x 10)
static constexpr unsigned int LEVEL2_DATA[LEVEL2_WIDTH * LEVEL2_HEIGHT] = {
    // row 0
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    // row 1 – outer top wall
    0, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18,  0,
    // row 2 – corridor ceiling
    0, 18,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 18,  0,
    // row 3 – left/right corridor walls + first side rooms
    0, 18,  0,  0,  0,  0, 18,  0,  0,  0, 18,  0,  0,  0,  0,  0,  0,  0, 18,  0,  0,  0, 18,  0,  0,  0,  0,  0, 18,  0,
    // row 4 – solid side room walls
    0, 18,  0,  0,  0,  0, 18,  0,  0,  0, 18,  0,  0,  0,  0,  0,  0,  0, 18,  0,  0,  0, 18,  0,  0,  0,  0,  0, 18,  0,
    // row 5 – decorative pillars in corridor
    0, 18,  0, 22,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0,  0, 22,  0, 22,  0, 22, 18,  0,
    // row 6 – lower corridor
    0, 18,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 18,  0,
    // row 7 – outer bottom wall
    0, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18,  0,
    // row 8
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    // row 9
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

void Level2::initialise()
{
    mGameState.nextSceneID = 0;
    mKeyFound          = false;
    mKeyCollected      = false;
    mKeyCollectionTimer = 0.0f;

    // Copy baked level layout
    for (int i = 0; i < LEVEL2_WIDTH * LEVEL2_HEIGHT; ++i)
        mLevelData[i] = LEVEL2_DATA[i];

    mGameState.bgm = LoadMusicStream("assets/game/looped_background_music.wav");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);

    mGameState.jumpSound = LoadSound("assets/game/player_jump_sound.wav");

    mGameState.map = new Map(
        LEVEL2_WIDTH, LEVEL2_HEIGHT,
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

    // Setup chests with a random count
    mActiveChestCount = GetRandomValue(3, Level2::MAX_CHESTS);
    mChestWithKeyIndex = GetRandomValue(0, mActiveChestCount - 1);
    for (int i = 0; i < Level2::MAX_CHESTS; ++i)
    {
        mChestOpened[i] = false;
        float x = mOrigin.x - 350.0f + i * 170.0f;
        float y = mOrigin.y;
        mChests[i] = new Entity({x, y}, {80.0f,80.0f}, "assets/game/chest.png", ATLAS, {1.0f,4.0f}, {{RIGHT,{0}}}, NPC);
        mChests[i]->setColliderDimensions({50.0f,40.0f});

        if (i >= mActiveChestCount)
        {
            mChests[i]->deactivate();
        }
    }
    mKeyEntity = new Entity({0,0}, {80.0f,80.0f}, "assets/game/keys.png", PLAYER);
    mKeyEntity->deactivate();

    mGameState.camera = { 0 };
    mGameState.camera.target = mGameState.xochitl->getPosition();
    mGameState.camera.offset = mOrigin;
    mGameState.camera.rotation = 0.0f;
    mGameState.camera.zoom = 1.0f;
}

void Level2::update(float deltaTime)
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

    // Chest interaction
    for (int i = 0; i < mActiveChestCount; ++i)
    {
        if (!mChestOpened[i])
        {
            float dist = Vector2Distance(mGameState.xochitl->getPosition(), mChests[i]->getPosition());
            if (dist < 80.0f && IsKeyPressed(KEY_E))
            {
                mChestOpened[i] = true;
                // Fully open chest using right‑most frame
                mChests[i]->setAnimationAtlas({{RIGHT, {3}}});
                if (i == mChestWithKeyIndex)
                {
                    mKeyEntity->setPosition(mChests[i]->getPosition());
                    mKeyEntity->activate();
                    mKeyFound = true;
                }
            }
        }
    }

    if (mKeyEntity->isActive() && !mKeyCollected)
    {
        float d = Vector2Distance(mGameState.xochitl->getPosition(), mKeyEntity->getPosition());
        if (d < 60.0f)
        {
            mKeyCollected = true;
            mKeyCollectionTimer = 1.5f;
        }
    }

    if (mKeyCollected)
    {
        mKeyCollectionTimer -= deltaTime;
        if (mKeyCollectionTimer <= 0.0f)
        {
            mKeyEntity->deactivate();
            mGameState.nextSceneID = 3;
        }
    }

    // Camera follows player
    Vector2 currentPlayerPosition = { mGameState.xochitl->getPosition().x, mOrigin.y };
    panCamera(&mGameState.camera, &currentPlayerPosition);
}

void Level2::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    mGameState.map->render();
    mGameState.xochitl->render();
    for (int i = 0; i < mActiveChestCount; ++i)
        mChests[i]->render();
    if (mKeyEntity && mKeyEntity->isActive()) mKeyEntity->render();
}

void Level2::shutdown()
{
    delete mGameState.xochitl;
    delete mGameState.map;
    for (int i = 0; i < MAX_CHESTS; ++i) delete mChests[i];
    delete mKeyEntity;

    UnloadMusicStream(mGameState.bgm);
    UnloadSound(mGameState.jumpSound);
}

