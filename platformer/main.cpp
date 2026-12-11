#include <fstream>
#include <algorithm>
#include <cmath>
#include <vector>
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"

std::string gResourcePath = "./assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;

/**
 * This file was made with help of AI-assitance
 * includeing map loading, entity initialization,
 * scene integration, menu screens, particle effects, level
 * progression, rendering integration and compilation fixes.
 * The implementation was reviewed, modified and tested by
 * the project team. See ABOUT.TXT.
 */
void LoadMap(Scene& scene, const std::string& path, const std::string& file, float parallax = 1.0f) {
    std::ifstream input(path + file);
    if (!input)
        throw std::runtime_error("Missing map: " + path + file);

    std::string word;
    int dictionary = 0;
    if (!(input >> word >> dictionary) ||
        word != "dictionary" ||
        (dictionary != 1 && dictionary != 2))
        throw std::runtime_error("Invalid map header: " + file);

    struct Tile {
        ECSEngine::SpriteID sprite;
        ECSEngine::Rect hit;
    };
    std::unordered_map<char, Tile> tiles;

    int originX = 0, originY = 0, tileW = 0, tileH = 0;
    int gridW = 0, gridH = 0;

    while (input >> word) {
        if (word == "map") {
            std::string origin, tile, size;
            input >> origin >> originX >> originY
                  >> tile >> tileW >> tileH
                  >> size >> gridW >> gridH;
            if (!input || origin != "origin" ||
                tile != "tile" || size != "size" ||
                tileW <= 0 || tileH <= 0 ||
                gridW <= 0 || gridH <= 0)
                throw std::runtime_error("Invalid map metadata");
            break;
        }

        if (word.size() != 1)
            throw std::runtime_error("Invalid map symbol");

        std::string image;
        int x, y, w, h, bx=0, by=0, bw=0, bh=0;
        input >> image >> x >> y >> w >> h;
        if (dictionary == 2)
            input >> bx >> by >> bw >> bh;
        if (!input)
            throw std::runtime_error("Invalid dictionary entry");

        auto sprite = scene.GetSpriteManager().RegisterTexture(
            path + image, {{float(x),float(y)},float(w),float(h)}
        );
        tiles.emplace(word[0], Tile{
            sprite, {{float(bx),float(by)},float(bw),float(bh)}
        });
    }

    if (!input || gridW <= 0)
        throw std::runtime_error("Missing map grid");

    std::string row;
    std::getline(input, row);
    auto& entities = scene.GetEntityManager();

    for (int y = 0; y < gridH; ++y) {
        if (!std::getline(input, row))
            throw std::runtime_error("Short map grid");
        if (!row.empty() && row.back() == '\r')
            row.pop_back();
        if (row.size() != static_cast<size_t>(gridW))
            throw std::runtime_error("Invalid map row width");

        for (int x = 0; x < gridW; ++x) {
            if (row[x] == '.') continue;
            auto found = tiles.find(row[x]);
            if (found == tiles.end())
                throw std::runtime_error("Unknown map tile");

            const auto entity =
                entities.CreateEntity(std::string(1,row[x]));
            ECSEngine::Point2D position{
                float(originX+x*tileW),
                float(originY+y*tileH)
            };

            entities.AddComponent(
                entity, ECSEngine::LocationComponent{position});
            
            entities.AddComponent(
                entity, ECSEngine::SpriteComponent{
                    found->second.sprite,
                    {{0.f,0.f},float(tileW),float(tileH)}, true, parallax,
                    row[x] == 'G' ? "shader1" : "",
                    false, 0, 0, 1, 0, std::vector{found->second.sprite}
                });

            if (dictionary == 2 &&
                found->second.hit.width > 0.f &&
                found->second.hit.height > 0.f) {
                ECSEngine::CollisionComponent collision{};
                collision.staticEntity = (row[x] != 'G');
                collision.doesDamage = (row[x] == 'x');
                collision.collisionBox = found->second.hit;
                collision.previousCollisionBox = {
                    {position.x + collision.collisionBox.topLeft.x,
                     position.y + collision.collisionBox.topLeft.y},
                    collision.collisionBox.width,
                    collision.collisionBox.height
                };
                entities.AddComponent(entity, collision);
            }

            if (dictionary == 2 && row[x] == 'S') {
                const auto star =
                    scene.GetSpriteManager().RegisterTexture(
                        path + "spritesheet-tiles-default.png",
                        {{640.f,320.f},64.f,64.f});
                entities.AddComponent(
                    entity, ECSEngine::SpawnComponent{
                        entity,"star",star,60,2500,100
                    });
            }
        }
    }
}

using GameEngineView = ECSEngine::EngineView<COMPONENTS>;
//std::shared_ptr<Scene> MakeGameplayScene(GameEngineView& engine);
constexpr int kLevelCount = 5;
constexpr int kStarsPerLevel = 16;

std::shared_ptr<Scene> MakeGameplayScene(GameEngineView& engine, int level = 1);

class MenuSystem : public ECSEngine::System<COMPONENTS> {
public:
    explicit MenuSystem(bool paused, bool won = false): mPaused(paused), mWon(won) { //explicit MenuSystem(bool paused) : mPaused(paused) {
        if (!mFont.openFromFile(gResourcePath + "menu.ttf")) {
            throw std::runtime_error("Missing menu font: menu.ttf");
        }
        if (!mBackground.loadFromFile(gResourcePath + "menu.png")) {
            throw std::runtime_error("Missing menu background: menu.png");
        }
    }

    const std::string& GetName() const override {
        static const std::string name("MenuSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        GameEngineView* engine, Scene* scene) override
    {
        
        sf::Sprite background(mBackground);
        const auto size = scene->GetWindowManager().GetWindow()->getSize();
        const auto textureSize = mBackground.getSize();

            background.setScale({
                float(size.x) / textureSize.x,
                float(size.y) / textureSize.y
            });
            background.setColor(sf::Color(150, 150, 150));
            scene->GetWindowManager().GetWindow()->draw(background);
            sf::Text text(mFont, 
            mPaused ? "PAUSED\nPress ESC to resume"
            : mWon ? "YOU WIN!\nAll five levels completed\nPress ENTER to exit"
            : "MAIN MENU\nCollect 16 stars in each of five levels\n"
            "Arrows: move   Z: jump   C: dash\nPress ENTER to play", 32);

        text.setPosition({100.f, 100.f});
        scene->GetWindowManager().GetWindow()->draw(text);

        const auto key = mPaused ? ECSEngine::Key::Escape
                                 : ECSEngine::Key::Enter;

        if (engine->GetKeydown()[key] &&
            !engine->GetLastKeydown()[key]) {

            if (!mPaused && !mWon) { //if (!mPaused) {
                engine->AddScene(MakeGameplayScene(*engine));
            }

            return ECSEngine::kExit;
        }

        return ECSEngine::kContinue;
    }

private:
    bool mPaused;
    bool mWon;
    sf::Font mFont;
    sf::Texture mBackground;
};

class PauseInputSystem : public ECSEngine::System<COMPONENTS> {
public:
    const std::string& GetName() const override {
        static const std::string name("PauseInputSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        GameEngineView* engine, Scene*) override
    {
        if (engine->GetKeydown()[ECSEngine::Key::Escape] &&
            !engine->GetLastKeydown()[ECSEngine::Key::Escape]) {

            auto pauseScene = engine->MakeScene();

            pauseScene->GetSystemManager().AddSystem(
                std::make_unique<MenuSystem>(true));

            engine->AddScene(pauseScene);
        }

        return ECSEngine::kContinue;
    }
};

class ParticleSystem : public ECSEngine::System<COMPONENTS> {
    struct Particle {
        ECSEngine::Point2D position, velocity;
        int life;
    };

    EntityID mPlayer, mScore;
    int mLastScore = 0;
    std::vector<Particle> mParticles;

public:
    ParticleSystem(EntityID player, EntityID score)
        : mPlayer(player), mScore(score) {}

    const std::string& GetName() const override {
        static const std::string name("ParticleSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(GameEngineView*, Scene* scene) override {
        auto& em = scene->GetEntityManager();
        const int score = em.GetComponent<ECSEngine::ScoreComponent>(mScore).score;

        if (score > mLastScore) {
            const auto pos = em.GetComponent<ECSEngine::LocationComponent>(mPlayer).loc;

            for (int i = 0; i < 12; ++i) {
                const float angle = i * 6.2831853f / 12.f;

                mParticles.push_back({
                    {pos.x + 32.f, pos.y + 32.f},
                    {std::cos(angle) * 3.f, std::sin(angle) * 3.f},
                    30
                });
            }
        }

        mLastScore = score;

        auto& window = scene->GetWindowManager();
        sf::RectangleShape shape;
        shape.setFillColor(sf::Color(255, 215, 0));

        for (auto& p : mParticles) {
            p.position.x += p.velocity.x;
            p.position.y += p.velocity.y;
            p.velocity.y += 0.1f;
            --p.life;

            const auto rect = window.WorldToWindow(
                {p.position, 6.f, 6.f}, 1.f);

            shape.setPosition({rect.topLeft.x, rect.topLeft.y});
            shape.setSize({rect.width, rect.height});
            window.GetWindow()->draw(shape);
        }

        mParticles.erase(
            std::remove_if(mParticles.begin(), mParticles.end(),
                [](const Particle& p) { return p.life <= 0; }),
            mParticles.end());

        return ECSEngine::kContinue;
    }
};

class LevelSystem : public ECSEngine::System<COMPONENTS> {
    int mLevel;
    EntityID mScore;
    sf::Font mFont;

public:
    LevelSystem(int level, EntityID score)
        : mLevel(level), mScore(score) {
        if (!mFont.openFromFile(gResourcePath + "menu.ttf")) {
            throw std::runtime_error("Missing menu font: menu.ttf");
        }
    }

    const std::string& GetName() const override {
        static const std::string name("LevelSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        GameEngineView* engine, Scene* scene) override
    {
        const int score = scene->GetEntityManager()
            .GetComponent<ECSEngine::ScoreComponent>(mScore).score;

        sf::Text text(mFont,
            "Level " + std::to_string(mLevel) + "/" +
            std::to_string(kLevelCount) + " - Collect " +
            std::to_string(kStarsPerLevel) + " stars", 24);

        text.setPosition({125.f, 16.f});
        scene->GetWindowManager().GetWindow()->draw(text);

        if (score < kStarsPerLevel)
            return ECSEngine::kContinue;

        if (mLevel < kLevelCount) {
            engine->AddScene(MakeGameplayScene(*engine, mLevel + 1));
        } else {
            auto victoryScene = engine->MakeScene();

            victoryScene->GetSystemManager().AddSystem(
                std::make_unique<MenuSystem>(false, true));

            engine->AddScene(victoryScene);
        }

        return ECSEngine::kExit;
    }
};

std::shared_ptr<Scene> MakeGameplayScene(GameEngineView& engine, int level) {
    auto gameplayScene = engine.MakeScene();
    auto& scene = *gameplayScene;
    // Load sounds
    auto& sound = scene.GetSoundManager();
    sound.RegisterSound(gResourcePath+"sfx_jump.ogg","jump");
    sound.RegisterSound(gResourcePath+"footstep_grass_003.ogg","land");
    sound.RegisterSound(gResourcePath+"footstep_snow_001.ogg","wall");
    sound.RegisterSound(gResourcePath+"sfx_gem.ogg","star");

    //Load Shaders
    auto& shaderManager = scene.GetShaderManager();
    shaderManager.RegisterShader(gResourcePath+"shader1.frag", "shader1");
    shaderManager.RegisterShader(gResourcePath+"shader2.frag", "shader2");

    // Load maps
    LoadMap(scene,gResourcePath,"mountains.map", 0.2f);
    LoadMap(scene,gResourcePath,"sky.map", 0.5f);
    LoadMap(scene, gResourcePath, 
        level == 1 ? "world.map" : "world" + std::to_string(level) + ".map", 1.0f);

    // Place player
    auto& em = scene.GetEntityManager();
    const auto player = em.CreateEntity("player");
    const ECSEngine::Point2D start{800.f,576.f};
    em.AddComponent(player,ECSEngine::LocationComponent{start});
    em.AddComponent(player,ECSEngine::MovementComponent{{0.f,0.f}});
    em.AddComponent(player,ECSEngine::GravityComponent{{0.f,1.25f}});
    em.AddComponent(player,ECSEngine::RespawnComponent{start});
    em.AddComponent(player,ECSEngine::InputComponent{player});

    ECSEngine::CollisionComponent playerHit{};
    playerHit.collisionBox={{12.f,6.f},40.f,58.f};
    playerHit.previousCollisionBox={{start.x+12.f,start.y+6.f},40.f,58.f};
    em.AddComponent(player,playerHit);

    const auto playerSprite = scene.GetSpriteManager().RegisterTexture(gResourcePath+"spritesheet-characters-default.png", {{0.f,0.f},128.f,128.f});
    const auto playerSprite1 = scene.GetSpriteManager().RegisterTexture(gResourcePath+"spritesheet-characters-default.png", {{0.f,128.f},128.f,128.f});
    em.AddComponent(player,ECSEngine::SpriteComponent{playerSprite,{{0.f,0.f},64.f,64.f},true,1.0f,"",true, 10, 0, 2, 0, std::vector{playerSprite, playerSprite1}});

    // Setup score component
    ECSEngine::ScoreComponent score{};
    for (int digit=0; digit<10; ++digit) score.digitTextureID[digit] = scene.GetSpriteManager().RegisterTexture(gResourcePath+"spritesheet-tiles-default.png", {{832.f,float((13-digit)*64)},64.f,64.f});
    for (int i=0; i<3; ++i) {
        const auto id=em.CreateEntity("score digit"); 
        score.digitID[2-i]=id;
        //em.AddComponent(id,ECSEngine::SpriteComponent{score.digitTextureID[0], {{16.f+float(i)*32.f,16.f},32.f,32.f},false, 1.0f, "shader2"});
        em.AddComponent(id,ECSEngine::SpriteComponent{
            score.digitTextureID[0],
            {{16.f+float(i)*32.f,16.f},32.f,32.f},
            false, 1.0f, "shader2",
            false, 0, 0, 1, 0, {}
        });
    }
    const auto scoreEntity=em.CreateEntity("score");
    em.AddComponent(scoreEntity,score);

    // Setup Camera
    const auto cameraId=em.CreateEntity("camera");
    ECSEngine::CameraComponent camera{};
    camera.position={800.f,384.f};
    camera.worldUnitsPerPixel=1.f;
    camera.speed=0.15f;
    em.AddComponent(cameraId,camera);
    em.AddComponent(cameraId,ECSEngine::CameraFollower{player});
    em.AddComponent(cameraId,ECSEngine::CameraShake{0,{0.f,0.f}});
    scene.GetWindowManager().SetWorldCenter(camera.position);

    // Add all systems
    auto& sm = scene.GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ParticleSystem>(player, scoreEntity));
    sm.AddSystem(std::make_unique<LevelSystem>(level, scoreEntity));
    sm.AddSystem(std::make_unique<PauseInputSystem>());
    return gameplayScene;
}

int main(int argc, char* argv[]) { 
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    Engine engine(1024, 768, "Test Engine");

    auto menuScene = engine.MakeScene();
    menuScene->GetSystemManager().AddSystem(
        std::make_unique<MenuSystem>(false));

    engine.AddScene(menuScene);
    engine.Run();
    return 0;
}
