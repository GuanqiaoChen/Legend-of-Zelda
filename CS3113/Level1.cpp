/**
* Author: Guanqiao Chen
* Assignment: Rise of the AI
* Date due: 2025-11-08, 11:59pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "Level1.h"

Level1::Level1() : Scene { {0.0f}, nullptr } {}
Level1::Level1(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

Level1::~Level1() { shutdown(); }

// Pre‑baked tile layout for Level 1 (30 x 10)
static constexpr unsigned int LEVEL1_DATA[LEVEL1_WIDTH * LEVEL1_HEIGHT] = {
    // row 0
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    // row 1 – top wall
    0, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,  0,
    // row 2 – left/right walls
    0, 12,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 12,  0,
    // row 3 – doorway and side alcove entrances
    0, 12,  0,  0, 12, 12,  0,  0,  0,  0, 12, 12, 12,  0,  0,  0,  0, 12, 12, 12,  0,  0,  0,  0, 12, 12,  0,  0, 12,  0,
    // row 4 – alcoves
    0, 12,  0,  0, 12,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 12,  0,  0,  0, 12,  0,
    // row 5 – centre room
    0, 12,  0,  0, 12,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 12,  0,  0,  0, 12,  0,
    // row 6 – pillars
    0, 12,  0,  0, 12,  0,  0, 22,  0,  0,  0,  0,  0, 22,  0,  0,  0,  0,  0, 22,  0,  0,  0,  0, 12,  0,  0,  0, 12,  0,
    // row 7 – floor with lower alcove walls
    0, 12,  0,  0, 12, 12,  0,  0,  0,  0, 12, 12, 12,  0,  0,  0,  0, 12, 12, 12,  0,  0,  0,  0, 12, 12,  0,  0, 12,  0,
    // row 8 – bottom wall
    0, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,  0,
    // row 9
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

void Level1::initialise()
{
    mGameState.nextSceneID = 0;
    mKeyFound          = false;
    mKeyCollected      = false;
    mKeyCollectionTimer = 0.0f;

    // Copy baked tile layout into level data
    for (int i = 0; i < LEVEL1_WIDTH * LEVEL1_HEIGHT; ++i)
        mLevelData[i] = LEVEL1_DATA[i];

    mGameState.bgm = LoadMusicStream("assets/game/looped_background_music.wav");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);

    mGameState.jumpSound = LoadSound("assets/game/player_jump_sound.wav");

    mGameState.map = new Map(
        LEVEL1_WIDTH, LEVEL1_HEIGHT,
        (unsigned int *) mLevelData,
        "assets/game/Dungeon_Tileset.png",
        TILE_DIMENSION,
        10, 10,  
        mOrigin
    );

    // Player uses a 10x6 sprite sheet:
    //  - Row 0: walk down
    //  - Row 1: walk right
    //  - Row 2: walk up
    // We reuse the right-facing row for LEFT for now.
    std::map<Direction, std::vector<int>> playerAnimationAtlas = {
        {DOWN,  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9}},        // row 0
        {RIGHT, {10, 11, 12, 13, 14, 15, 16, 17, 18, 19}},        // row 1
        {UP,    {20, 21, 22, 23, 24, 25, 26, 27, 28, 29}},        // row 2
        {LEFT,  {10, 11, 12, 13, 14, 15, 16, 17, 18, 19}}         // reuse right row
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
    // Top-down movement – no gravity.
    mGameState.xochitl->setAcceleration({0.0f, 0.0f});
    mGameState.xochitl->setSpeed(200);

    // --- Setup chests ---
    // Random number of chests between 3 and MAX_CHESTS
    mActiveChestCount = GetRandomValue(3, Level1::MAX_CHESTS);

    // decide which chest will have the key among active ones
    mChestWithKeyIndex = GetRandomValue(0, mActiveChestCount - 1);

    for (int i = 0; i < Level1::MAX_CHESTS; ++i)
    {
        mChestOpened[i] = false;

        // place chests across the level (only first mActiveChestCount are used)
        float x = mOrigin.x - 400.0f + i * 170.0f;
        float y = mOrigin.y;
        mChests[i] = new Entity(
            { x, y },
            { 80.0f, 80.0f },
            "assets/game/chest.png",
            ATLAS,
            {1.0f, 4.0f},
            std::map<Direction, std::vector<int>>{{RIGHT, {0}}},
            NPC
        );
        mChests[i]->setFrameSpeed(10);
        mChests[i]->setColliderDimensions({50.0f, 40.0f});

        if (i >= mActiveChestCount)
        {
            // Deactivate unused chests so they don't appear.
            mChests[i]->deactivate();
        }
    }

    // Key entity (initially inactive) – make it visually larger
    mKeyEntity = new Entity({0,0}, {80.0f,80.0f}, "assets/game/keys.png", PLAYER);
    mKeyEntity->deactivate();

    mGameState.camera = { 0 };
    mGameState.camera.target = mGameState.xochitl->getPosition();
    mGameState.camera.offset = mOrigin;
    mGameState.camera.rotation = 0.0f;
    mGameState.camera.zoom = 1.0f;
}

void Level1::update(float deltaTime)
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

    // Chest interaction: open chest when near and E pressed
    for (int i = 0; i < mActiveChestCount; ++i)
    {
        if (!mChestOpened[i])
        {
            float dist = Vector2Distance(mGameState.xochitl->getPosition(), mChests[i]->getPosition());
            if (dist < 80.0f && IsKeyPressed(KEY_E))
            {
                // open chest fully (use right‑most frame in atlas)
                mChestOpened[i] = true;
                mChests[i]->setAnimationAtlas({{RIGHT, {3}}});

                if (i == mChestWithKeyIndex)
                {
                    // spawn key on chest
                    mKeyEntity->setPosition(mChests[i]->getPosition());
                    mKeyEntity->activate();
                    mKeyFound = true;
                }
            }
        }
    }

    // Pickup key if touching it – then wait a short delay before changing level
    if (mKeyEntity->isActive() && !mKeyCollected)
    {
        float d = Vector2Distance(mGameState.xochitl->getPosition(), mKeyEntity->getPosition());
        if (d < 60.0f)
        {
            // Mark that the key was collected, but keep the scene around
            // briefly so the player can see it.
            mKeyCollected = true;
            mKeyCollectionTimer = 1.5f; // seconds before changing level
        }
    }

    // After the delay, hide key and advance to next scene
    if (mKeyCollected)
    {
        mKeyCollectionTimer -= deltaTime;
        if (mKeyCollectionTimer <= 0.0f)
        {
            mKeyEntity->deactivate();
            mGameState.nextSceneID = 2;
        }
    }

    // Camera follows player (lock vertically to the centre of the map)
    Vector2 currentPlayerPosition = { mGameState.xochitl->getPosition().x, mOrigin.y };
    panCamera(&mGameState.camera, &currentPlayerPosition);
}

void Level1::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    mGameState.map->render();
    mGameState.xochitl->render();
    for (int i = 0; i < mActiveChestCount; ++i)
        mChests[i]->render();

    if (mKeyEntity && mKeyEntity->isActive()) mKeyEntity->render();
}

void Level1::shutdown()
{
    delete mGameState.xochitl;
    delete mGameState.map;
    for (int i = 0; i < MAX_CHESTS; ++i) {
        delete mChests[i];
    }
    delete mKeyEntity;

    UnloadMusicStream(mGameState.bgm);
    UnloadSound(mGameState.jumpSound);
}

