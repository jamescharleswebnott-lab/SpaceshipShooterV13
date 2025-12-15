#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include "GameDatabase.h"
#include "PlayerProfile.h"
#include "UIComponents.h"

// Game States
enum class GameState {
    NAME_ENTRY,
    MENU,
    SETTINGS,
    PLAYING,
    WAVE_TRANSITION,
    GAME_OVER,
    PAUSED
};

// Difficulty Levels
enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};

// Difficulty Modifiers
struct DifficultySettings {
    float enemySpeedMultiplier;
    float enemyFireRateMultiplier;
};

DifficultySettings getDifficultySettings(Difficulty diff) {
    switch(diff) {
        case Difficulty::EASY:
            return {0.8f, 0.7f};
        case Difficulty::MEDIUM:
            return {1.0f, 1.0f};
        case Difficulty::HARD:
            return {1.3f, 1.5f};
    }
    return {1.0f, 1.0f};
}

std::string getDifficultyString(Difficulty diff) {
    switch(diff) {
        case Difficulty::EASY: return "Easy";
        case Difficulty::MEDIUM: return "Medium";
        case Difficulty::HARD: return "Hard";
    }
    return "Medium";
}

// Simple Button Class
class Button {
public:
    sf::RectangleShape shape;
    sf::Text text;
    sf::Color normalColor;
    sf::Color hoverColor;
    sf::Color selectedColor;
    bool isSelected;

    Button(const sf::Vector2f& position, const sf::Vector2f& size, 
           const std::string& label, const sf::Font& font) 
        : text(font), isSelected(false) {
        
        shape.setSize(size);
        shape.setPosition(position);
        normalColor = sf::Color(50, 50, 50, 200);
        hoverColor = sf::Color(80, 80, 120, 220);
        selectedColor = sf::Color(100, 150, 100, 220);
        shape.setFillColor(normalColor);
        shape.setOutlineThickness(2.f);
        shape.setOutlineColor(sf::Color::White);

        text.setString(label);
        text.setCharacterSize(24);
        text.setFillColor(sf::Color::White);
        
        // Center text in button
        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x/2.f, 
                        textBounds.position.y + textBounds.size.y/2.f});
        text.setPosition({position.x + size.x/2.f, position.y + size.y/2.f});
    }

    bool contains(const sf::Vector2f& point) const {
        return shape.getGlobalBounds().contains(point);
    }

    void setHovered(bool hovered) {
        if (isSelected) {
            shape.setFillColor(selectedColor);
        } else if (hovered) {
            shape.setFillColor(hoverColor);
        } else {
            shape.setFillColor(normalColor);
        }
    }

    void setSelected(bool selected) {
        isSelected = selected;
        if (selected) {
            shape.setFillColor(selectedColor);
        } else {
            shape.setFillColor(normalColor);
        }
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
        window.draw(text);
    }
};

// Health Bar Class
class HealthBar {
public:
    sf::RectangleShape backgroundBar;
    sf::RectangleShape healthBar;
    sf::Text healthText;
    float maxHealth;
    float currentHealth;

    HealthBar(const sf::Font& font, float maxHp) 
        : healthText(font), maxHealth(maxHp), currentHealth(maxHp) {
        
        backgroundBar.setSize({200.f, 25.f});
        backgroundBar.setPosition({10.f, 40.f});
        backgroundBar.setFillColor(sf::Color(50, 50, 50, 200));
        backgroundBar.setOutlineThickness(2.f);
        backgroundBar.setOutlineColor(sf::Color::White);

        healthBar.setSize({200.f, 25.f});
        healthBar.setPosition({10.f, 40.f});
        updateHealthColor();

        healthText.setCharacterSize(18);
        healthText.setFillColor(sf::Color::White);
        healthText.setPosition({15.f, 43.f});
        updateText();
    }

    void setHealth(float health) {
        currentHealth = std::max(0.f, std::min(health, maxHealth));
        float healthPercentage = currentHealth / maxHealth;
        healthBar.setSize({200.f * healthPercentage, 25.f});
        updateHealthColor();
        updateText();
    }

    void takeDamage(float damage) {
        setHealth(currentHealth - damage);
    }

    void heal(float amount) {
        setHealth(currentHealth + amount);
    }

    void setMaxHealth(float newMax) {
        maxHealth = newMax;
        currentHealth = newMax;
        setHealth(currentHealth);
    }

    bool isDead() const {
        return currentHealth <= 0.f;
    }

    void updateHealthColor() {
        float healthPercentage = currentHealth / maxHealth;
        if (healthPercentage > 0.6f) {
            healthBar.setFillColor(sf::Color::Green);
        } else if (healthPercentage > 0.3f) {
            healthBar.setFillColor(sf::Color::Yellow);
        } else {
            healthBar.setFillColor(sf::Color::Red);
        }
    }

    void updateText() {
        std::stringstream ss;
        ss << static_cast<int>(currentHealth) << "/" << static_cast<int>(maxHealth);
        healthText.setString(ss.str());
    }

    void draw(sf::RenderWindow& window) {
        window.draw(backgroundBar);
        window.draw(healthBar);
        window.draw(healthText);
    }
};

int main()
{
    srand(static_cast<unsigned>(time(0)));
    
    sf::RenderWindow window(sf::VideoMode({700, 500}), "Space Shooter");

    // Initialize Player Profile Manager
    PlayerProfileManager playerProfile;
    std::string currentPlayerName = "";

    // Initialize Database System
    StatsManager statsManager("stats.txt");
    HighscoreManager highscoreManager("highscores.txt");

    // Get difficulty name helper function
    auto getDifficultyName = [](Difficulty diff) -> std::string {
        switch(diff) {
            case Difficulty::EASY: return "Easy";
            case Difficulty::MEDIUM: return "Medium";
            case Difficulty::HARD: return "Hard";
        }
        return "Medium";
    };
    
    // Game State Management
    GameState gameState = GameState::NAME_ENTRY;
    Difficulty selectedDifficulty = Difficulty::MEDIUM;
    DifficultySettings diffSettings = getDifficultySettings(selectedDifficulty);

    // Load Font
    sf::Font font;
    bool fontLoaded = font.openFromFile("arial.ttf");  
    if (!fontLoaded) {
        fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    }
    if (!fontLoaded) {
        std::cout << "Failed to load font!\n";
        return -1;
    }

    // Menu Title
    sf::Text titleText(font);
    titleText.setString("SPACE SHOOTER");
    titleText.setCharacterSize(48);
    titleText.setFillColor(sf::Color::Cyan);
    titleText.setStyle(sf::Text::Bold);
    sf::FloatRect titleBounds = titleText.getLocalBounds();
    titleText.setOrigin({titleBounds.position.x + titleBounds.size.x/2.f, 
                         titleBounds.position.y + titleBounds.size.y/2.f});
    titleText.setPosition({350.f, 80.f});

    // Difficulty Label
    sf::Text difficultyLabel(font);
    difficultyLabel.setString("Select Difficulty:");
    difficultyLabel.setCharacterSize(20);
    difficultyLabel.setFillColor(sf::Color::White);
    sf::FloatRect diffLabelBounds = difficultyLabel.getLocalBounds();
    difficultyLabel.setOrigin({diffLabelBounds.position.x + diffLabelBounds.size.x/2.f, 
                               diffLabelBounds.position.y + diffLabelBounds.size.y/2.f});
    difficultyLabel.setPosition({350.f, 160.f});

    // Create Menu Buttons
    std::vector<Button> difficultyButtons;
    difficultyButtons.emplace_back(sf::Vector2f(200.f, 200.f), sf::Vector2f(120.f, 50.f), "Easy", font);
    difficultyButtons.emplace_back(sf::Vector2f(340.f, 200.f), sf::Vector2f(120.f, 50.f), "Medium", font);
    difficultyButtons.emplace_back(sf::Vector2f(480.f, 200.f), sf::Vector2f(120.f, 50.f), "Hard", font);
    
    difficultyButtons[1].setSelected(true);

    Button startButton(sf::Vector2f(250.f, 300.f), sf::Vector2f(200.f, 60.f), "Start Game", font);
    Button settingsButton(sf::Vector2f(250.f, 375.f), sf::Vector2f(200.f, 60.f), "Settings", font);
    Button exitButton(sf::Vector2f(250.f, 450.f), sf::Vector2f(200.f, 60.f), "Exit", font);

    // Name Entry Screen UI
    sf::Text nameEntryTitle(font);
    nameEntryTitle.setString("SPACE SHOOTER");
    nameEntryTitle.setCharacterSize(54);
    nameEntryTitle.setFillColor(sf::Color::Cyan);
    nameEntryTitle.setStyle(sf::Text::Bold);
    sf::FloatRect neTitleBounds = nameEntryTitle.getLocalBounds();
    nameEntryTitle.setOrigin({neTitleBounds.position.x + neTitleBounds.size.x/2.f,
                              neTitleBounds.position.y + neTitleBounds.size.y/2.f});
    nameEntryTitle.setPosition({350.f, 100.f});

    sf::Text nameEntryPrompt(font);
    nameEntryPrompt.setString("Enter Your Name:");
    nameEntryPrompt.setCharacterSize(24);
    nameEntryPrompt.setFillColor(sf::Color::White);
    sf::FloatRect nePromptBounds = nameEntryPrompt.getLocalBounds();
    nameEntryPrompt.setOrigin({nePromptBounds.position.x + nePromptBounds.size.x/2.f,
                               nePromptBounds.position.y + nePromptBounds.size.y/2.f});
    nameEntryPrompt.setPosition({350.f, 200.f});

    TextField nameTextField(sf::Vector2f(200.f, 250.f), sf::Vector2f(300.f, 50.f), font, 15);
    nameTextField.setActive(true);

    Button nameSubmitButton(sf::Vector2f(250.f, 330.f), sf::Vector2f(200.f, 60.f), "Continue", font);

    // Welcome text for main menu
    sf::Text welcomeText(font);
    welcomeText.setCharacterSize(20);
    welcomeText.setFillColor(sf::Color::Yellow);
    welcomeText.setPosition({350.f, 40.f});


    // Game Over Buttons
    Button restartButton(sf::Vector2f(200.f, 320.f), sf::Vector2f(150.f, 50.f), "Restart", font);
    Button menuButton(sf::Vector2f(370.f, 320.f), sf::Vector2f(150.f, 50.f), "Menu", font);

    // Pause Menu
    sf::Text pauseTitle(font);
    pauseTitle.setString("PAUSED");
    pauseTitle.setCharacterSize(54);
    pauseTitle.setFillColor(sf::Color::Yellow);
    pauseTitle.setStyle(sf::Text::Bold);
    sf::FloatRect pauseTitleBounds = pauseTitle.getLocalBounds();
    pauseTitle.setOrigin({pauseTitleBounds.position.x + pauseTitleBounds.size.x/2.f,
                          pauseTitleBounds.position.y + pauseTitleBounds.size.y/2.f});
    pauseTitle.setPosition({350.f, 150.f});

    Button resumeButton(sf::Vector2f(250.f, 250.f), sf::Vector2f(200.f, 60.f), "Resume", font);
    Button pauseMenuButton(sf::Vector2f(250.f, 330.f), sf::Vector2f(200.f, 60.f), "Main Menu", font);

    // Load textures
    sf::Texture logoTexture;
    if (!logoTexture.loadFromFile("ship0.png")) {
        std::cout << "Failed to load ship0.png\n";
    }
    sf::Sprite logo(logoTexture);
    logo.setPosition({250.f, 175.f});
    logo.setScale({0.2f, 0.2f});

    sf::Vector2f spriteSize = {
        logoTexture.getSize().x * 0.2f,
        logoTexture.getSize().y * 0.2f   
    };

    sf::Texture backgroundtexture;
    if (!backgroundtexture.loadFromFile("background.jpg")) {
        std::cout << "Failed to load background.jpg\n";
        return -1;
    }
    sf::Sprite background(backgroundtexture);

    sf::Texture bulletTexture;
    if (!bulletTexture.loadFromFile("Bullet.png")) {
        std::cout << "Failed to load Bullet.png\n";
    }

    sf::Texture enemyTexture;
    if (!enemyTexture.loadFromFile("Enemy.png")) {
        std::cout << "Failed to load Enemy.png\n";
    }

    sf::Texture enemyStandardTexture;
    sf::Texture enemyZigzagTexture;
    sf::Texture enemyShooterTexture;
    sf::Texture enemyBulletTexture;
    sf::Texture bossTexture;

    if (!enemyStandardTexture.loadFromFile("enemy_fast.png")) {
        std::cout << "Failed to load enemy_fast.png\n";
    }
    if (!enemyZigzagTexture.loadFromFile("enemy_tank.png")) {
        std::cout << "Failed to load enemy_tank.png\n";
    }
    if (!enemyShooterTexture.loadFromFile("enemy_shooter.png")) {
        std::cout << "Failed to load enemy_shooter.png\n";
    }
    if (!enemyBulletTexture.loadFromFile("enemy_bullet.png")) {
        std::cout << "Failed to load enemy_bullet.png\n";
    }

    // Load all ship skin textures
    std::vector<sf::Texture> shipTextures(4);
    std::vector<std::string> shipFiles = {"ship0.png", "ship1.png", "ship2.png", "ship3.png"};
    for (size_t i = 0; i < shipFiles.size(); ++i) {
        if (!shipTextures[i].loadFromFile(shipFiles[i])) {
            std::cout << "Failed to load " << shipFiles[i] << "\n";
        }
    }

    // Load all background textures
    std::vector<sf::Texture> backgroundTextures(3);
    std::vector<std::string> bgFiles = {"background.jpg", "background2.jpg", "background3.jpg"};
    for (size_t i = 0; i < bgFiles.size(); ++i) {
        if (!backgroundTextures[i].loadFromFile(bgFiles[i])) {
            std::cout << "Failed to load " << bgFiles[i] << "\n";
        }
    }

    // Load all background music tracks
    std::vector<sf::Music*> musicTracks(3);
    std::vector<std::string> musicFiles = {"background_music.wav", "background_music2.wav", "background_music3.wav"};
    for (size_t i = 0; i < musicFiles.size(); ++i) {
        musicTracks[i] = new sf::Music();
        if (!musicTracks[i]->openFromFile(musicFiles[i])) {
            std::cout << "Failed to load " << musicFiles[i] << "\n";
        } else {
            musicTracks[i]->setLooping(true);
        }
    }

    if (!bossTexture.loadFromFile("BossEnemy.png")) {
        std::cout << "Failed to load BossEnemy.png\n";
    }

    struct Bullet {                    
        sf::Sprite sprite;
        float speed;
        Bullet(const sf::Texture& texture) : sprite(texture), speed(0) {}
    };
    std::vector<Bullet> bullets;

    struct Enemy {
        sf::Sprite sprite;
        float speed;
        int type;
        float health;
        float maxHealth;
        sf::Clock actionClock;
        bool isBoss;
        int bossPhase;
        float bossDirection;
        sf::Clock bossAttackClock;
        int spiralBulletCount;
        Enemy(const sf::Texture& texture) : sprite(texture), speed(0), type(0), health(30), maxHealth(30), 
                                            isBoss(false), bossPhase(1), bossDirection(1.f), spiralBulletCount(0) {}
    };
    std::vector<Enemy> enemies;

    float speed = 200.f;
    sf::Clock clock; 

    // Game stats
    int score = 0;
    int totalKills = 0;
    int currentWave = 1;
    int enemiesKilledThisWave = 0;
    int enemiesNeededForWave = currentWave * 2 + 3;

    sf::Text scoreText(font);  
    scoreText.setString("Score: 0");
    scoreText.setCharacterSize(24);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition({10.f, 10.f});

    sf::Text waveText(font);
    waveText.setString("Wave: 1");
    waveText.setCharacterSize(24);
    waveText.setFillColor(sf::Color::Cyan);
    waveText.setPosition({550.f, 10.f});

    // Wave transition text
    sf::Text waveCompleteText(font);
    waveCompleteText.setCharacterSize(48);
    waveCompleteText.setFillColor(sf::Color::Yellow);
    waveCompleteText.setStyle(sf::Text::Bold);

    sf::Clock waveTransitionClock;
    float waveTransitionDuration = 2.0f;

    // Health system
    HealthBar healthBar(font, 100.f);

    // Dash system
    bool isDashing = false;
    float dashDuration = 0.2f;
    float dashCooldown = 1.0f;
    float dashSpeedMultiplier = 3.0f;
    sf::Clock dashClock;
    sf::Clock dashCooldownClock;
    bool canDash = true;

    // Game Over stats
    sf::Text gameOverTitle(font);
    gameOverTitle.setString("GAME OVER");
    gameOverTitle.setCharacterSize(54);
    gameOverTitle.setFillColor(sf::Color::Red);
    gameOverTitle.setStyle(sf::Text::Bold);
    sf::FloatRect goTitleBounds = gameOverTitle.getLocalBounds();
    gameOverTitle.setOrigin({goTitleBounds.position.x + goTitleBounds.size.x/2.f, 
                             goTitleBounds.position.y + goTitleBounds.size.y/2.f});
    gameOverTitle.setPosition({350.f, 80.f});

    sf::Text finalScoreText(font);
    finalScoreText.setCharacterSize(24);
    finalScoreText.setFillColor(sf::Color::White);

    sf::Text finalWaveText(font);
    finalWaveText.setCharacterSize(24);
    finalWaveText.setFillColor(sf::Color::White);

    sf::Text finalKillsText(font);
    finalKillsText.setCharacterSize(24);
    finalKillsText.setFillColor(sf::Color::White);

    std::vector<Bullet> enemyBullets;
    sf::Clock enemyClock;
    
    // Boss wave timer (for placeholder until boss is implemented)
    sf::Clock bossWaveTimer;
    bool bossWaveStarted = false;
    bool bossActive = false;
    
    // Boss health bar
    sf::RectangleShape bossHealthBarBg;
    bossHealthBarBg.setSize({400.f, 20.f});
    bossHealthBarBg.setPosition({150.f, 450.f});
    bossHealthBarBg.setFillColor(sf::Color(50, 50, 50, 200));
    bossHealthBarBg.setOutlineThickness(2.f);
    bossHealthBarBg.setOutlineColor(sf::Color::Red);
    
    sf::RectangleShape bossHealthBar;
    bossHealthBar.setSize({400.f, 20.f});
    bossHealthBar.setPosition({150.f, 450.f});
    bossHealthBar.setFillColor(sf::Color::Red);
    
    sf::Text bossHealthText(font);
    bossHealthText.setCharacterSize(16);
    bossHealthText.setFillColor(sf::Color::White);
    bossHealthText.setPosition({155.f, 452.f});

    // Dash cooldown indicator
    sf::RectangleShape dashCooldownBg;
    dashCooldownBg.setSize({100.f, 15.f});
    dashCooldownBg.setPosition({10.f, 75.f});
    dashCooldownBg.setFillColor(sf::Color(50, 50, 50, 200));
    dashCooldownBg.setOutlineThickness(2.f);
    dashCooldownBg.setOutlineColor(sf::Color::White);

    sf::RectangleShape dashCooldownBar;
    dashCooldownBar.setSize({100.f, 15.f});
    dashCooldownBar.setPosition({10.f, 75.f});
    dashCooldownBar.setFillColor(sf::Color::Cyan);

    sf::Text dashText(font);
    dashText.setString("DASH");
    dashText.setCharacterSize(14);
    dashText.setFillColor(sf::Color::White);
    dashText.setPosition({15.f, 76.f});

    // Settings Screen UI
    sf::Text settingsTitle(font);
    settingsTitle.setString("SETTINGS");
    settingsTitle.setCharacterSize(48);
    settingsTitle.setFillColor(sf::Color::Cyan);
    settingsTitle.setStyle(sf::Text::Bold);
    sf::FloatRect setTitleBounds = settingsTitle.getLocalBounds();
    settingsTitle.setOrigin({setTitleBounds.position.x + setTitleBounds.size.x/2.f,
                             setTitleBounds.position.y + setTitleBounds.size.y/2.f});
    settingsTitle.setPosition({350.f, 50.f});

    // Ship Skin Selection
    sf::Text shipLabel(font);
    shipLabel.setString("Ship Skin:");
    shipLabel.setCharacterSize(20);
    shipLabel.setFillColor(sf::Color::White);
    shipLabel.setPosition({50.f, 110.f});

    SelectionGrid shipGrid(sf::Vector2f(180.f, 100.f), 60.f, 15.f, 4, font);

    // Background Selection
    sf::Text bgLabel(font);
    bgLabel.setString("Background:");
    bgLabel.setCharacterSize(20);
    bgLabel.setFillColor(sf::Color::White);
    bgLabel.setPosition({50.f, 210.f});

    SelectionGrid bgGrid(sf::Vector2f(220.f, 200.f), 80.f, 15.f, 3, font);

    // Volume Slider
    sf::Text volumeLabel(font);
    volumeLabel.setString("Master Volume:");
    volumeLabel.setCharacterSize(20);
    volumeLabel.setFillColor(sf::Color::White);
    volumeLabel.setPosition({50.f, 320.f});

    Slider volumeSlider(sf::Vector2f(220.f, 330.f), 300.f, font, 0.f, 100.f);

    // Music Track Selection
    sf::Text musicLabel(font);
    musicLabel.setString("Music Track:");
    musicLabel.setCharacterSize(20);
    musicLabel.setFillColor(sf::Color::White);
    musicLabel.setPosition({50.f, 390.f});

    SelectionGrid musicGrid(sf::Vector2f(220.f, 380.f), 80.f, 15.f, 3, font);

    // Settings buttons
    Button saveSettingsButton(sf::Vector2f(200.f, 440.f), sf::Vector2f(130.f, 50.f), "Save", font);
    Button backFromSettingsButton(sf::Vector2f(370.f, 440.f), sf::Vector2f(130.f, 50.f), "Back", font);

    // Create ship preview sprites
std::vector<sf::Sprite> shipPreviews;
for (size_t i = 0; i < 4; ++i) {
    shipPreviews.emplace_back(shipTextures[i]);
    shipPreviews[i].setScale({0.12f, 0.12f});
    sf::Vector2f boxPos = shipGrid.boxes[i].getPosition();
    shipPreviews[i].setPosition({boxPos.x + 30.f - (shipTextures[i].getSize().x * 0.12f)/2.f,
                                 boxPos.y + 30.f - (shipTextures[i].getSize().y * 0.12f)/2.f});
}

    // Create background preview sprites
std::vector<sf::Sprite> bgPreviews;
for (size_t i = 0; i < 3; ++i) {
    bgPreviews.emplace_back(backgroundTextures[i]);
    float scale = 80.f / std::max(backgroundTextures[i].getSize().x, backgroundTextures[i].getSize().y);
    bgPreviews[i].setScale({scale, scale});
    sf::Vector2f boxPos = bgGrid.boxes[i].getPosition();
    bgPreviews[i].setPosition({boxPos.x + 40.f - (backgroundTextures[i].getSize().x * scale)/2.f,
                               boxPos.y + 40.f - (backgroundTextures[i].getSize().y * scale)/2.f});
}

    // Game loop
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            // Name Entry input handling
            if (gameState == GameState::NAME_ENTRY) {
                if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                    nameTextField.handleInput(*textEntered);
                }

                if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                        sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x),
                                             static_cast<float>(mouseButtonPressed->position.y));

                        if (nameTextField.contains(mousePos)) {
                            nameTextField.setActive(true);
                        }

                        if (nameSubmitButton.contains(mousePos) && !nameTextField.getText().empty()) {
                            currentPlayerName = nameTextField.getText();
                            playerProfile.loadProfile(currentPlayerName);

                            // Load player settings
                            logo.setTexture(shipTextures[playerProfile.getShipSkin()]);
                            logo.setScale({0.2f, 0.2f});
                            spriteSize = {
                                shipTextures[playerProfile.getShipSkin()].getSize().x * 0.2f,
                                shipTextures[playerProfile.getShipSkin()].getSize().y * 0.2f
                            };
                            
                            background.setTexture(backgroundTextures[playerProfile.getBackground()]);
                            background.setScale({
                                700.f / backgroundTextures[playerProfile.getBackground()].getSize().x,
                                500.f / backgroundTextures[playerProfile.getBackground()].getSize().y
                            });

                            // Set music
                            int trackIndex = playerProfile.getMusicTrack();
                            musicTracks[trackIndex]->setVolume(playerProfile.getMasterVolume());
                            musicTracks[trackIndex]->play();

                            // Update welcome text
                            welcomeText.setString("Welcome, " + currentPlayerName + "!");
                            sf::FloatRect wtBounds = welcomeText.getLocalBounds();
                            welcomeText.setOrigin({wtBounds.position.x + wtBounds.size.x/2.f,
                                                  wtBounds.position.y + wtBounds.size.y/2.f});
                            welcomeText.setPosition({350.f, 40.f});

                            gameState = GameState::MENU;
                        }
                    }
                }
            }

            // Menu input handling
            if (gameState == GameState::MENU) {
                if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                        sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x), 
                                             static_cast<float>(mouseButtonPressed->position.y));

                        for (size_t i = 0; i < difficultyButtons.size(); ++i) {
                            if (difficultyButtons[i].contains(mousePos)) {
                                for (auto& btn : difficultyButtons) {
                                    btn.setSelected(false);
                                }
                                difficultyButtons[i].setSelected(true);
                                selectedDifficulty = static_cast<Difficulty>(i);
                                diffSettings = getDifficultySettings(selectedDifficulty);
                            }
                        }

                        if (startButton.contains(mousePos)) {
    gameState = GameState::PLAYING;
    // Reset game state
    score = 0;
    totalKills = 0;
    currentWave = 1;
    enemiesKilledThisWave = 0;
    enemiesNeededForWave = currentWave * 2 + 3;
    scoreText.setString("Score: 0");
    waveText.setString("Wave: 1");
    bullets.clear();
    enemies.clear();
    enemyBullets.clear();
    logo.setPosition({250.f, 175.f});
    
    // ADD THESE LINES - Reload the player's ship texture
    logo.setTexture(shipTextures[playerProfile.getShipSkin()]);
    logo.setScale({0.2f, 0.2f});
    
    healthBar.setMaxHealth(100.f);
    bossWaveStarted = false;
    bossActive = false;
    enemyClock.restart();
    clock.restart();
}

                        if (settingsButton.contains(mousePos)) {
                            // Load current settings into UI
                            shipGrid.setSelected(playerProfile.getShipSkin());
                            bgGrid.setSelected(playerProfile.getBackground());
                            volumeSlider.setValue(playerProfile.getMasterVolume());
                            musicGrid.setSelected(playerProfile.getMusicTrack());
                            gameState = GameState::SETTINGS;
                        }

                        if (exitButton.contains(mousePos)) {
                            window.close();
                        }
                    }
                }
            }

            // Settings input handling
if (gameState == GameState::SETTINGS) {
    if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
        if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
            sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x),
                                 static_cast<float>(mouseButtonPressed->position.y));

            // Ship skin selection
            shipGrid.handleClick(mousePos);

            // Background selection
            bgGrid.handleClick(mousePos);

            // Music track selection
            musicGrid.handleClick(mousePos);

            // Volume slider
            volumeSlider.handleMousePressed(mousePos);

            // Save button
            if (saveSettingsButton.contains(mousePos)) {
                // Get selected values
                int selectedShip = shipGrid.selectedIndex;
                int selectedBg = bgGrid.selectedIndex;
                int selectedMusic = musicGrid.selectedIndex;
                float volume = volumeSlider.getValue();

                // Update player profile
                playerProfile.setShipSkin(selectedShip);
                playerProfile.setBackground(selectedBg);
                playerProfile.setMusicTrack(selectedMusic);
                playerProfile.setMasterVolume(volume);
                playerProfile.saveProfile();

                // Apply changes immediately
                logo.setTexture(shipTextures[selectedShip]);
                background.setTexture(backgroundTextures[selectedBg]);
                background.setScale({
                    700.f / backgroundTextures[selectedBg].getSize().x,
                    500.f / backgroundTextures[selectedBg].getSize().y
                });

                // Stop all music and play selected track
                for (auto* music : musicTracks) {
                    music->stop();
                }
                musicTracks[selectedMusic]->setVolume(volume);
                musicTracks[selectedMusic]->play();

                gameState = GameState::MENU;
            }

            // Back button
            if (backFromSettingsButton.contains(mousePos)) {
                gameState = GameState::MENU;
            }
        }
    }

    // Handle slider dragging
    if (const auto* mouseButtonReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
        if (mouseButtonReleased->button == sf::Mouse::Button::Left) {
            volumeSlider.handleMouseReleased();
        }
    }

    if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mousePos(static_cast<float>(mouseMoved->position.x),
                             static_cast<float>(mouseMoved->position.y));
        volumeSlider.handleMouseMoved(mousePos);
    }
}

            // Game Over input handling
            if (gameState == GameState::GAME_OVER) {
                if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                        sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x),
                                             static_cast<float>(mouseButtonPressed->position.y));

                        if (restartButton.contains(mousePos)) {
    gameState = GameState::PLAYING;
    // Reset game state
    score = 0;
    totalKills = 0;
    currentWave = 1;
    enemiesKilledThisWave = 0;
    enemiesNeededForWave = currentWave * 2 + 3;
    scoreText.setString("Score: 0");
    waveText.setString("Wave: 1");
    bullets.clear();
    enemies.clear();
    enemyBullets.clear();
    logo.setPosition({250.f, 175.f});
    
    // ADD THESE LINES - Reload the player's ship texture
    logo.setTexture(shipTextures[playerProfile.getShipSkin()]);
    logo.setScale({0.2f, 0.2f});
    
    healthBar.setMaxHealth(100.f);
    bossWaveStarted = false;
    bossActive = false;
    enemyClock.restart();
    clock.restart();
}

                        if (menuButton.contains(mousePos)) {
                            gameState = GameState::MENU;
                        }
                    }
                }
            }

            // Pause input handling (ESC or P key)
            if (gameState == GameState::PLAYING || gameState == GameState::PAUSED) {
                if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                    if (keyPressed->code == sf::Keyboard::Key::Escape || keyPressed->code == sf::Keyboard::Key::P) {
                        if (gameState == GameState::PLAYING) {
                            gameState = GameState::PAUSED;
                        } else if (gameState == GameState::PAUSED) {
                            gameState = GameState::PLAYING;
                            clock.restart(); // Reset deltaTime to avoid big jump
                        }
                    }
                }
            }

            // Pause menu button handling
            if (gameState == GameState::PAUSED) {
                if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                        sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x),
                                             static_cast<float>(mouseButtonPressed->position.y));

                        if (resumeButton.contains(mousePos)) {
                            gameState = GameState::PLAYING;
                            clock.restart();
                        }

                        if (pauseMenuButton.contains(mousePos)) {
                            gameState = GameState::MENU;
                        }
                    }
                }
            }
        }

        // Settings screen input handling
        if (gameState == GameState::SETTINGS) {
            if (const std::optional event_opt = window.pollEvent()) {
                if (const auto* mouseButtonPressed = event_opt->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                        sf::Vector2f mousePos(static_cast<float>(mouseButtonPressed->position.x),
                                             static_cast<float>(mouseButtonPressed->position.y));

                        // Handle ship selection
                        int shipIndex = shipGrid.handleClick(mousePos);
                        if (shipIndex != -1) {
                            std::cout << "Selected ship skin: " << shipIndex << "\n";
                        }

                        // Handle background selection
                        int bgIndex = bgGrid.handleClick(mousePos);
                        if (bgIndex != -1) {
                            std::cout << "Selected background: " << bgIndex << "\n";
                        }

                        // Handle music track selection
                        int musicIndex = musicGrid.handleClick(mousePos);
                        if (musicIndex != -1) {
                            std::cout << "Selected music track: " << musicIndex << "\n";
                        }

                        // Handle volume slider
                        volumeSlider.handleMousePressed(mousePos);

                        // Save button
                        if (saveSettingsButton.contains(mousePos)) {
                            // Stop current music
                            for (auto* music : musicTracks) {
                                if (music->getStatus() == sf::Music::Status::Playing) {
                                    music->stop();
                                }
                            }

                            // Save settings
                            playerProfile.setShipSkin(shipGrid.selectedIndex);
                            playerProfile.setBackground(bgGrid.selectedIndex);
                            playerProfile.setMasterVolume(volumeSlider.getValue());
                            playerProfile.setMusicTrack(musicGrid.selectedIndex);

                            // Apply settings
                            logo.setTexture(shipTextures[playerProfile.getShipSkin()]);
                            background.setTexture(backgroundTextures[playerProfile.getBackground()]);
                            background.setScale({
                                700.f / backgroundTextures[playerProfile.getBackground()].getSize().x,
                                500.f / backgroundTextures[playerProfile.getBackground()].getSize().y
                            });

                            // Start new music
                            int trackIndex = playerProfile.getMusicTrack();
                            musicTracks[trackIndex]->setVolume(playerProfile.getMasterVolume());
                            musicTracks[trackIndex]->play();

                            std::cout << "Settings saved!\n";
                            gameState = GameState::MENU;
                        }

                        // Back button
                        if (backFromSettingsButton.contains(mousePos)) {
                            gameState = GameState::MENU;
                        }
                    }
                }

                if (const auto* mouseButtonReleased = event_opt->getIf<sf::Event::MouseButtonReleased>()) {
                    volumeSlider.handleMouseReleased();
                }

                if (const sf::Event::MouseMoved* mouseMoved = event_opt->getIf<sf::Event::MouseMoved>()) {
                    sf::Vector2f mousePos(static_cast<float>(mouseMoved->position.x),
                                         static_cast<float>(mouseMoved->position.y));
                    volumeSlider.handleMouseMoved(mousePos);
                }
            }
        }

        // Name Entry state
        if (gameState == GameState::NAME_ENTRY) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            nameSubmitButton.setHovered(nameSubmitButton.contains(mousePos));

            window.clear(sf::Color(20, 20, 40));
            window.draw(nameEntryTitle);
            window.draw(nameEntryPrompt);
            nameTextField.draw(window);
            nameSubmitButton.draw(window);
            window.display();
            continue;
        }


        // Menu state
        if (gameState == GameState::MENU) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            for (auto& btn : difficultyButtons) {
                btn.setHovered(btn.contains(mousePos));
            }
            startButton.setHovered(startButton.contains(mousePos));
            settingsButton.setHovered(settingsButton.contains(mousePos));
            exitButton.setHovered(exitButton.contains(mousePos));

            window.clear(sf::Color(20, 20, 40));
            window.draw(background);
            window.draw(titleText);
            window.draw(welcomeText);
            window.draw(difficultyLabel);

            for (auto& btn : difficultyButtons) {
                btn.draw(window);
            }
            startButton.draw(window);
            settingsButton.draw(window);
            exitButton.draw(window);

            // Display top 5 highscores in top left
            const auto& highscores = highscoreManager.getHighscores();
            sf::Text highscoresTitle(font);
            highscoresTitle.setString("Top Scores:");
            highscoresTitle.setCharacterSize(18);
            highscoresTitle.setFillColor(sf::Color::Yellow);
            highscoresTitle.setPosition({10.f, 130.f});
            window.draw(highscoresTitle);

            int yPos = 155;
            for (size_t i = 0; i < std::min(size_t(5), highscores.size()); ++i) {
                sf::Text hsText(font);
                hsText.setCharacterSize(14);
                hsText.setFillColor(sf::Color::White);
                std::stringstream hsSS;
                hsSS << (i+1) << ". " << highscores[i].score << " pts (W" << highscores[i].wave << ")";
                hsText.setString(hsSS.str());
                hsText.setPosition({15.f, static_cast<float>(yPos)});
                window.draw(hsText);
                yPos += 22;
            }

            // Display overall stats at bottom
            const GameStats& stats = statsManager.getStats();
            sf::Text statsDisplay(font);
            statsDisplay.setCharacterSize(14);
            statsDisplay.setFillColor(sf::Color(200, 200, 200));
            std::stringstream statsSS;
            statsSS << "Games: " << stats.totalGamesPlayed << " | Kills: " << stats.totalKills
                   << " | Total Score: " << stats.totalScore << " | Best Wave: " << stats.highestWave;
            statsDisplay.setString(statsSS.str());
            statsDisplay.setPosition({10.f, 470.f});
            window.draw(statsDisplay);

            window.display();
            continue;
        }

        // Wave Transition state
        if (gameState == GameState::WAVE_TRANSITION) {
            if (waveTransitionClock.getElapsedTime().asSeconds() >= waveTransitionDuration) {
                gameState = GameState::PLAYING;
                enemiesKilledThisWave = 0;
                enemiesNeededForWave = currentWave * 2 + 3;
                enemyClock.restart();
            }

            window.clear(sf::Color(20, 20, 40));
            window.draw(background);
            window.draw(logo);
            healthBar.draw(window);
            window.draw(scoreText);
            window.draw(waveText);
            window.draw(waveCompleteText);
            window.display();
            continue;
        }

        // Settings state
        if (gameState == GameState::SETTINGS) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            saveSettingsButton.setHovered(saveSettingsButton.contains(mousePos));
            backFromSettingsButton.setHovered(backFromSettingsButton.contains(mousePos));

            window.clear(sf::Color(20, 20, 40));
            window.draw(settingsTitle);

            // Background Selection
            window.draw(bgLabel);
            bgGrid.drawWithPreviews(window, bgPreviews);


            // Volume Slider
            window.draw(volumeLabel);
            volumeSlider.draw(window);

            // Music Track Selection
            window.draw(musicLabel);
            musicGrid.draw(window);

            // Buttons
            saveSettingsButton.draw(window);
            backFromSettingsButton.draw(window);

            // Ship Skin Selection
            window.draw(shipLabel);
            shipGrid.drawWithPreviews(window, shipPreviews);


            window.display();
            continue;
        }

        // Pause state
        if (gameState == GameState::PAUSED) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            resumeButton.setHovered(resumeButton.contains(mousePos));
            pauseMenuButton.setHovered(pauseMenuButton.contains(mousePos));

            window.clear(sf::Color(20, 20, 40));
            window.draw(background);

            // Draw the game state underneath (frozen)
            window.draw(logo);
            for (auto& bullet : bullets) {
                window.draw(bullet.sprite);
            }
            for (auto& enemy : enemies) {
                window.draw(enemy.sprite);
            }
            for (auto& bullet : enemyBullets) {
                window.draw(bullet.sprite);
            }
            if (fontLoaded) {
                window.draw(scoreText);
                window.draw(waveText);
                healthBar.draw(window);
                window.draw(dashCooldownBg);
                window.draw(dashCooldownBar);
                window.draw(dashText);
                if (bossActive) {
                    window.draw(bossHealthBarBg);
                    window.draw(bossHealthBar);
                    window.draw(bossHealthText);
                }
            }

            // Draw semi-transparent overlay
            sf::RectangleShape overlay;
            overlay.setSize({700.f, 500.f});
            overlay.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(overlay);

            // Draw pause menu
            window.draw(pauseTitle);
            resumeButton.draw(window);
            pauseMenuButton.draw(window);

            window.display();
            continue;
        }

        // Game Over state
        if (gameState == GameState::GAME_OVER) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            restartButton.setHovered(restartButton.contains(mousePos));
            menuButton.setHovered(menuButton.contains(mousePos));

            window.clear(sf::Color(20, 20, 40));
            window.draw(background);
            window.draw(gameOverTitle);
            window.draw(finalScoreText);
            window.draw(finalWaveText);
            window.draw(finalKillsText);
            restartButton.draw(window);
            menuButton.draw(window);
            window.display();
            continue;
        }

        // Playing state
        if (gameState == GameState::PLAYING) {
            sf::Time deltaTime = clock.restart();

            // Dash system
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) && canDash) {
                isDashing = true;
                canDash = false;
                dashClock.restart();
                dashCooldownClock.restart();
            }

            // Update dash state
            if (isDashing && dashClock.getElapsedTime().asSeconds() > dashDuration) {
                isDashing = false;
            }

            // Reset dash cooldown
            if (!canDash && dashCooldownClock.getElapsedTime().asSeconds() > dashCooldown) {
                canDash = true;
            }

            // Update dash cooldown bar
            if (canDash) {
                dashCooldownBar.setSize({100.f, 15.f});
                dashCooldownBar.setFillColor(sf::Color::Cyan);
            } else {
                float cooldownProgress = dashCooldownClock.getElapsedTime().asSeconds() / dashCooldown;
                dashCooldownBar.setSize({100.f * cooldownProgress, 15.f});
                dashCooldownBar.setFillColor(sf::Color(100, 100, 100));
            }

            // Character Movement
            sf::Vector2f position = logo.getPosition();
            sf::Vector2f movement({0.f, 0.f});
            float currentSpeed = isDashing ? speed * dashSpeedMultiplier : speed;

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
                movement.x -= currentSpeed * deltaTime.asSeconds();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
                movement.x += currentSpeed * deltaTime.asSeconds();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
                movement.y -= currentSpeed * deltaTime.asSeconds();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
                movement.y += currentSpeed * deltaTime.asSeconds();
            logo.move(movement);

            if (position.x < 0)
                logo.setPosition({0.f, position.y});
            if (position.x + spriteSize.x > 700)
                logo.setPosition({700 - spriteSize.x, position.y});
            if (position.y < 0)
                logo.setPosition({position.x, 0.f});
            if (position.y + spriteSize.y > 500)
                logo.setPosition({position.x, 500 - spriteSize.y});

            // Enemy Creation (spawn until kill quota met)
            // Boss waves spawn a boss instead of regular enemies
            bool isBossWave = (currentWave % 5 == 0);

            if (isBossWave && !bossActive && !bossWaveStarted) {
                // Spawn Boss
                Enemy boss(bossTexture);
                boss.isBoss = true;
                boss.type = -1; // Boss type
                boss.sprite.setScale({0.3f, 0.3f});
                boss.sprite.setPosition({250.f, 50.f});
                boss.speed = 100.f * diffSettings.enemySpeedMultiplier;
                boss.maxHealth = 500.f * (1.f + currentWave * 0.15f); // Scales with wave
                boss.health = boss.maxHealth;
                boss.bossPhase = 1;
                boss.bossDirection = 1.f;
                enemies.push_back(boss);
                bossActive = true;
                bossWaveStarted = true;
                std::cout << "Boss spawned with " << boss.maxHealth << " HP!\n";
            }

            // Keep spawning enemies until we've killed the required amount for the wave
            if (!isBossWave && enemiesKilledThisWave < enemiesNeededForWave && enemyClock.getElapsedTime().asSeconds() > 2.0f) {
                Enemy newEnemy(enemyStandardTexture); 
                
                int enemyType = rand() % 3;
                newEnemy.type = enemyType;
                
                if (enemyType == 1) {
                    newEnemy.sprite.setTexture(enemyZigzagTexture);
                } else if (enemyType == 2) {
                    newEnemy.sprite.setTexture(enemyShooterTexture);
                }
                
                newEnemy.sprite.setScale({0.2f, 0.2f});
                
                float enemyWidth = (enemyType == 1 ? enemyZigzagTexture.getSize().x : 
                                   enemyType == 2 ? enemyShooterTexture.getSize().x : 
                                   enemyStandardTexture.getSize().x) * 0.2f;
                
                float randomX = rand() % static_cast<int>(700 - enemyWidth);
                newEnemy.sprite.setPosition({randomX, 0.f});
                
                // Apply difficulty and wave scaling
                float baseSpeed = 0.f;
                if (enemyType == 0) {
                    baseSpeed = 150.f;
                    newEnemy.maxHealth = 30.f;
                } else if (enemyType == 1) {
                    baseSpeed = 100.f;
                    newEnemy.maxHealth = 50.f; // Tank type
                } else {
                    baseSpeed = 80.f;
                    newEnemy.maxHealth = 30.f;
                }
                
                newEnemy.speed = baseSpeed * diffSettings.enemySpeedMultiplier;
                
                // Scale health with wave number
                newEnemy.maxHealth *= (1.f + currentWave * 0.1f);
                newEnemy.health = newEnemy.maxHealth;

                enemies.push_back(newEnemy);
                enemyClock.restart();
            }

            // Bullet Creation
            static bool spacePressed = false;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
                if (!spacePressed) {
                    Bullet newBullet(bulletTexture);
                    newBullet.sprite.setTexture(bulletTexture);
                    newBullet.sprite.setScale({0.1f, 0.1f});
                    newBullet.sprite.setPosition({
                        logo.getPosition().x + spriteSize.x/2 - (bulletTexture.getSize().x * 0.1f)/2,
                        logo.getPosition().y
                    });
                    newBullet.speed = -300.f;
                    bullets.push_back(newBullet);
                    spacePressed = true;
                }
            } else {
                spacePressed = false;
            }

            // Update bullets
            for (auto& bullet : bullets) {
                bullet.sprite.move({0.f, bullet.speed * deltaTime.asSeconds()});
            }

            bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                [](const Bullet& bullet) {
                    return bullet.sprite.getPosition().y < -50;
                }), bullets.end());

            // Enemies Update
            for (auto& enemy : enemies) {
                if (enemy.isBoss) {
                    // Boss AI - Three Phases
                    float healthPercent = enemy.health / enemy.maxHealth;
                    
                    // Update phase based on health
                    if (healthPercent <= 0.33f && enemy.bossPhase < 3) {
                        enemy.bossPhase = 3;
                        std::cout << "Boss entered Phase 3!\n";
                    } else if (healthPercent <= 0.66f && enemy.bossPhase < 2) {
                        enemy.bossPhase = 2;
                        enemy.spiralBulletCount = 0;
                        std::cout << "Boss entered Phase 2!\n";
                    }
                    
                    // Phase 1: Side-to-side movement, single shots
                    if (enemy.bossPhase == 1) {
                        float horizontalMove = enemy.bossDirection * enemy.speed * deltaTime.asSeconds();
                        enemy.sprite.move({horizontalMove, 0.f});
                        
                        // Reverse direction at edges
                        sf::Vector2f pos = enemy.sprite.getPosition();
                        if (pos.x <= 0 || pos.x >= 600) {
                            enemy.bossDirection *= -1.f;
                        }
                        
                        // Single shot attack every 1 second
                        if (enemy.bossAttackClock.getElapsedTime().asSeconds() > 1.0f / diffSettings.enemyFireRateMultiplier) {
                            Bullet bossBullet(enemyBulletTexture);
                            bossBullet.sprite.setScale({0.15f, 0.15f});
                            sf::Vector2f bossPos = enemy.sprite.getPosition();
                            sf::Vector2f bossSize = {bossTexture.getSize().x * 0.3f, bossTexture.getSize().y * 0.3f};
                            bossBullet.sprite.setPosition({
                                bossPos.x + bossSize.x/2 - (enemyBulletTexture.getSize().x * 0.15f)/2,
                                bossPos.y + bossSize.y
                            });
                            bossBullet.speed = 250.f;
                            enemyBullets.push_back(bossBullet);
                            enemy.bossAttackClock.restart();
                        }
                    }
                    // Phase 2: Spiral bullet pattern
                    else if (enemy.bossPhase == 2) {
                        float horizontalMove = enemy.bossDirection * enemy.speed * 0.7f * deltaTime.asSeconds();
                        enemy.sprite.move({horizontalMove, 0.f});
                        
                        sf::Vector2f pos = enemy.sprite.getPosition();
                        if (pos.x <= 0 || pos.x >= 600) {
                            enemy.bossDirection *= -1.f;
                        }
                        
                        // Spiral attack every 0.5 seconds
                        if (enemy.bossAttackClock.getElapsedTime().asSeconds() > 0.5f / diffSettings.enemyFireRateMultiplier) {
                            // Shoot 8 bullets in a spiral pattern
                            for (int i = 0; i < 8; ++i) {
                                float angle = (enemy.spiralBulletCount * 45.f + i * 45.f) * 3.14159f / 180.f;
                                Bullet spiralBullet(enemyBulletTexture);
                                spiralBullet.sprite.setScale({0.12f, 0.12f});
                                sf::Vector2f bossPos = enemy.sprite.getPosition();
                                sf::Vector2f bossSize = {bossTexture.getSize().x * 0.3f, bossTexture.getSize().y * 0.3f};
                                spiralBullet.sprite.setPosition({
                                    bossPos.x + bossSize.x/2,
                                    bossPos.y + bossSize.y/2
                                });
                                spiralBullet.speed = 200.f;
                                
                                // Store angle in sprite rotation for direction
                                spiralBullet.sprite.setRotation(sf::degrees(angle * 180.f / 3.14159f));
                                enemyBullets.push_back(spiralBullet);
                            }
                            enemy.spiralBulletCount++;
                            enemy.bossAttackClock.restart();
                        }
                    }
                    // Phase 3: Charge attacks
                    else if (enemy.bossPhase == 3) {
                        // Charge at player position
                        if (enemy.bossAttackClock.getElapsedTime().asSeconds() > 2.0f) {
                            sf::Vector2f bossPos = enemy.sprite.getPosition();
                            sf::Vector2f playerPos = logo.getPosition();
                            
                            // Calculate direction to player
                            sf::Vector2f direction = playerPos - bossPos;
                            float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
                            if (length > 0) {
                                direction /= length; // Normalize
                            }
                            
                            // Quick charge
                            enemy.sprite.move({direction.x * 300.f * deltaTime.asSeconds(), 
                                             direction.y * 300.f * deltaTime.asSeconds()});
                            
                            // Also shoot triple bullets
                            if (enemy.actionClock.getElapsedTime().asSeconds() > 0.3f) {
                                for (int i = -1; i <= 1; ++i) {
                                    Bullet chargeBullet(enemyBulletTexture);
                                    chargeBullet.sprite.setScale({0.15f, 0.15f});
                                    sf::Vector2f bossSize = {bossTexture.getSize().x * 0.3f, bossTexture.getSize().y * 0.3f};
                                    chargeBullet.sprite.setPosition({
                                        bossPos.x + bossSize.x/2 + i * 30.f,
                                        bossPos.y + bossSize.y
                                    });
                                    chargeBullet.speed = 300.f;
                                    enemyBullets.push_back(chargeBullet);
                                }
                                enemy.actionClock.restart();
                            }
                        } else {
                            // Slower movement between charges
                            float horizontalMove = enemy.bossDirection * enemy.speed * 0.5f * deltaTime.asSeconds();
                            enemy.sprite.move({horizontalMove, 0.f});
                            
                            sf::Vector2f pos = enemy.sprite.getPosition();
                            if (pos.x <= 0 || pos.x >= 600) {
                                enemy.bossDirection *= -1.f;
                            }
                        }
                    }
                    
                    // Update boss health bar
                    float bossHealthPercent = enemy.health / enemy.maxHealth;
                    bossHealthBar.setSize({400.f * bossHealthPercent, 20.f});
                    std::stringstream ss;
                    ss << "BOSS: " << static_cast<int>(enemy.health) << " / " << static_cast<int>(enemy.maxHealth);
                    bossHealthText.setString(ss.str());
                    
                } else {
                                        // Regular enemy AI
                    float verticalMove = enemy.speed * deltaTime.asSeconds();
                
                    switch (enemy.type) {
                        case 0:
                            enemy.sprite.move({0.f, verticalMove});
                            break;
                            
                        case 1:
                            {
                                float time = enemy.actionClock.getElapsedTime().asSeconds();
                                float horizontalMove = std::sin(time * 3.0f) * 100.f * deltaTime.asSeconds();
                                enemy.sprite.move({horizontalMove, verticalMove});
                            }
                            break;
                            
                        case 2:
                            {
                                enemy.sprite.move({0.f, verticalMove});
                                
                                float fireInterval = 1.5f / diffSettings.enemyFireRateMultiplier;
                                if (enemy.actionClock.getElapsedTime().asSeconds() > fireInterval) {
                                    Bullet enemyBullet(enemyBulletTexture);
                                    enemyBullet.sprite.setTexture(enemyBulletTexture);
                                    enemyBullet.sprite.setScale({0.1f, 0.1f});
                                    
                                    sf::Vector2f enemyPos = enemy.sprite.getPosition();
                                    sf::Vector2f enemySize = {
                                        enemyShooterTexture.getSize().x * 0.2f,
                                        enemyShooterTexture.getSize().y * 0.2f
                                    };
                                    
                                    enemyBullet.sprite.setPosition({
                                        enemyPos.x + enemySize.x/2 - (enemyBulletTexture.getSize().x * 0.1f)/2,
                                        enemyPos.y + enemySize.y
                                    });
                                    
                                    enemyBullet.speed = 200.f;
                                    enemyBullets.push_back(enemyBullet);
                                    enemy.actionClock.restart();
                                }
                            }
                            break;
                    }
                }
            }

            // Update enemy bullets (handle spiral bullets in phase 2)
            for (auto& bullet : enemyBullets) {
                // Check if this is a spiral bullet (has rotation)
                if (bullet.sprite.getRotation() != sf::degrees(0.f)) {
                    float angle = bullet.sprite.getRotation().asDegrees() * 3.14159f / 180.f;
                    float moveX = std::cos(angle) * bullet.speed * deltaTime.asSeconds();
                    float moveY = std::sin(angle) * bullet.speed * deltaTime.asSeconds();
                    bullet.sprite.move({moveX, moveY});
                } else {
                    bullet.sprite.move({0.f, bullet.speed * deltaTime.asSeconds()});
                }
            }

            enemyBullets.erase(std::remove_if(enemyBullets.begin(), enemyBullets.end(),
                [](const Bullet& bullet) {
                    sf::Vector2f pos = bullet.sprite.getPosition();
                    return pos.y > 550 || pos.y < -50 || pos.x < -50 || pos.x > 750;
                }), enemyBullets.end());

            // Enemy bullet hits player
            for (auto bulletIt = enemyBullets.begin(); bulletIt != enemyBullets.end(); ) {
                sf::FloatRect bulletBounds = bulletIt->sprite.getGlobalBounds();
                sf::FloatRect playerBounds = logo.getGlobalBounds();
                
                if (bulletBounds.findIntersection(playerBounds).has_value()) {
                    bulletIt = enemyBullets.erase(bulletIt);
                    healthBar.takeDamage(20.f);
                    std::cout << "Player hit by enemy bullet! Health: " << healthBar.currentHealth << "\n";
                    
                    if (healthBar.isDead()) {
                        gameState = GameState::GAME_OVER;

                        // Save to database
                        statsManager.updateStats(score, totalKills, currentWave);
                        if (highscoreManager.isHighscore(score)) {
                            highscoreManager.addHighscore(score, currentWave, totalKills, getDifficultyString(selectedDifficulty));
                            std::cout << "New highscore! " << score << " points!\n";
                        }

                        // Set up Game Over screen text
                        std::stringstream ss;
                        ss << "Final Score: " << score;
                        finalScoreText.setString(ss.str());
                        finalScoreText.setPosition({350.f - finalScoreText.getLocalBounds().size.x/2.f, 180.f});

                        ss.str("");
                        ss << "Final Wave: " << currentWave;
                        finalWaveText.setString(ss.str());
                        finalWaveText.setPosition({350.f - finalWaveText.getLocalBounds().size.x/2.f, 220.f});

                        ss.str("");
                        ss << "Total Kills: " << totalKills;
                        finalKillsText.setString(ss.str());
                        finalKillsText.setPosition({350.f - finalKillsText.getLocalBounds().size.x/2.f, 260.f});
                    }
                } else {
                    ++bulletIt;
                }
            }

            // Bullet-Enemy Collision
            for (auto bulletIt = bullets.begin(); bulletIt != bullets.end(); ) {
                bool bulletHit = false;
                
                for (auto enemyIt = enemies.begin(); enemyIt != enemies.end(); ) {
                    if (bulletIt->sprite.getGlobalBounds().findIntersection(enemyIt->sprite.getGlobalBounds()).has_value()) {
                        float damage = enemyIt->isBoss ? 20.f : 20.f; // Same damage for now
                        enemyIt->health -= damage;
                        
                        if (enemyIt->health <= 0.f) {
                            if (enemyIt->isBoss) {
                                std::cout << "BOSS DEFEATED!\n";
                                score += 5000; // Boss kill reward
                                totalKills++;
                                bossActive = false;
                            } else {
                                score += 100;
                                totalKills++;
                                enemiesKilledThisWave++;
                            }
                            
                            enemyIt = enemies.erase(enemyIt);
                            scoreText.setString("Score: " + std::to_string(score));
                        } else {
                            ++enemyIt;
                        }
                        
                        bulletHit = true;
                        break;
                    } else {
                        ++enemyIt;
                    }
                }
                
                if (bulletHit) {
                    bulletIt = bullets.erase(bulletIt);
                } else {
                    ++bulletIt;
                }
            }

            // Check if wave is complete (after all collision checks)
            isBossWave = (currentWave % 5 == 0);
            bool waveComplete = false;

            if (isBossWave) {
                // Boss wave complete when boss is defeated (no need to wait for enemies to be cleared)
                waveComplete = !bossActive;
            } else {
                // Regular wave complete when we've killed enough enemies (no need to wait for stragglers)
                waveComplete = (enemiesKilledThisWave >= enemiesNeededForWave);
            }

            if (waveComplete) {
                currentWave++;
                waveText.setString("Wave: " + std::to_string(currentWave));

                // Set up wave complete message
                std::stringstream ss;
                ss << "Wave " << (currentWave - 1) << " Complete!";
                waveCompleteText.setString(ss.str());
                sf::FloatRect wcBounds = waveCompleteText.getLocalBounds();
                waveCompleteText.setOrigin({wcBounds.position.x + wcBounds.size.x/2.f,
                                            wcBounds.position.y + wcBounds.size.y/2.f});
                waveCompleteText.setPosition({350.f, 250.f});

                gameState = GameState::WAVE_TRANSITION;
                waveTransitionClock.restart();

                // Clear remaining enemies and bullets for next wave and reset boss flag
                enemies.clear();
                enemyBullets.clear();
                bossWaveStarted = false;
            }

            // Remove enemies that went off screen
            for (auto enemyIt = enemies.begin(); enemyIt != enemies.end(); ) {
                if (enemyIt->sprite.getPosition().y > 550) {
                    enemyIt = enemies.erase(enemyIt);
                } else {
                    ++enemyIt;
                }
            }

            // Check for game over
            if (healthBar.isDead() && gameState != GameState::GAME_OVER) {
                gameState = GameState::GAME_OVER;

                // Save to database
                statsManager.updateStats(score, totalKills, currentWave);
                if (highscoreManager.isHighscore(score)) {
                    highscoreManager.addHighscore(score, currentWave, totalKills, getDifficultyString(selectedDifficulty));
                    std::cout << "New highscore! " << score << " points!\n";
                }

                // Set up Game Over screen text
                std::stringstream ss;
                ss << "Final Score: " << score;
                finalScoreText.setString(ss.str());
                finalScoreText.setPosition({350.f - finalScoreText.getLocalBounds().size.x/2.f, 180.f});

                ss.str("");
                ss << "Final Wave: " << currentWave;
                finalWaveText.setString(ss.str());
                finalWaveText.setPosition({350.f - finalWaveText.getLocalBounds().size.x/2.f, 220.f});

                ss.str("");
                ss << "Total Kills: " << totalKills;
                finalKillsText.setString(ss.str());
                finalKillsText.setPosition({350.f - finalKillsText.getLocalBounds().size.x/2.f, 260.f});
            }

            // Rendering
            window.clear(sf::Color::Blue);
            window.draw(background);
            window.draw(logo);
            

            for (auto& bullet : bullets) {
                window.draw(bullet.sprite);
            }

            for (auto& enemy : enemies) {
                window.draw(enemy.sprite);
            }

            for (auto& bullet : enemyBullets) {
                window.draw(bullet.sprite);
            }

            if (fontLoaded) {
                window.draw(scoreText);
                window.draw(waveText);
                healthBar.draw(window);

                // Draw dash cooldown indicator
                window.draw(dashCooldownBg);
                window.draw(dashCooldownBar);
                window.draw(dashText);

                // Draw boss health bar if boss is active
                if (bossActive) {
                    window.draw(bossHealthBarBg);
                    window.draw(bossHealthBar);
                    window.draw(bossHealthText);
                }
            }

            //****************************************** */
            ;
            /*************************************************** */

            window.display();

        } // End of if (gameState == GameState::PLAYING)

    } // End of while (window.isOpen())

// Cleanup music
    for (auto* music : musicTracks) {
        delete music;
    }

    return 0;
}
