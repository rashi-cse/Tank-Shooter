// 2D Tank Shooter Game (SFML 3 compliant)
#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <iostream>

constexpr float PI = 3.14159265f;

struct Bullet {
    sf::CircleShape shape;
    sf::Vector2f velocity;
    float lifetime; // seconds
    bool fromPlayer;

    Bullet(sf::Vector2f pos, sf::Vector2f vel, bool playerOwned)
        : velocity(vel), lifetime(2.f), fromPlayer(playerOwned) 
    {
        shape.setRadius(5.f);
        shape.setFillColor(playerOwned ? sf::Color::Yellow : sf::Color::Red);
        shape.setOrigin(sf::Vector2f(5.f, 5.f));
        shape.setPosition(pos);
    }

    void update(float dt) {
        shape.move(velocity * dt);
        lifetime -= dt;
    }
    bool isDead() const {
        return lifetime <= 0.f;
    }
};

struct Tank {
    sf::RectangleShape body;
    sf::RectangleShape turret;
    float speed;
    float turretRotation; // degrees
    int health;
    bool isPlayer;

    Tank(sf::Vector2f pos, bool player)
        : speed(player ? 200.f : 140.f), turretRotation(0.f), health(100), isPlayer(player)
    {
        body.setSize({50.f, 40.f});
        body.setOrigin(sf::Vector2f(25.f, 20.f));
        body.setPosition(pos);
        body.setFillColor(player ? sf::Color::Green : sf::Color(200, 0, 0));

        turret.setSize({40.f, 10.f});
        turret.setOrigin(sf::Vector2f(5.f, 5.f));
        turret.setFillColor(sf::Color::Black);
        turret.setPosition(pos);
    }

    void move(sf::Vector2f delta) {
        body.move(delta);
        turret.move(delta);
    }

    void rotateBody(float angle) {
        body.rotate(sf::degrees(angle));
        turretRotation += angle;
    }

    void setTurretRotation(float angle) {
        turretRotation = angle;
        turret.setRotation(sf::degrees(angle));
    }

    void updateTurretPosition() {
        turret.setPosition(body.getPosition());
    }
};

float vectorLength(sf::Vector2f v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

sf::Vector2f normalize(sf::Vector2f v) {
    float len = vectorLength(v);
    if (len != 0)
        return v / len;
    return {0.f, 0.f};
}

// Convert degrees to radians
float deg2rad(float degrees) {
    return degrees * PI / 180.f;
}

sf::Vector2f rotateVector(sf::Vector2f v, float degrees) {
    float rad = deg2rad(degrees);
    float cosA = std::cos(rad);
    float sinA = std::sin(rad);
    return {v.x * cosA - v.y * sinA, v.x * sinA + v.y * cosA};
}

int main() {
    constexpr unsigned int WIN_W = 900;
    constexpr unsigned int WIN_H = 700;
    sf::RenderWindow window(sf::VideoMode({WIN_W, WIN_H}), "SFML 3 - 2D Tank Shooter");
    window.setFramerateLimit(60);

    std::srand(static_cast<unsigned>(std::time(nullptr)));

    Tank player({WIN_W / 2.f, WIN_H / 2.f}, true);

    std::vector<Tank> enemies;
    float enemySpawnTimer = 0.f;
    const float enemySpawnInterval = 3.f;

    std::vector<Bullet> bullets;
    float playerShootCooldown = 0.f;

    sf::Font font;
    if (!font.openFromFile("/System/Library/Fonts/Supplemental/Arial.ttf") &&
        !font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") &&
        !font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf"))
    {
        std::cerr << "Warning: Could not load fonts. UI text may not render properly.\n";
    }

    sf::Text healthText(font, "Health: 100", 28);
    healthText.setFillColor(sf::Color::White);
    healthText.setPosition(sf::Vector2f(10.f, 10.f));

    sf::Text scoreText(font, "Score: 0", 28);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition(sf::Vector2f(10.f, 50.f));

    int score = 0;

    sf::Clock clock;

    auto spawnEnemy = [&]() {
        float x = 0.f, y = 0.f;
        int edge = std::rand() % 4;
        switch (edge) {
            case 0:
                x = static_cast<float>(std::rand() % WIN_W);
                y = 0.f;
                break;
            case 1:
                x = static_cast<float>(std::rand() % WIN_W);
                y = WIN_H - 40.f;
                break;
            case 2:
                x = 0.f;
                y = static_cast<float>(std::rand() % WIN_H);
                break;
            case 3:
                x = WIN_W - 50.f;
                y = static_cast<float>(std::rand() % WIN_H);
                break;
        }
        enemies.emplace_back(sf::Vector2f(x, y), false);
    };

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            if (auto *kp = event->getIf<sf::Event::KeyPressed>()) {
                if (!playerShootCooldown && (kp->scancode == sf::Keyboard::Scancode::Space)) {
                    float angle = player.turretRotation;
                    sf::Vector2f dir = {std::cos(deg2rad(angle)), std::sin(deg2rad(angle))};
                    sf::Vector2f bulletPos = player.body.getPosition() + dir * 30.f;
                    bullets.emplace_back(bulletPos, dir * 600.f, true);
                    playerShootCooldown = 0.5f;
                }
            }
        }

        sf::Vector2f movement{0.f, 0.f};
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::W)) movement.y -= player.speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::S)) movement.y += player.speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::A)) movement.x -= player.speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::D)) movement.x += player.speed * dt;

        player.move(movement);

        sf::Vector2f ppos = player.body.getPosition();
        ppos.x = std::clamp(ppos.x, 25.f, WIN_W - 25.f);
        ppos.y = std::clamp(ppos.y, 20.f, WIN_H - 20.f);
        player.body.setPosition(ppos);
        player.updateTurretPosition();

        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        sf::Vector2f worldMouse = window.mapPixelToCoords(mousePos);
        sf::Vector2f diff = worldMouse - player.body.getPosition();
        float turretAngle = std::atan2(diff.y, diff.x) * 180.f / PI;
        player.setTurretRotation(turretAngle);
        player.updateTurretPosition();

        if (playerShootCooldown > 0.f) {
            playerShootCooldown -= dt;
            if (playerShootCooldown < 0.f) playerShootCooldown = 0.f;
        }

        enemySpawnTimer += dt;
        if (enemySpawnTimer >= enemySpawnInterval) {
            spawnEnemy();
            enemySpawnTimer = 0.f;
        }

        static std::vector<float> enemyShootTimers;
        if (enemyShootTimers.size() != enemies.size())
            enemyShootTimers.resize(enemies.size(), 0.f);

        for (size_t i = 0; i < enemies.size(); ++i) {
            Tank &enemy = enemies[i];

            sf::Vector2f dirToPlayer = player.body.getPosition() - enemy.body.getPosition();
            float distToPlayer = vectorLength(dirToPlayer);
            dirToPlayer = normalize(dirToPlayer);

            if (distToPlayer > 150.f) {
                enemy.move(dirToPlayer * enemy.speed * dt);
            }

            enemy.body.setRotation(sf::degrees(std::atan2(dirToPlayer.y, dirToPlayer.x) * 180.f / PI));
            enemy.setTurretRotation(enemy.body.getRotation().asDegrees());
            enemy.updateTurretPosition();

            enemyShootTimers[i] += dt;

            if (distToPlayer < 400.f && enemyShootTimers[i] >= 2.f) {
                float angle = enemy.turretRotation;
                sf::Vector2f bdir = {std::cos(deg2rad(angle)), std::sin(deg2rad(angle))};
                sf::Vector2f bpos = enemy.body.getPosition() + bdir * 30.f;
                bullets.emplace_back(bpos, bdir * 480.f, false);
                enemyShootTimers[i] = 0.f;
            }
        }

        for (auto &b : bullets) {
            b.update(dt);
        }

        bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
            [](const Bullet &b) { return b.isDead(); }),
            bullets.end());

        for (size_t i = 0; i < enemies.size(); ) {
            bool enemyHit = false;
            for (size_t j = 0; j < bullets.size(); ++j) {
                Bullet &b = bullets[j];
                if (!b.fromPlayer) continue;
                if (b.shape.getGlobalBounds().findIntersection(enemies[i].body.getGlobalBounds()).has_value()) {
                    enemies[i].health -= 35;
                    b.lifetime = 0.f;
                    if (enemies[i].health <= 0) {
                        enemies.erase(enemies.begin() + i);
                        enemyShootTimers.erase(enemyShootTimers.begin() + i);
                        score += 10;
                        enemyHit = true;
                        break;
                    }
                }
            }
            if (!enemyHit)
                ++i;
        }

        for (auto &b : bullets) {
            if (b.fromPlayer) continue;
            if (b.shape.getGlobalBounds().findIntersection(player.body.getGlobalBounds()).has_value()) {
                player.health -= 10;
                b.lifetime = 0.f;
                if (player.health < 0) player.health = 0;
            }
        }

        if (player.health <= 0) {
            player.health = 100;
            enemies.clear();
            bullets.clear();
            score = 0;
            enemyShootTimers.clear();
            player.body.setPosition(sf::Vector2f(WIN_W / 2.f, WIN_H / 2.f));
            player.updateTurretPosition();
        }

        healthText.setString("Health: " + std::to_string(player.health));
        scoreText.setString("Score: " + std::to_string(score));

        window.clear(sf::Color(50, 50, 60));

        window.draw(player.body);
        window.draw(player.turret);

        for (const auto &e : enemies) {
            window.draw(e.body);
            window.draw(e.turret);
        }

        for (const auto &b : bullets) {
            window.draw(b.shape);
        }

        window.draw(healthText);
        window.draw(scoreText);

        window.display();
    }
    return 0;
}
