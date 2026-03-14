#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <ctime>
#include <cstdlib>
#include <sstream>
#include <iomanip>
#include <memory>
#include <cmath>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 550;
const float INITIAL_SPEED = 5.0f;
const float SPEED_INCREASE = 0.1f;
const int NUM_LANES = 4;
const float LANE_HEIGHT = 100.0f;
const float LANE_START_Y = 150.0f;

enum GameState { MENU, PLAYING, GAME_OVER };

class Button {
public:
    sf::RectangleShape shape;
    std::unique_ptr<sf::Text> text;
    sf::Color normalColor, hoverColor;
    bool isHovered = false;

    void setup(sf::Font& font, std::string label, float x, float y, float w, float h) {
        shape.setSize({w, h});
        shape.setPosition({x, y});
        normalColor = sf::Color(139, 69, 139);
        hoverColor = sf::Color(186, 85, 211);
        shape.setFillColor(normalColor);
        shape.setOutlineThickness(3);
        shape.setOutlineColor(sf::Color(255, 105, 180));

        text = std::make_unique<sf::Text>(font);
        text->setString(label);
        text->setCharacterSize(28);
        text->setFillColor(sf::Color(255, 240, 245));
        auto b = text->getLocalBounds();
        text->setPosition({x + (w - b.size.x) / 2, y + (h - b.size.y) / 2 - 5});
    }

    void update(sf::Vector2i mousePos) {
        isHovered = shape.getGlobalBounds().contains(sf::Vector2f(mousePos));
        shape.setFillColor(isHovered ? hoverColor : normalColor);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
        if (text) window.draw(*text);
    }
};

class Player {
public:
    std::shared_ptr<sf::Texture> tex[3];
    std::unique_ptr<sf::Sprite> sprite;
    sf::RectangleShape fallback;
    int lane = 1;
    float targetY = 0, moveSpeed = 10.0f, animTimer = 0;
    int frame = 0;
    bool loaded = false;

    Player() {
        for (int i = 0; i < 3; i++) tex[i] = std::make_shared<sf::Texture>();
        fallback.setSize({80, 90});
        fallback.setFillColor(sf::Color(138, 255, 226));

        if (tex[0]->loadFromFile("player1.png")) {
            tex[1]->loadFromFile("player2.png");
            tex[2]->loadFromFile("player3.png");
            sprite = std::make_unique<sf::Sprite>(*tex[0]);
            sprite->setScale({0.7f, 0.7f});
            loaded = true;
        }
        updatePosition();
    }

    void moveUp() { if (lane > 0) { lane--; updateTarget(); } }
    void moveDown() { if (lane < NUM_LANES - 1) { lane++; updateTarget(); } }

    void updateTarget() {
        targetY = LANE_START_Y + lane * LANE_HEIGHT +
                  (LANE_HEIGHT - (loaded ? sprite->getGlobalBounds().size.y : fallback.getSize().y)) / 2;
    }

    void updatePosition() {
        updateTarget();
        if (loaded) sprite->setPosition({100.0f, targetY});
        else fallback.setPosition({100.0f, targetY});
    }

    void update(float dt) {
        if (loaded) {
            auto pos = sprite->getPosition();
            if (std::abs(pos.y - targetY) > 1.0f) {
                sprite->setPosition({pos.x, pos.y + ((targetY > pos.y) ? moveSpeed : -moveSpeed)});
            }
            animTimer += dt;
            if (animTimer > 0.1f) {
                frame = (frame + 1) % 3;
                sprite->setTexture(*tex[frame]);
                animTimer = 0;
            }
        } else {
            auto pos = fallback.getPosition();
            if (std::abs(pos.y - targetY) > 1.0f) {
                fallback.setPosition({pos.x, pos.y + ((targetY > pos.y) ? moveSpeed : -moveSpeed)});
            }
        }
    }

    sf::FloatRect getBounds() { return loaded ? sprite->getGlobalBounds() : fallback.getGlobalBounds(); }
    void draw(sf::RenderWindow& w) { if (loaded) w.draw(*sprite); else w.draw(fallback); }
};

class Enemy {
public:
    std::shared_ptr<sf::Texture> tex[2];
    std::unique_ptr<sf::Sprite> sprite;
    sf::RectangleShape fallback;
    float speed, animTimer = 0, floatOff = 0, floatTimer = 0;
    int lane, frame = 0;
    bool isGhost, loaded = false;

    Enemy(float spd, int ln, bool ghost = false) : speed(spd), lane(ln), isGhost(ghost) {
        for (int i = 0; i < 2; i++) tex[i] = std::make_shared<sf::Texture>();
        fallback.setSize({80, 90});
        fallback.setFillColor(isGhost ? sf::Color(186, 85, 211) : sf::Color(255, 69, 169));

        std::string file = isGhost ? "ghost" : "zombie";
        if (tex[0]->loadFromFile(file + "1.png")) {
            tex[1]->loadFromFile(file + "2.png");
            sprite = std::make_unique<sf::Sprite>(*tex[0]);
            sprite->setScale({0.5f, 0.5f});
            loaded = true;
        }

        float y = LANE_START_Y + lane * LANE_HEIGHT +
                  (LANE_HEIGHT - (loaded ? sprite->getGlobalBounds().size.y : fallback.getSize().y)) / 2;
        if (loaded) sprite->setPosition({(float)WINDOW_WIDTH, y});
        else fallback.setPosition({(float)WINDOW_WIDTH, y});
    }

    void update(float dt) {
        if (loaded) {
            auto pos = sprite->getPosition();
            animTimer += dt;
            if (animTimer > 0.15f) {
                frame = (frame + 1) % 2;
                sprite->setTexture(*tex[frame]);
                animTimer = 0;
            }
            if (isGhost) {
                floatTimer += dt * 5;
                floatOff = std::sin(floatTimer) * 10;
                float y = LANE_START_Y + lane * LANE_HEIGHT + (LANE_HEIGHT - sprite->getGlobalBounds().size.y) / 2;
                sprite->setPosition({pos.x - speed, y + floatOff});
            } else {
                sprite->setPosition({pos.x - speed, pos.y});
            }
        } else {
            auto pos = fallback.getPosition();
            if (isGhost) {
                floatTimer += dt * 5;
                floatOff = std::sin(floatTimer) * 10;
                fallback.setPosition({pos.x - speed, LANE_START_Y + lane * LANE_HEIGHT + (LANE_HEIGHT - fallback.getSize().y) / 2 + floatOff});
            } else {
                fallback.setPosition({pos.x - speed, pos.y});
            }
        }
    }

    bool isOffScreen() { return (loaded ? sprite->getPosition().x : fallback.getPosition().x) < -100; }
    sf::FloatRect getBounds() { return loaded ? sprite->getGlobalBounds() : fallback.getGlobalBounds(); }
    void draw(sf::RenderWindow& w) { if (loaded) w.draw(*sprite); else w.draw(fallback); }
};

std::string formatTime(float sec) {
    int m = (int)sec / 60, s = (int)sec % 60, ms = (int)((sec - (int)sec) * 100);
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << m << ":" << std::setw(2) << s << "." << std::setw(2) << ms;
    return ss.str();
}

int main() {
    srand(time(0));
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Zombie Runner");
    window.setFramerateLimit(60);

    sf::Texture bgTex;
    std::unique_ptr<sf::Sprite> bgSprite;
    if (bgTex.loadFromFile("background.jpg")) {
        bgSprite = std::make_unique<sf::Sprite>(bgTex);
        bgSprite->setScale({(float)WINDOW_WIDTH / bgTex.getSize().x, (float)WINDOW_HEIGHT / bgTex.getSize().y});
        bgSprite->setColor(sf::Color(180, 140, 200, 255));
    }

    sf::Font font;
    bool fontLoaded = font.openFromFile("Kinder Cold.ttf") || font.openFromFile("C:/Windows/Fonts/arial.ttf");

    sf::SoundBuffer collBuf, moveBuf;
    bool collSound = collBuf.loadFromFile("collide.wav");
    bool moveSound = moveBuf.loadFromFile("change.wav");
    sf::Sound collisionSound(collBuf), moveSound2(moveBuf);

    GameState state = MENU;
    Player player;
    std::vector<Enemy> enemies;
    float gameSpeed = INITIAL_SPEED, enemyTimer = 0, enemySpawnTime = 60.0f;
    float survivalTime = 0, bestTime = 0;
    sf::Clock gameClock, deltaClock;
    bool upPressed = false, downPressed = false;

    Button startBtn, restartBtn;
    if (fontLoaded) {
        startBtn.setup(font, "START GAME", WINDOW_WIDTH/2 - 100, WINDOW_HEIGHT/2 + 50, 200, 60);
        restartBtn.setup(font, "RESTART", WINDOW_WIDTH/2 - 100, WINDOW_HEIGHT/2 + 60, 200, 60);
    }

    auto makeText = [&](std::string str, int size, sf::Color col, float x, float y) {
        auto t = std::make_unique<sf::Text>(font);
        t->setString(str);
        t->setCharacterSize(size);
        t->setFillColor(col);
        if (x >= 0) {
            auto b = t->getLocalBounds();
            t->setPosition({x >= 1 ? x : (WINDOW_WIDTH - b.size.x) / 2 + x, y});
        } else {
            t->setPosition({-x, y});
        }
        return t;
    };

    std::unique_ptr<sf::Text> titleTxt, creatorsTxt, controlsTxt, timeTxt, speedTxt;
    std::unique_ptr<sf::Text> gameOverTxt, finalScoreTxt, bestScoreTxt;

    if (fontLoaded) {
        titleTxt = makeText("ZOMBIE RUNNER", 60, sf::Color(255, 69, 169), 0, 100);
        titleTxt->setStyle(sf::Text::Bold);
        creatorsTxt = makeText("Created by:\nMuhammad Ammar & Usama Ahmed Narejo", 22, sf::Color(255, 240, 245), 0, 200);
        controlsTxt = makeText("Controls: UP Arrow = Move Up | DOWN Arrow = Move Down", 20, sf::Color(138, 255, 226), 0, 280);
        timeTxt = makeText("", 24, sf::Color(255, 240, 245), -10, 10);
        speedTxt = makeText("", 20, sf::Color(255, 240, 245), -10, 40);
        gameOverTxt = makeText("GAME OVER!", 56, sf::Color(255, 69, 169), 0, 150);
        gameOverTxt->setStyle(sf::Text::Bold);
        finalScoreTxt = makeText("", 28, sf::Color(255, 215, 0), 0, 250);
        bestScoreTxt = makeText("", 24, sf::Color(138, 255, 226), 0, 290);
    }

    std::vector<sf::RectangleShape> lanes;
    for (int i = 0; i <= NUM_LANES; i++) {
        sf::RectangleShape line({(float)WINDOW_WIDTH, 2});
        line.setFillColor(sf::Color(186, 85, 211, 150));
        line.setPosition({0, LANE_START_Y + i * LANE_HEIGHT});
        lanes.push_back(line);
    }

    while (window.isOpen()) {
        float dt = deltaClock.restart().asSeconds();
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);

        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) window.close();
                if (state == PLAYING) {
                    if (key->code == sf::Keyboard::Key::Up && !upPressed) {
                        player.moveUp(); upPressed = true;
                        if (moveSound) moveSound2.play();
                    }
                    if (key->code == sf::Keyboard::Key::Down && !downPressed) {
                        player.moveDown(); downPressed = true;
                        if (moveSound) moveSound2.play();
                    }
                }
            }

            if (auto* key = event->getIf<sf::Event::KeyReleased>()) {
                if (key->code == sf::Keyboard::Key::Up) upPressed = false;
                if (key->code == sf::Keyboard::Key::Down) downPressed = false;
            }

            if (auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (click->button == sf::Mouse::Button::Left) {
                    if (state == MENU && startBtn.isHovered) {
                        state = PLAYING;
                        gameClock.restart();
                    } else if (state == GAME_OVER && restartBtn.isHovered) {
                        player = Player();
                        enemies.clear();
                        gameSpeed = INITIAL_SPEED;
                        enemyTimer = survivalTime = 0;
                        state = PLAYING;
                        gameClock.restart();
                    }
                }
            }
        }

        if (state == MENU) startBtn.update(mousePos);
        if (state == GAME_OVER) restartBtn.update(mousePos);

        if (state == PLAYING) {
            survivalTime = gameClock.getElapsedTime().asSeconds();
            player.update(dt);

            gameSpeed = INITIAL_SPEED + survivalTime * SPEED_INCREASE;
            enemySpawnTime = std::max(25.0f, 60.0f - survivalTime * 0.5f);

            if (++enemyTimer >= enemySpawnTime) {
                enemies.push_back(Enemy(gameSpeed, rand() % NUM_LANES, (rand() % 100) < 30));
                enemyTimer = 0;
            }

            for (size_t i = 0; i < enemies.size(); i++) {
                enemies[i].update(dt);
                if (player.getBounds().findIntersection(enemies[i].getBounds()).has_value()) {
                    state = GAME_OVER;
                    if (survivalTime > bestTime) bestTime = survivalTime;
                    if (collSound) collisionSound.play();
                }
                if (enemies[i].isOffScreen()) enemies.erase(enemies.begin() + i--);
            }
        }
        window.clear(sf::Color(45, 20, 60));

        if (state == MENU && fontLoaded) {
            window.draw(*titleTxt);
            window.draw(*creatorsTxt);
            window.draw(*controlsTxt);
            startBtn.draw(window);
        } else {
            if (bgSprite) window.draw(*bgSprite);
            for (auto& l : lanes) window.draw(l);
            for (auto& e : enemies) e.draw(window);
            player.draw(window);

            if (fontLoaded) {
                if (state == PLAYING) {
                    timeTxt->setString("Time: " + formatTime(survivalTime));
                    speedTxt->setString("Speed: " + std::to_string((int)gameSpeed));
                    window.draw(*timeTxt);
                    window.draw(*speedTxt);
                } else if (state == GAME_OVER) {
                    window.draw(*gameOverTxt);
                    finalScoreTxt->setString("Your Time: " + formatTime(survivalTime));
                    auto b = finalScoreTxt->getLocalBounds();
                    finalScoreTxt->setPosition({(WINDOW_WIDTH - b.size.x) / 2, 250});
                    window.draw(*finalScoreTxt);
                    bestScoreTxt->setString("Best Time: " + formatTime(bestTime));
                    b = bestScoreTxt->getLocalBounds();
                    bestScoreTxt->setPosition({(WINDOW_WIDTH - b.size.x) / 2, 290});
                    window.draw(*bestScoreTxt);
                    restartBtn.draw(window);
                }
            }
        }

        window.display();
    }

    return 0;
}
