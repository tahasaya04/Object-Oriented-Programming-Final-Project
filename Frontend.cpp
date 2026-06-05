#include "Frontend.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <filesystem>

namespace {
    constexpr float PI = 3.14159265358979323846f;

    const sf::Color colorPanelBg     (38, 25, 18, 220);
    const sf::Color colorPanelEdge   (245, 205, 92);
    const sf::Color colorButtonBg    (97, 60, 35);
    const sf::Color colorButtonHL    (220, 170, 60);
    const sf::Color colorTextLight   (245, 240, 220);
    const sf::Color colorTextDark    (35, 25, 20);
    const sf::Color colorAccentGold  (245, 205, 92);
    const sf::Color colorAccentGreen (122, 217, 113);

    sf::FloatRect makeRect(float x, float y, float w, float h) {
        return sf::FloatRect({x, y}, {w, h});
    }
}


void Frontend::resolveAssetBase() {
    const std::vector<std::string> candidates = {
        "Final Assets/Assets/",
        "../Final Assets/Assets/",
        "../../Final Assets/Assets/",
        "./Final Assets/Assets/",
        "Assets/",
        "../Assets/",
        "./",
    };

    const std::string sentinel = "PressStart2P.ttf";

    for (const auto& prefix : candidates) {
        std::ifstream f(prefix + sentinel);
        if (f.good()) {
            assetBase = prefix;
            audioBase = prefix + "Audio/";
            std::cout << "[Frontend] Using asset base: \"" << assetBase << "\"\n";
            return;
        }
    }

    for (const auto& prefix : candidates) {
        std::string winPrefix = prefix;
        std::replace(winPrefix.begin(), winPrefix.end(), '/', '\\');
        std::ifstream f(winPrefix + sentinel);
        if (f.good()) {
            assetBase = winPrefix;
            audioBase = winPrefix + "Audio\\";
            std::cout << "[Frontend] Using asset base: \"" << assetBase << "\"\n";
            return;
        }
    }

    assetBase = "Final Assets/Assets/";
    audioBase = "Final Assets/Assets/Audio/";
    std::cerr << "[Frontend] WARNING: Could not auto-detect assets folder.\n"
              << "  Tried these prefixes (relative to current working dir):\n";
    for (const auto& p : candidates) std::cerr << "    " << p << "\n";
    std::cerr << "  Current working directory: "
              << std::filesystem::current_path().string() << "\n"
              << "  Falling back to: " << assetBase << "\n";
}

bool Frontend::tryLoadTexture(sf::Texture& tex, const std::string& relativePath) {
    std::vector<std::string> paths;

    paths.push_back(relativePath);
    paths.push_back("./" + relativePath);
    paths.push_back("../" + relativePath);

    paths.push_back(assetBase + relativePath);
    paths.push_back("Final Assets/Assets/" + relativePath);
    paths.push_back("./Final Assets/Assets/" + relativePath);
    paths.push_back("../Final Assets/Assets/" + relativePath);

    paths.push_back("resized_assets/" + relativePath);
    paths.push_back("./resized_assets/" + relativePath);
    paths.push_back("../resized_assets/" + relativePath);

    for(const std::string& full:paths){
        if(full.empty()) continue;

        if(tex.loadFromFile(full)){
            std::cout << "[Frontend] Loaded texture: " << full << "\n";
            return true;
        }

        sf::Image img;
        if(!img.loadFromFile(full)) continue;

        sf::Vector2u sz = img.getSize();
        constexpr unsigned int MAX_DIM = 1000;
        unsigned int maxDim = std::max(sz.x,sz.y);

        if(maxDim <= MAX_DIM){
            if(tex.loadFromImage(img)){
                std::cout << "[Frontend] Loaded texture from image: " << full << "\n";
                return true;
            }
            continue;
        }

        float scale = static_cast<float>(MAX_DIM)/static_cast<float>(maxDim);
        unsigned int newW = std::max(1u,static_cast<unsigned int>(sz.x*scale));
        unsigned int newH = std::max(1u,static_cast<unsigned int>(sz.y*scale));

        sf::Image small({newW,newH},sf::Color::Transparent);
        for(unsigned int y=0;y<newH;y++){
            unsigned int sy = static_cast<unsigned int>(y/scale);
            if(sy >= sz.y) sy = sz.y-1;
            for(unsigned int x=0;x<newW;x++){
                unsigned int sx = static_cast<unsigned int>(x/scale);
                if(sx >= sz.x) sx = sz.x-1;
                small.setPixel({x,y},img.getPixel({sx,sy}));
            }
        }

        if(tex.loadFromImage(small)){
            std::cout << "[Frontend] Loaded downscaled texture: " << full << "\n";
            return true;
        }
    }

    std::cerr << "[Frontend] Failed to load texture from any path for: " << relativePath << "\n";
    return false;
}

Frontend::Frontend()
    : window(sf::VideoMode::getDesktopMode(),
             "Snakes & Ladders",
             sf::Style::Default,
             sf::State::Fullscreen),
      fontLoaded(false),
      screen(Screen::Start),
      selectedPlayerCount(2),
      selectedDifficulty(1),
      characterPickPlayer(0),
      characterTaken{false, false, false, false},
      previousGameState(GameState::WaitingForRoll),
      musicMuted(false),
      boardLoaded(false),
      startupBgLoaded(false),
      playLabelLoaded(false),
      playersLabelLoaded(false),
      diffLabelLoaded(false),
      charLabelLoaded(false),
      diceLoaded{false, false, false, false, false, false},
      characterLoaded{false, false, false, false},
      mashBgLoaded(false),
      wheelBgLoaded(false),
      diceAnimationActive(false),
      diceTimer(0.0f),
      animatedDiceFace(0),
      timingSpaceWasDown(false),
      walkingActive(false),
      walkTileFrom(1),
      walkTileTo(1),
      walkDirection(1),
      walkSegmentTimer(0.0f),
      movingTokenPosition({0.0f, 0.0f}),
      slidingActive(false),
      slideTimer(0.0f),
      slideStartPosition({0.0f, 0.0f}),
      slideEndPosition({0.0f, 0.0f}),
      minigameIntroActive(false),
      minigameIntroTimer(0.0f),
      winSoundPlayed(false)
{
    window.setFramerateLimit(144);
    window.setKeyRepeatEnabled(false);

    sf::View fixedView(sf::FloatRect({0.0f, 0.0f},
                                     {static_cast<float>(windowWidth),
                                      static_cast<float>(windowHeight)}));
    window.setView(fixedView);
    chosenCharacter.assign(4, -1);

    resolveAssetBase();
    loadAssets();
    loadSounds();

    movingTokenPosition = getTileCenter(1);
    slideStartPosition  = movingTokenPosition;
    slideEndPosition    = movingTokenPosition;
}

void Frontend::loadAssets() {
    fontLoaded = font.openFromFile(assetBase + "PressStart2P.ttf");
    if (!fontLoaded) {
        std::cerr << "[Frontend] Failed to load font: "
                  << assetBase << "PressStart2P.ttf\n";
    }

  
    boardLoaded = tryLoadTexture(boardTexture, "resized_assets/board.png");
    if(!boardLoaded) boardLoaded = tryLoadTexture(boardTexture, "board.png");

    startupBgLoaded = tryLoadTexture(startupBgTexture, "resized_assets/Startup_background.png");
    if(!startupBgLoaded) startupBgLoaded = tryLoadTexture(startupBgTexture, "UI/Startup background (1).png");
    if(!startupBgLoaded) startupBgLoaded = tryLoadTexture(startupBgTexture, "UI/Startup UI final.png");

    playLabelLoaded    = tryLoadTexture(playLabelTexture,    "UI/Play.png");
    playersLabelLoaded = tryLoadTexture(playersLabelTexture, "UI/Select player.png");
    diffLabelLoaded    = tryLoadTexture(diffLabelTexture,    "UI/Select Difficulty.png");
    charLabelLoaded    = tryLoadTexture(charLabelTexture,    "UI/Character select.png");

    for (int i = 0; i < 6; ++i) {
        diceLoaded[i] = tryLoadTexture(diceTextures[i],
                                        "Dice/Dice-" + std::to_string(i + 1) + ".png");
    }

    const std::array<std::string, 4> charFiles = {
        "Puny-Characters/red.png",
        "Puny-Characters/blue.png",
        "Puny-Characters/green.png",
        "Puny-Characters/yellow.png"
    };
    for (int i = 0; i < 4; ++i) {
        characterLoaded[i] = tryLoadTexture(characterTextures[i], charFiles[i]);
    }

    mashBgLoaded = tryLoadTexture(mashBgTexture, "resized_assets/big snake.png");
    if(!mashBgLoaded) mashBgLoaded = tryLoadTexture(mashBgTexture,
                                                    "Snake Clicker minigame asset/big snake.png");

    wheelBgLoaded = tryLoadTexture(wheelBgTexture, "resized_assets/spin the wheel.png");
    if(!wheelBgLoaded) wheelBgLoaded = tryLoadTexture(wheelBgTexture, "spin the wheel.png");
}

void Frontend::loadSounds() {
    if (levelMusic.openFromFile(audioBase + "Level Music.mp3")) {
        levelMusic.setLooping(false);
        levelMusic.setVolume(8.0f);
        levelMusic.play();
    } else {
        std::cerr << "[Frontend] Failed to load music: "
                  << audioBase << "Level Music.mp3\n";
    }

    if (clickBuffer.loadFromFile(audioBase + "Generic click.mp3")) {
        clickSound.emplace(clickBuffer);
        clickSound->setVolume(40.0f);
    }
    if (walkBuffer.loadFromFile(audioBase + "walking.mp3.mpeg")) {
        walkSound.emplace(walkBuffer);
        walkSound->setVolume(75.0f);
    }
    if (winBuffer.loadFromFile(audioBase + "win.mp3")) {
        winSound.emplace(winBuffer);
        winSound->setVolume(55.0f);
    }
    if (wheelBuffer.loadFromFile(audioBase + "spinning-wheel.mp3")) {
        wheelSound.emplace(wheelBuffer);
        wheelSound->setVolume(35.0f);
    }
}

sf::FloatRect Frontend::muteButtonRect() const {
    return makeRect(static_cast<float>(windowWidth) - 130.0f, 12.0f, 118.0f, 38.0f);
}

bool Frontend::isMuteButtonClick(sf::Vector2f mousePosition) const {
    return muteButtonRect().contains(mousePosition);
}

void Frontend::toggleMusicMute() {
    musicMuted = !musicMuted;
    if (musicMuted) {
        levelMusic.pause();
    } else {
        if (levelMusic.getStatus() != sf::Music::Status::Playing) {
            levelMusic.play();
        }
    }
}

void Frontend::drawMuteButton() {
    const sf::FloatRect r = muteButtonRect();
    sf::RectangleShape shape(r.size);
    shape.setPosition(r.position);
    shape.setFillColor(musicMuted ? sf::Color(80, 30, 30, 230)
                                   : sf::Color(38, 25, 18, 230));
    shape.setOutlineThickness(2.5f);
    shape.setOutlineColor(colorAccentGold);
    window.draw(shape);

    // Speaker icon: a small triangle + arc (or X if muted)
    const float cx = r.position.x + 18.0f;
    const float cy = r.position.y + r.size.y / 2.0f;

    sf::ConvexShape spkr;
    spkr.setPointCount(5);
    spkr.setPoint(0, {cx - 6.0f, cy - 4.0f});
    spkr.setPoint(1, {cx - 1.0f, cy - 4.0f});
    spkr.setPoint(2, {cx + 6.0f, cy - 9.0f});
    spkr.setPoint(3, {cx + 6.0f, cy + 9.0f});
    spkr.setPoint(4, {cx - 1.0f, cy + 4.0f});
    spkr.setFillColor(colorAccentGold);
    window.draw(spkr);
    sf::RectangleShape speakerLeft({5.0f, 8.0f});
    speakerLeft.setPosition({cx - 6.0f, cy - 4.0f});
    speakerLeft.setFillColor(colorAccentGold);
    window.draw(speakerLeft);

    if (musicMuted) {
        drawLine({cx - 8.0f, cy - 8.0f}, {cx + 10.0f, cy + 8.0f},
                 2.5f, sf::Color(255, 80, 80));
        drawLine({cx + 10.0f, cy - 8.0f}, {cx - 8.0f, cy + 8.0f},
                 2.5f, sf::Color(255, 80, 80));
    } else {
        sf::CircleShape arc1(3.0f);
        arc1.setOrigin({3.0f, 3.0f});
        arc1.setPosition({cx + 12.0f, cy});
        arc1.setFillColor(sf::Color::Transparent);
        arc1.setOutlineThickness(1.5f);
        arc1.setOutlineColor(colorAccentGold);
        window.draw(arc1);
    }

    drawCenteredText(musicMuted ? "MUTED" : "MUSIC", 9,
                     makeRect(r.position.x + 30.0f, r.position.y, r.size.x - 35.0f, r.size.y),
                     musicMuted ? sf::Color(255, 200, 200) : colorTextLight);
}

void Frontend::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();

        if(deltaTime > 0.50f) deltaTime = 0.50f;

        handleEvents();
        update(deltaTime);
        draw();
    }
}

void Frontend::handleEvents() {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
            break;
        }
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            handleKeyPress(keyPressed->code);
        }
        if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePressed->button == sf::Mouse::Button::Left) {
                const sf::Vector2f mp = window.mapPixelToCoords(mousePressed->position);
                handleMouseClick(mp);
            }
        }
    }
}

void Frontend::handleMouseClick(sf::Vector2f mousePosition) {
    auto playClick = [&]{ if (clickSound) clickSound->play(); };

 
    if (isMuteButtonClick(mousePosition)) {
        playClick();
        toggleMusicMute();
        return;
    }

    if (screen == Screen::Start) {
        const Button play{ makeRect(470.0f, 470.0f, 340.0f, 70.0f), "PLAY" };
        if (play.rect.contains(mousePosition)) {
            playClick();
            screen = Screen::SelectPlayers;
        }
        return;
    }

    if (screen == Screen::SelectPlayers) {
        const Button back{ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" };
        if (back.rect.contains(mousePosition)) {
            playClick();
            screen = Screen::Start;
            return;
        }

        for (int i = 0; i < 3; ++i) {
            const Button b{ makeRect(430.0f, 270.0f + i * 100.0f, 420.0f, 70.0f),
                            std::to_string(i + 2) + " PLAYERS" };
            if (b.rect.contains(mousePosition)) {
                playClick();
                selectedPlayerCount = i + 2;
                screen = Screen::SelectDifficulty;
                return;
            }
        }
        return;
    }

    if (screen == Screen::SelectDifficulty) {
        const Button back{ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" };
        if (back.rect.contains(mousePosition)) {
            playClick();
            screen = Screen::SelectPlayers;
            return;
        }

        const std::array<std::string, 3> names = { "EASY", "MEDIUM", "HARD" };
        for (int i = 0; i < 3; ++i) {
            const Button b{ makeRect(430.0f, 270.0f + i * 100.0f, 420.0f, 70.0f), names[i] };
            if (b.rect.contains(mousePosition)) {
                playClick();
                selectedDifficulty = i + 1;
                characterPickPlayer = 0;
                chosenCharacter.assign(selectedPlayerCount, -1);
                characterTaken = {false, false, false, false};
                screen = Screen::SelectCharacters;
                return;
            }
        }
        return;
    }

    if (screen == Screen::SelectCharacters) {
        const Button back{ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" };
        if (back.rect.contains(mousePosition)) {
            playClick();
            screen = Screen::SelectDifficulty;
            characterPickPlayer = 0;
            chosenCharacter.assign(selectedPlayerCount, -1);
            characterTaken = {false, false, false, false};
            return;
        }

        for (int i = 0; i < 4; ++i) {
            const sf::FloatRect card = makeRect(190.0f + i * 230.0f, 280.0f, 170.0f, 220.0f);
            if (card.contains(mousePosition) && !characterTaken[i]) {
                playClick();
                chosenCharacter[characterPickPlayer] = i;
                characterTaken[i] = true;
                ++characterPickPlayer;
                if (characterPickPlayer >= selectedPlayerCount) {
                    startGame();
                }
                return;
            }
        }
        return;
    }

    if (screen == Screen::Playing && game) {
        if (game->getState() == GameState::WaitingForRoll) {
            const Button roll{ makeRect(900.0f, 540.0f, 290.0f, 70.0f), "ROLL" };
            if (roll.rect.contains(mousePosition)) {
                playClick();
                game->requestDiceRoll();
                diceAnimationActive = true;
                diceTimer = 0.0f;
                animatedDiceFace = std::rand() % 6;
            }
        }
        if (game->getState() == GameState::GameOver) {
            const Button menu{ makeRect(485.0f, 415.0f, 310.0f, 70.0f), "MAIN MENU" };
            if (menu.rect.contains(mousePosition)) {
                playClick();
                restartToMenu();
            }
        }
    }
}

void Frontend::handleKeyPress(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Escape) {
        if (screen == Screen::Playing) {
            restartToMenu();
        }
        else if (screen == Screen::SelectPlayers) {
            screen = Screen::Start;
        }
        else if (screen == Screen::SelectDifficulty) {
            screen = Screen::SelectPlayers;
        }
        else if (screen == Screen::SelectCharacters) {
            screen = Screen::SelectDifficulty;
        }
        else {
            window.close();
        }
        return;
    }

    if (key == sf::Keyboard::Key::M) {
        toggleMusicMute();
        return;
    }

    if (screen != Screen::Playing || !game) return;

    const GameState st = game->getState();

    if (st == GameState::WaitingForRoll &&
        (key == sf::Keyboard::Key::Space || key == sf::Keyboard::Key::Enter))
    {
        if (clickSound) clickSound->play();
        game->requestDiceRoll();
        diceAnimationActive = true;
        diceTimer = 0.0f;
        animatedDiceFace = std::rand() % 6;
        return;
    }

    if (st == GameState::InMinigame && !minigameIntroActive) {
        if (key == sf::Keyboard::Key::Space) game->minigamePressSpace();
        if (key == sf::Keyboard::Key::Left  || key == sf::Keyboard::Key::A) game->minigameMoveLeft();
        if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::D) game->minigameMoveRight();

        const Minigames* active = game->getActiveMinigame();
        if(active && active->isComplete()) {
            if (wheelSound) wheelSound->stop();
            game->onMinigameComplete();
        }
    }
}

void Frontend::startGame() {
    game = std::make_unique<GameManager>(selectedPlayerCount, selectedDifficulty);
    screen = Screen::Playing;
    previousGameState = GameState::WaitingForRoll;
    walkingActive = false;
    slidingActive = false;
    minigameIntroActive = false;
    diceAnimationActive = false;
    timingSpaceWasDown = false;
    winSoundPlayed = false;
    movingTokenPosition = getTileCenter(1);
}

void Frontend::restartToMenu() {
    game.reset();
    screen = Screen::Start;
    walkingActive = false;
    slidingActive = false;
    minigameIntroActive = false;
    diceAnimationActive = false;
    timingSpaceWasDown = false;
    winSoundPlayed = false;
    if (wheelSound) wheelSound->stop();
}

void Frontend::update(float deltaTime) {
    if (screen != Screen::Playing || !game) return;

    updateDiceAnimation       (deltaTime);
    beginWalkingIfNeeded      ();
    updateWalking             (deltaTime);
    beginMinigameIntroIfNeeded();
    updateMinigame            (deltaTime);
    beginSlidingIfNeeded      ();
    updateSliding             (deltaTime);

    if (game->getState() == GameState::GameOver && !winSoundPlayed) {
        if (winSound) winSound->play();
        winSoundPlayed = true;
    }

    previousGameState = game->getState();
}

void Frontend::updateDiceAnimation(float deltaTime) {
    if (!game || game->getState() != GameState::DiceRolling) return;

    diceTimer += deltaTime;
    animatedDiceFace = static_cast<int>(diceTimer * 36.0f) % 6;

    if (diceTimer >= diceSeconds) {
        diceAnimationActive = false;
        game->onDiceAnimationComplete();
    }
}

void Frontend::beginWalkingIfNeeded() {
    if (!game) return;
    if (game->getState() != GameState::Walking || walkingActive) return;

    walkingActive = true;
    walkTileFrom  = game->getAnimFromTile();
    walkTileTo    = game->getAnimToTile();
    walkDirection = (walkTileTo >= walkTileFrom) ? 1 : -1;
    walkSegmentTimer = 0.0f;
    movingTokenPosition = getTileCenter(walkTileFrom);

    if (walkSound) walkSound->play();
}

void Frontend::updateWalking(float deltaTime) {
    if (!game || game->getState() != GameState::Walking || !walkingActive) return;

    if (walkTileFrom == walkTileTo) {
        walkingActive = false;
        game->onWalkingComplete();
        return;
    }

    walkSegmentTimer += deltaTime;
    float t = walkSegmentTimer / walkSecondsPerTile;
    if (t > 1.0f) t = 1.0f;
    float easedT = t*t*(3.0f-2.0f*t);

    const int nextTile = walkTileFrom + walkDirection;
    movingTokenPosition = lerp(getTileCenter(walkTileFrom),
                               getTileCenter(nextTile), easedT);

    if (walkSegmentTimer >= walkSecondsPerTile) {
        walkTileFrom = nextTile;
        walkSegmentTimer = 0.0f;
        movingTokenPosition = getTileCenter(walkTileFrom);

        if (walkTileFrom == walkTileTo) {
            walkingActive = false;
            game->onWalkingComplete();
        }
    }
}

void Frontend::beginMinigameIntroIfNeeded() {
    if (!game) return;
    if (game->getState() == GameState::InMinigame &&
        previousGameState != GameState::InMinigame)
    {
        minigameIntroActive = true;
        minigameIntroTimer  = 0.0f;
        timingSpaceWasDown = false;
    }
}

void Frontend::updateMinigame(float deltaTime) {
    if (!game || game->getState() != GameState::InMinigame) return;

    if (minigameIntroActive) {
        minigameIntroTimer += deltaTime;
        if (minigameIntroTimer >= minigameIntroSeconds) {
            minigameIntroActive = false;
        }
        return;
    }

    const Minigames* activeBeforeUpdate = game->getActiveMinigame();
    const bool timingActive = dynamic_cast<const TimingminiGame*>(activeBeforeUpdate) != nullptr;

    const bool spaceDownNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
    if(timingActive && spaceDownNow && !timingSpaceWasDown){
        game->minigamePressSpace();
        timingSpaceWasDown = true;

        const Minigames* active = game->getActiveMinigame();
        if(active && active->isComplete()){
            if(wheelSound) wheelSound->stop();
            game->onMinigameComplete();
        }
        return;
    }
    timingSpaceWasDown = timingActive ? spaceDownNow : false;

    if (timingActive) {
        if (wheelSound && wheelSound->getStatus() != sf::Sound::Status::Playing) {
            wheelSound->play();
        }
    }

    float remaining = deltaTime;
    while(remaining > 0.0f && game && game->getState() == GameState::InMinigame){
        float step = remaining;
        if(step > 1.0f/120.0f) step = 1.0f/120.0f;

        game->updateMinigame(step);
        remaining -= step;

        const Minigames* active = game->getActiveMinigame();
        if (active && active->isComplete()) {
            if (wheelSound) wheelSound->stop();
            game->onMinigameComplete();
            break;
        }
    }
}

void Frontend::beginSlidingIfNeeded() {
    if (!game) return;
    if (game->getState() != GameState::Sliding || slidingActive) return;

    slidingActive = true;
    slideTimer    = 0.0f;
    slideStartPosition = getTileCenter(game->getAnimFromTile());
    slideEndPosition   = getTileCenter(game->getAnimToTile());
}

void Frontend::updateSliding(float deltaTime) {
    if (!game || game->getState() != GameState::Sliding || !slidingActive) return;

    slideTimer += deltaTime;
    float t = slideTimer / slideSeconds;
    if (t > 1.0f) t = 1.0f;
    float easedT = t*t*(3.0f-2.0f*t);
    movingTokenPosition = lerp(slideStartPosition, slideEndPosition, easedT);

    if (slideTimer >= slideSeconds) {
        slidingActive = false;
        game->onSlideComplete();
    }
}

void Frontend::draw() {
    window.clear(sf::Color(22, 18, 14));

    switch (screen) {
        case Screen::Start:            drawStartScreen();         break;
        case Screen::SelectPlayers:    drawPlayerSelectScreen();  break;
        case Screen::SelectDifficulty: drawDifficultyScreen();    break;
        case Screen::SelectCharacters: drawCharacterScreen();     break;
        case Screen::Playing:          drawGameScreen();          break;
    }

    drawMuteButton();

    window.display();
}


static void drawScaledFullscreen(sf::RenderWindow& w, const sf::Texture& tex,
                                 unsigned int winW, unsigned int winH) {
    sf::Sprite s(tex);
    sf::Vector2u sz = tex.getSize();
    if (sz.x == 0 || sz.y == 0) return;
    const float sx = static_cast<float>(winW) / sz.x;
    const float sy = static_cast<float>(winH) / sz.y;
    s.setScale({sx, sy});
    w.draw(s);
}

void Frontend::drawStartScreen() {
    if (startupBgLoaded) {
        drawScaledFullscreen(window, startupBgTexture, windowWidth, windowHeight);
    } else {
        // Fallback: dark-green forest-ish gradient if asset missing.
        sf::RectangleShape veil({static_cast<float>(windowWidth),
                                  static_cast<float>(windowHeight)});
        veil.setFillColor(sf::Color(35, 50, 35));
        window.draw(veil);
        drawCenteredText("(Startup_background.png missing - check assets folder)", 11,
                         makeRect(0.0f, 100.0f, windowWidth, 30.0f),
                         sf::Color(255, 200, 200));
    }

    sf::RectangleShape veil({static_cast<float>(windowWidth),
                              static_cast<float>(windowHeight)});
    veil.setFillColor(sf::Color(0, 0, 0, 60));
    window.draw(veil);


    drawButton({ makeRect(470.0f, 470.0f, 340.0f, 80.0f), "PLAY" }, true);

    drawCenteredText("Land on a snake or ladder to trigger a challenge!", 10,
                     makeRect(0.0f, 580.0f, windowWidth, 25.0f),
                     colorTextLight);
    drawCenteredText("ESC: Quit  |  M: Toggle music", 9,
                     makeRect(0.0f, windowHeight - 28.0f, windowWidth, 20.0f),
                     sf::Color(200, 200, 210));
}

void Frontend::drawPlayerSelectScreen() {
    if (startupBgLoaded) drawScaledFullscreen(window, startupBgTexture, windowWidth, windowHeight);
    sf::RectangleShape veil({static_cast<float>(windowWidth),
                             static_cast<float>(windowHeight)});
    veil.setFillColor(sf::Color(0, 0, 0, 130));
    window.draw(veil);

    if (playersLabelLoaded) {
        drawTextureToRect(playersLabelTexture, makeRect(340.0f, 100.0f, 600.0f, 130.0f));
    } else {
        drawCenteredText("SELECT PLAYERS", 32,
                         makeRect(0.0f, 130.0f, windowWidth, 80.0f),
                         colorAccentGold);
    }

    for (int i = 0; i < 3; ++i) {
        drawButton({ makeRect(430.0f, 270.0f + i * 100.0f, 420.0f, 70.0f),
                     std::to_string(i + 2) + " PLAYERS" });
    }

    drawButton({ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" });
    drawCenteredText("ESC also goes back to menu", 10,
                     makeRect(0.0f, windowHeight - 30.0f, windowWidth, 20.0f),
                     sf::Color(200, 200, 210));
}

void Frontend::drawDifficultyScreen() {
    if (startupBgLoaded) drawScaledFullscreen(window, startupBgTexture, windowWidth, windowHeight);
    sf::RectangleShape veil({static_cast<float>(windowWidth),
                             static_cast<float>(windowHeight)});
    veil.setFillColor(sf::Color(0, 0, 0, 130));
    window.draw(veil);

    if (diffLabelLoaded) {
        drawTextureToRect(diffLabelTexture, makeRect(290.0f, 100.0f, 700.0f, 130.0f));
    } else {
        drawCenteredText("SELECT DIFFICULTY", 30,
                         makeRect(0.0f, 130.0f, windowWidth, 80.0f),
                         colorAccentGold);
    }

    drawButton({ makeRect(430.0f, 270.0f, 420.0f, 70.0f), "EASY"   });
    drawButton({ makeRect(430.0f, 370.0f, 420.0f, 70.0f), "MEDIUM" });
    drawButton({ makeRect(430.0f, 470.0f, 420.0f, 70.0f), "HARD"   });
    drawButton({ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" });
    drawCenteredText("ESC: back to player select", 10,
                     makeRect(0.0f, windowHeight - 30.0f, windowWidth, 20.0f),
                     sf::Color(200, 200, 210));
}

void Frontend::drawCharacterScreen() {
    if (startupBgLoaded) drawScaledFullscreen(window, startupBgTexture, windowWidth, windowHeight);
    sf::RectangleShape veil({static_cast<float>(windowWidth),
                             static_cast<float>(windowHeight)});
    veil.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(veil);

    drawCenteredText("CHOOSE CHARACTER", 28,
                     makeRect(0.0f, 90.0f, windowWidth, 60.0f),
                     colorAccentGold);
    drawCenteredText("PLAYER " + std::to_string(characterPickPlayer + 1) + "  PICKS NOW",
                     16, makeRect(0.0f, 165.0f, windowWidth, 40.0f),
                     colorTextLight);

    const std::array<std::string, 4> labels = { "RED", "BLUE", "GREEN", "YELLOW" };
    for (int i = 0; i < 4; ++i) {
        const sf::FloatRect card = makeRect(190.0f + i * 230.0f, 280.0f, 170.0f, 220.0f);

        sf::RectangleShape rect(card.size);
        rect.setPosition(card.position);
        rect.setFillColor(characterTaken[i] ? sf::Color(40, 30, 22, 180)
                                             : sf::Color(70, 45, 30, 220));
        rect.setOutlineThickness(3.0f);
        rect.setOutlineColor(characterTaken[i] ? sf::Color(95, 80, 70)
                                                : colorAccentGold);
        window.draw(rect);

        drawCenteredText(std::to_string(i + 1), 24,
                         makeRect(card.position.x, card.position.y + 10.0f,
                                  card.size.x, 30.0f),
                         colorAccentGold);

        if (characterLoaded[i]) {
            sf::Sprite sp(characterTextures[i]);
            const sf::Vector2u sz = characterTextures[i].getSize();
            const float scale = 110.0f / static_cast<float>(std::max(sz.x, sz.y));
            sp.setScale({scale, scale});
            const sf::FloatRect b = sp.getLocalBounds();
            sp.setOrigin({b.position.x + b.size.x / 2.0f,
                          b.position.y + b.size.y / 2.0f});
            sp.setPosition({card.position.x + card.size.x / 2.0f,
                            card.position.y + 110.0f});
            if (characterTaken[i]) sp.setColor(sf::Color(120, 120, 120, 160));
            window.draw(sp);
        }

        drawCenteredText(characterTaken[i] ? "TAKEN" : labels[i], 12,
                         makeRect(card.position.x, card.position.y + 180.0f,
                                  card.size.x, 30.0f),
                         colorTextLight);
    }

    drawButton({ makeRect(40.0f, 630.0f, 180.0f, 50.0f), "BACK" });
    drawCenteredText("ESC: back to difficulty", 10,
                     makeRect(0.0f, windowHeight - 30.0f, windowWidth, 20.0f),
                     sf::Color(200, 200, 210));
}

void Frontend::drawGameScreen() {
    drawBoard();
    drawLadders();
    drawSnakes();
    drawTokens();
    drawSidePanel();

    if (game && game->getState() == GameState::InMinigame) drawMinigameOverlay();
    if (game && game->getState() == GameState::GameOver)   drawGameOverOverlay();
}

void Frontend::drawBoard() {
    if (boardLoaded) {
        sf::Sprite s(boardTexture);
        const sf::Vector2u sz = boardTexture.getSize();
        s.setScale({ boardDisplayW / sz.x, boardDisplayH / sz.y });
        s.setPosition({ boardDisplayX, boardDisplayY });
        window.draw(s);
    } else {
        sf::RectangleShape r({ boardDisplayW, boardDisplayH });
        r.setPosition({ boardDisplayX, boardDisplayY });
        r.setFillColor(sf::Color(60, 75, 50));
        r.setOutlineThickness(3.0f);
        r.setOutlineColor(colorAccentGold);
        window.draw(r);
        drawCenteredText("BOARD ASSET MISSING", 12,
                         makeRect(boardDisplayX, boardDisplayY + boardDisplayH / 2.0f,
                                  boardDisplayW, 30.0f),
                         sf::Color::White);
    }
}

sf::Vector2f Frontend::getTileCenter(int tile) const {
    if (tile < 1)   tile = 1;
    if (tile > 100) tile = 100;

    const int rowFromBottom = (tile - 1) / 10;
    const int colInRow      = (tile - 1) % 10;

    int col;
    if (rowFromBottom % 2 == 0) col = colInRow;
    else                        col = 9 - colInRow;

 
    constexpr float gridFracLeft   = 288.0f  / 1672.0f;
    constexpr float gridFracRight  = 1401.0f / 1672.0f;
    constexpr float gridFracTop    = 113.0f  / 941.0f;
    constexpr float gridFracBottom = 867.0f  / 941.0f;

    const sf::Vector2u sz = boardLoaded ? boardTexture.getSize() : sf::Vector2u(1672, 941);
    const float gridL = gridFracLeft   * sz.x;
    const float gridR = gridFracRight  * sz.x;
    const float gridT = gridFracTop    * sz.y;
    const float gridB = gridFracBottom * sz.y;

    const float cellW = (gridR - gridL) / 10.0f;
    const float cellH = (gridB - gridT) / 10.0f;
    const float srcX  = gridL + col * cellW + cellW * 0.5f;
    const float srcY  = gridB - rowFromBottom * cellH - cellH * 0.5f;

    const float scaleX = boardDisplayW / static_cast<float>(sz.x);
    const float scaleY = boardDisplayH / static_cast<float>(sz.y);

    return { boardDisplayX + srcX * scaleX,
             boardDisplayY + srcY * scaleY };
}

void Frontend::drawLadders() {
    if (!game) return;
    const Board& board = game->getBoard();

    for (const auto& [bottom, top] : board.getLadders()) {
        const sf::Vector2f start = getTileCenter(bottom);
        const sf::Vector2f end   = getTileCenter(top);
        const sf::Vector2f dir   = end - start;
        const float length = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (length < 1.0f) continue;

        const sf::Vector2f normal{ -dir.y / length, dir.x / length };
        const sf::Vector2f railOffset = normal * 9.0f;

        drawLine(start - railOffset, end - railOffset, 4.5f, sf::Color(120, 70, 35));
        drawLine(start + railOffset, end + railOffset, 4.5f, sf::Color(120, 70, 35));

        int rungs = static_cast<int>(length / 28.0f);
        if (rungs < 2) rungs = 2;
        for (int i = 1; i < rungs; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(rungs);
            const sf::Vector2f c = lerp(start, end, t);
            drawLine(c - railOffset * 1.15f, c + railOffset * 1.15f,
                     3.5f, sf::Color(214, 154, 84));
        }
    }
}

void Frontend::drawProceduralSnake(sf::Vector2f head, sf::Vector2f tail, int colorSeed) {
    sf::Color body, belly, scale;
    switch (colorSeed % 3) {
        case 0: body = sf::Color( 70,135, 65); belly = sf::Color(160,200, 90); scale = sf::Color( 40, 90, 45); break;
        case 1: body = sf::Color(110, 60,140); belly = sf::Color(200,140,200); scale = sf::Color( 70, 30, 95); break;
        default:body = sf::Color(190,110, 50); belly = sf::Color(240,200,120); scale = sf::Color(120, 65, 25); break;
    }

    const sf::Vector2f mid = (head + tail) * 0.5f;
    const sf::Vector2f dir = tail - head;
    const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 1.0f) return;
    const sf::Vector2f normal{ -dir.y / len, dir.x / len };
    const float curvature = std::min(len * 0.20f, 36.0f) * (colorSeed % 2 == 0 ? 1.0f : -1.0f);
    const sf::Vector2f ctrl = mid + normal * curvature;

    const int N = 32;
    std::vector<sf::Vector2f> pts; pts.reserve(N + 1);
    for (int i = 0; i <= N; ++i) {
        const float t  = static_cast<float>(i) / static_cast<float>(N);
        const float u  = 1.0f - t;
        const sf::Vector2f p = head * (u * u) + ctrl * (2.0f * u * t) + tail * (t * t);
        pts.push_back(p);
    }

    auto thicknessAt = [](float t) {
        return 13.0f * (1.0f - t) + 3.0f * t;
    };

    sf::VertexArray bodyStrip (sf::PrimitiveType::TriangleStrip, (N + 1) * 2);
    sf::VertexArray bellyStrip(sf::PrimitiveType::TriangleStrip, (N + 1) * 2);
    for (int i = 0; i <= N; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(N);
        sf::Vector2f tangent;
        if (i < N) tangent = pts[i + 1] - pts[i];
        else       tangent = pts[i] - pts[i - 1];
        const float tl = std::sqrt(tangent.x * tangent.x + tangent.y * tangent.y);
        if (tl < 0.0001f) continue;
        const sf::Vector2f n{ -tangent.y / tl, tangent.x / tl };
        const float th = thicknessAt(t);
        bodyStrip[i * 2 + 0].position = pts[i] + n * th;
        bodyStrip[i * 2 + 1].position = pts[i] - n * th;
        bodyStrip[i * 2 + 0].color    = body;
        bodyStrip[i * 2 + 1].color    = body;
        bellyStrip[i * 2 + 0].position = pts[i] + n * (th * 0.45f);
        bellyStrip[i * 2 + 1].position = pts[i] - n * (th * 0.45f);
        bellyStrip[i * 2 + 0].color    = belly;
        bellyStrip[i * 2 + 1].color    = belly;
    }
    window.draw(bodyStrip);
    window.draw(bellyStrip);

    for (int i = 2; i < N - 1; i += 3) {
        sf::Vector2f tangent = pts[i + 1] - pts[i];
        const float tl = std::sqrt(tangent.x * tangent.x + tangent.y * tangent.y);
        if (tl < 0.0001f) continue;
        const sf::Vector2f nrm{ -tangent.y / tl, tangent.x / tl };
        const float t  = static_cast<float>(i) / static_cast<float>(N);
        const float th = thicknessAt(t) * 0.75f;
        drawLine(pts[i] - nrm * th, pts[i] + nrm * th, 1.5f, scale);
    }

    sf::CircleShape headShape(11.0f);
    headShape.setOrigin({11.0f, 11.0f});
    headShape.setPosition(head);
    headShape.setFillColor(body);
    headShape.setOutlineThickness(1.5f);
    headShape.setOutlineColor(scale);
    window.draw(headShape);

    const sf::Vector2f forward = pts[1] - pts[0];
    const float fl = std::sqrt(forward.x * forward.x + forward.y * forward.y);
    if (fl > 0.001f) {
        const sf::Vector2f f{ forward.x / fl, forward.y / fl };
        const sf::Vector2f n{ -f.y, f.x };
        for (int side = -1; side <= 1; side += 2) {
            const sf::Vector2f eyePos = head + n * (4.5f * side) - f * 1.0f;
            sf::CircleShape eye(2.7f);
            eye.setOrigin({2.7f, 2.7f});
            eye.setPosition(eyePos);
            eye.setFillColor(sf::Color::White);
            window.draw(eye);
            sf::CircleShape pupil(1.3f);
            pupil.setOrigin({1.3f, 1.3f});
            pupil.setPosition(eyePos);
            pupil.setFillColor(sf::Color::Black);
            window.draw(pupil);
        }
        const sf::Vector2f tongueBase = head - f * 8.0f;
        const sf::Vector2f tongueTip  = tongueBase - f * 9.0f;
        drawLine(head - f * 11.0f, tongueTip, 1.8f, sf::Color(220, 60, 80));
        drawLine(tongueTip, tongueTip - f * 3.0f + n * 2.5f, 1.6f, sf::Color(220, 60, 80));
        drawLine(tongueTip, tongueTip - f * 3.0f - n * 2.5f, 1.6f, sf::Color(220, 60, 80));
    }
}

void Frontend::drawSnakes() {
    if (!game) return;
    const Board& board = game->getBoard();
    int idx = 0;
    for (const auto& [head, tail] : board.getSnakes()) {
        const sf::Vector2f h = getTileCenter(head);
        const sf::Vector2f t = getTileCenter(tail);
        drawProceduralSnake(h, t, head + idx);
        ++idx;
    }
}

void Frontend::drawTokens() {
    if (!game) return;

    for (int i = 0; i < game->getNumPlayers(); ++i) {
        sf::Vector2f position = getTileCenter(game->getPlayer(i).getpositions());

        if (i == game->getCurrentPlayerIndex()) {
            if (walkingActive && game->getState() == GameState::Walking)  position = movingTokenPosition;
            if (slidingActive && game->getState() == GameState::Sliding)  position = movingTokenPosition;
        }

        const float ox = (i % 2 == 0) ? -10.0f : 10.0f;
        const float oy = (i < 2)      ? -10.0f : 10.0f;
        position += sf::Vector2f{ ox, oy };

        const int texIdx = textureIndexForPlayer(i);
        if (texIdx >= 0 && characterLoaded[texIdx]) {
            sf::Sprite sp(characterTextures[texIdx]);
            const sf::Vector2u sz = characterTextures[texIdx].getSize();
            const float scale = 32.0f / static_cast<float>(std::max(sz.x, sz.y));
            sp.setScale({scale, scale});
            const sf::FloatRect b = sp.getLocalBounds();
            sp.setOrigin({ b.position.x + b.size.x / 2.0f,
                           b.position.y + b.size.y / 2.0f });
            sp.setPosition(position);
            window.draw(sp);
        } else {
            const std::array<sf::Color, 4> palette = {
                sf::Color::Red, sf::Color::Blue, sf::Color::Green, sf::Color::Yellow
            };
            sf::CircleShape c(11.0f);
            c.setOrigin({11.0f, 11.0f});
            c.setPosition(position);
            c.setFillColor(palette[i % 4]);
            c.setOutlineThickness(2.0f);
            c.setOutlineColor(sf::Color::Black);
            window.draw(c);
        }
    }
}

void Frontend::drawSidePanel() {
    if (!game) return;

    sf::RectangleShape panel({ 380.0f, 660.0f });
    panel.setPosition({ 880.0f, 30.0f });
    panel.setFillColor(colorPanelBg);
    panel.setOutlineThickness(3.0f);
    panel.setOutlineColor(colorPanelEdge);
    window.draw(panel);

    drawText("SNAKES & LADDERS", 16, { 905.0f, 60.0f }, colorAccentGold);
    drawText("Difficulty: " + difficultyName(), 11, { 905.0f, 110.0f }, colorTextLight);

    drawText("Turn:", 12, { 905.0f, 150.0f }, colorTextLight);
    {
        const int curIdx = game->getCurrentPlayerIndex();
        const sf::Color pc = playerColor(curIdx);
        sf::CircleShape badge(14.0f);
        badge.setOrigin({14.0f, 14.0f});
        badge.setPosition({ 985.0f, 158.0f });
        badge.setFillColor(pc);
        badge.setOutlineThickness(2.0f);
        badge.setOutlineColor(sf::Color::Black);
        window.draw(badge);
        drawText("Player " + std::to_string(curIdx + 1), 13,
                 { 1010.0f, 152.0f }, colorTextLight);
    }

    drawText("State: " + gameStateName(), 10, { 905.0f, 195.0f }, sf::Color(210, 210, 225));

    const int diceFace = getVisibleDiceFace();
    const sf::FloatRect diceArea = makeRect(960.0f, 280.0f, 220.0f, 220.0f);

    if (diceFace >= 0 && diceLoaded[diceFace]) {
        sf::Sprite sp(diceTextures[diceFace]);
        const sf::Vector2u sz = diceTextures[diceFace].getSize();
        const float scale = 200.0f / static_cast<float>(std::max(sz.x, sz.y));
        sp.setScale({scale, scale});
        const sf::FloatRect b = sp.getLocalBounds();
        sp.setOrigin({ b.position.x + b.size.x / 2.0f,
                       b.position.y + b.size.y / 2.0f });
        sp.setPosition({ diceArea.position.x + diceArea.size.x / 2.0f,
                         diceArea.position.y + diceArea.size.y / 2.0f });
        window.draw(sp);
    } else {
        sf::RectangleShape box({200.0f, 200.0f});
        box.setPosition({ diceArea.position.x + 10.0f, diceArea.position.y + 10.0f });
        box.setFillColor(sf::Color(235, 235, 235));
        box.setOutlineThickness(3.0f);
        box.setOutlineColor(sf::Color::Black);
        window.draw(box);
        const int n = (game->getLastDiceRoll() == 0) ? 1 : game->getLastDiceRoll();
        drawCenteredText(std::to_string(n), 50,
                         makeRect(diceArea.position.x + 10.0f,
                                  diceArea.position.y + 10.0f,
                                  200.0f, 200.0f),
                         sf::Color::Black);
    }

    if (game->getState() == GameState::WaitingForRoll) {
        drawButton({ makeRect(900.0f, 540.0f, 290.0f, 70.0f), "ROLL" }, true);
        drawCenteredText("(SPACE also rolls)", 9,
                         makeRect(880.0f, 615.0f, 380.0f, 25.0f),
                         sf::Color(190, 190, 200));
    } else if (game->getState() != GameState::GameOver) {
        drawCenteredText("...action in progress...", 10,
                         makeRect(880.0f, 555.0f, 380.0f, 25.0f),
                         sf::Color(190, 190, 200));
    }
}

void Frontend::drawMinigameOverlay() {
    if (!game) return;

    sf::RectangleShape shade({ static_cast<float>(windowWidth),
                               static_cast<float>(windowHeight) });
    shade.setFillColor(sf::Color(0, 0, 0, 200));
    window.draw(shade);

    if (minigameIntroActive) {
        const std::string title = game->isPlayingForLadder() ? "LADDER CHALLENGE"
                                                             : "SNAKE CHALLENGE";
        drawCenteredText(title, 32,
                         makeRect(0.0f, 270.0f, windowWidth, 60.0f),
                         colorAccentGold);
        drawCenteredText(game->isPlayingForLadder()
                         ? "Win to climb up!"
                         : "Win to dodge the snake!", 16,
                         makeRect(0.0f, 350.0f, windowWidth, 40.0f),
                         colorTextLight);
        drawCenteredText("Get ready...", 14,
                         makeRect(0.0f, 420.0f, windowWidth, 30.0f),
                         sf::Color(220, 220, 220));
        return;
    }

    const Minigames* active = game->getActiveMinigame();
    if      (const auto* dodge    = dynamic_cast<const DodgeMiniGame*>   (active)) drawDodgeMinigame(dodge);
    else if (const auto* timing   = dynamic_cast<const TimingminiGame*>  (active)) drawTimingMinigame(timing);
    else if (const auto* sequence = dynamic_cast<const SequenceMiniGame*>(active)) drawSequenceMinigame(sequence);
    else if (const auto* mash     = dynamic_cast<const MashMiniGame*>    (active)) drawMashMinigame(mash);
}

void Frontend::drawMashMinigame(const MashMiniGame* mg) {
    sf::RectangleShape bg({ static_cast<float>(windowWidth),
                            static_cast<float>(windowHeight) });
    bg.setFillColor(sf::Color(28, 17, 24));
    window.draw(bg);

    sf::RectangleShape ribbon({ 760.0f, 64.0f });
    ribbon.setPosition({ 260.0f, 28.0f });
    ribbon.setFillColor(sf::Color(38, 25, 18, 235));
    ribbon.setOutlineThickness(3.0f);
    ribbon.setOutlineColor(colorAccentGold);
    window.draw(ribbon);

    drawCenteredText("SNAKE GRIP ESCAPE", 24,
                     makeRect(260.0f, 28.0f, 760.0f, 64.0f),
                     colorAccentGold);
    drawCenteredText("Mash SPACE until the target reaches zero",
                     12, makeRect(0.0f, 104.0f, windowWidth, 32.0f),
                     colorTextLight);

    const float timeLeft = mg->getRemainingTime();
    const int remain = mg->getRemainingPresses();

    for(int i=0;i<14;i++){
        float x = 255.0f + i*58.0f;
        float y = 300.0f + std::sin(static_cast<float>(i)*0.85f)*34.0f;
        sf::CircleShape body(30.0f);
        body.setOrigin({30.0f,30.0f});
        body.setPosition({x,y});
        body.setFillColor(sf::Color(72, 175, 62));
        body.setOutlineThickness(2.0f);
        body.setOutlineColor(sf::Color(30, 80, 32));
        window.draw(body);
    }

    sf::CircleShape head(42.0f);
    head.setOrigin({42.0f,42.0f});
    head.setPosition({1045.0f,292.0f});
    head.setFillColor(sf::Color(95, 205, 78));
    head.setOutlineThickness(3.0f);
    head.setOutlineColor(sf::Color(30, 80, 32));
    window.draw(head);

    sf::CircleShape eye1(5.0f); eye1.setOrigin({5.0f,5.0f});
    eye1.setPosition({1028.0f,280.0f}); eye1.setFillColor(sf::Color::Red); window.draw(eye1);
    sf::CircleShape eye2(5.0f); eye2.setOrigin({5.0f,5.0f});
    eye2.setPosition({1060.0f,280.0f}); eye2.setFillColor(sf::Color::Red); window.draw(eye2);

    sf::RectangleShape targetBox({500.0f, 96.0f});
    targetBox.setPosition({390.0f, 420.0f});
    targetBox.setFillColor(sf::Color(38, 25, 18, 235));
    targetBox.setOutlineThickness(3.0f);
    targetBox.setOutlineColor(colorAccentGold);
    window.draw(targetBox);

    drawCenteredText("Remaining presses: " + std::to_string(remain), 20,
                     makeRect(390.0f, 424.0f, 500.0f, 30.0f),
                     colorTextLight);
    drawCenteredText("Target: " + std::to_string(mg->getTargetPresses()) +
                     "   Done: " + std::to_string(mg->getCurrentPresses()),
                     12, makeRect(390.0f, 455.0f, 500.0f, 24.0f),
                     sf::Color(230, 220, 185));
    drawCenteredText("Time: " + std::to_string(static_cast<int>(std::ceil(timeLeft))) + " s", 18,
                     makeRect(390.0f, 482.0f, 500.0f, 30.0f),
                     colorAccentGold);

    const sf::FloatRect barBg = makeRect(250.0f, 575.0f, 780.0f, 34.0f);
    sf::RectangleShape barBack(barBg.size);
    barBack.setPosition(barBg.position);
    barBack.setFillColor(sf::Color(25, 18, 15, 235));
    barBack.setOutlineThickness(2.0f);
    barBack.setOutlineColor(colorAccentGold);
    window.draw(barBack);

    float maxTime = 30.0f;
    if(selectedDifficulty == 2) maxTime = 25.0f;
    if(selectedDifficulty == 3) maxTime = 20.0f;

    float ratio = timeLeft / maxTime;
    if(ratio < 0.0f) ratio = 0.0f;
    if(ratio > 1.0f) ratio = 1.0f;

    sf::RectangleShape fill({barBg.size.x * ratio, barBg.size.y});
    fill.setPosition(barBg.position);
    fill.setFillColor(sf::Color(215, 80, 65));
    window.draw(fill);
}

void Frontend::drawDodgeMinigame(const DodgeMiniGame* mg) {
    sf::RectangleShape bg({ static_cast<float>(windowWidth),
                            static_cast<float>(windowHeight) });
    bg.setFillColor(sf::Color(18, 14, 22));
    window.draw(bg);

    sf::RectangleShape ribbon({ 720.0f, 60.0f });
    ribbon.setPosition({ 280.0f, 25.0f });
    ribbon.setFillColor(sf::Color(38, 25, 18, 230));
    ribbon.setOutlineThickness(3.0f);
    ribbon.setOutlineColor(colorAccentGold);
    window.draw(ribbon);
    drawCenteredText("DODGE THE SNAKES!", 24,
                     makeRect(280.0f, 25.0f, 720.0f, 60.0f),
                     colorAccentGold);
    drawCenteredText("Use  LEFT / RIGHT  or  A / D",
                     12, makeRect(280.0f, 95.0f, 720.0f, 30.0f),
                     colorTextLight);

    const sf::FloatRect arena = makeRect(340.0f, 140.0f, 600.0f, 460.0f);
    sf::RectangleShape arenaShape(arena.size);
    arenaShape.setPosition(arena.position);
    arenaShape.setFillColor(sf::Color(28, 22, 30));
    arenaShape.setOutlineThickness(3.0f);
    arenaShape.setOutlineColor(colorAccentGreen);
    window.draw(arenaShape);

    const float laneW = arena.size.x / 5.0f;
    for (int i = 1; i < 5; ++i) {
        drawLine({ arena.position.x + i * laneW, arena.position.y },
                 { arena.position.x + i * laneW, arena.position.y + arena.size.y },
                 1.0f, sf::Color(60, 50, 70));
    }

    for (const auto& fs : mg->getsnakes()) {
        const float x = arena.position.x + fs.column * laneW + laneW / 2.0f;
        const float y = arena.position.y + (fs.ypos / 100.0f) * arena.size.y;

        drawTaperedLine({x, y - 30.0f}, {x, y}, 2.0f, 8.0f, sf::Color(60, 130, 60));

        sf::CircleShape head(11.0f);
        head.setOrigin({11.0f, 11.0f});
        head.setPosition({x, y});
        head.setFillColor(sf::Color(95, 195, 75));
        head.setOutlineThickness(1.5f);
        head.setOutlineColor(sf::Color(40, 90, 40));
        window.draw(head);
        sf::CircleShape eyeL(1.6f); eyeL.setOrigin({1.6f, 1.6f});
        eyeL.setPosition({ x - 3.0f, y - 1.5f });
        eyeL.setFillColor(sf::Color::Red); window.draw(eyeL);
        sf::CircleShape eyeR(1.6f); eyeR.setOrigin({1.6f, 1.6f});
        eyeR.setPosition({ x + 3.0f, y - 1.5f });
        eyeR.setFillColor(sf::Color::Red); window.draw(eyeR);
    }

    const int curPlayer = game->getCurrentPlayerIndex();
    const int texIdx    = textureIndexForPlayer(curPlayer);
    const int playerCol = mg->getPlayerColumn();
    const float px = arena.position.x + playerCol * laneW + laneW / 2.0f;
    const float py = arena.position.y + arena.size.y - 35.0f;

    if (texIdx >= 0 && characterLoaded[texIdx]) {
        sf::Sprite sp(characterTextures[texIdx]);
        const sf::Vector2u sz = characterTextures[texIdx].getSize();
        const float scale = 60.0f / static_cast<float>(std::max(sz.x, sz.y));
        sp.setScale({scale, scale});
        const sf::FloatRect b = sp.getLocalBounds();
        sp.setOrigin({ b.position.x + b.size.x / 2.0f,
                       b.position.y + b.size.y / 2.0f });
        sp.setPosition({px, py});
        window.draw(sp);
    } else {
        sf::RectangleShape pl({36.0f, 22.0f});
        pl.setOrigin({18.0f, 11.0f});
        pl.setPosition({px, py});
        pl.setFillColor(playerColor(curPlayer));
        pl.setOutlineThickness(2.0f);
        pl.setOutlineColor(sf::Color::Black);
        window.draw(pl);
    }

    drawCenteredText("Survive: " +
                     std::to_string(static_cast<int>(std::ceil(mg->getTimeRemaining()))) + " s",
                     16, makeRect(0.0f, 620.0f, windowWidth, 35.0f),
                     colorTextLight);
}

void Frontend::drawTimingMinigame(const TimingminiGame* mg) {
    
    sf::RectangleShape bg({ static_cast<float>(windowWidth),
                            static_cast<float>(windowHeight) });
    bg.setFillColor(sf::Color(18, 22, 36));
    window.draw(bg);

    sf::RectangleShape panel({ 900.0f, 620.0f });
    panel.setPosition({190.0f, 50.0f});
    panel.setFillColor(sf::Color(32, 36, 58, 245));
    panel.setOutlineThickness(4.0f);
    panel.setOutlineColor(colorAccentGold);
    window.draw(panel);

    drawCenteredText("STOP INSIDE THE GREEN AREA", 22,
                     makeRect(0.0f, 76.0f, windowWidth, 42.0f),
                     colorAccentGold);
    drawCenteredText("Press SPACE - edge hits count", 12,
                     makeRect(0.0f, 118.0f, windowWidth, 30.0f),
                     colorTextLight);

    const sf::Vector2f center{ 640.0f, 390.0f };
    const float radius = 178.0f;

    sf::CircleShape outer(radius + 26.0f);
    outer.setOrigin({radius + 26.0f, radius + 26.0f});
    outer.setPosition(center);
    outer.setFillColor(sf::Color(13, 15, 26));
    outer.setOutlineThickness(6.0f);
    outer.setOutlineColor(sf::Color(245, 205, 92));
    window.draw(outer);

    sf::CircleShape base(radius);
    base.setOrigin({radius, radius});
    base.setPosition(center);
    base.setFillColor(sf::Color(54, 58, 88));
    base.setOutlineThickness(3.0f);
    base.setOutlineColor(sf::Color(235, 235, 230));
    window.draw(base);

   
    const float zStart = mg->getZoneStart();
    const float zEnd = mg->getZoneEnd();
    const int steps = 140;

    sf::ConvexShape greenSector;
    greenSector.setPointCount(static_cast<std::size_t>(steps + 2));
    greenSector.setPoint(0, center);

    for(int i=0;i<=steps;i++){
        const float t = static_cast<float>(i)/static_cast<float>(steps);
        const float deg = zStart + (zEnd-zStart)*t;
        const float a = deg*PI/180.0f;
        greenSector.setPoint(static_cast<std::size_t>(i+1),
                             {center.x + std::cos(a)*(radius+10.0f),
                              center.y + std::sin(a)*(radius+10.0f)});
    }

    greenSector.setFillColor(sf::Color(30, 235, 85, 225));
    greenSector.setOutlineThickness(3.0f);
    greenSector.setOutlineColor(sf::Color(225, 255, 220));
    window.draw(greenSector);

    sf::CircleShape inner(radius - 78.0f);
    inner.setOrigin({radius - 78.0f, radius - 78.0f});
    inner.setPosition(center);
    inner.setFillColor(sf::Color(25, 28, 44));
    inner.setOutlineThickness(2.0f);
    inner.setOutlineColor(sf::Color(95, 100, 125));
    window.draw(inner);

    for(int deg=0; deg<360; deg+=10){
        const float a = static_cast<float>(deg)*PI/180.0f;
        const float innerTick = (deg%30==0) ? radius-18.0f : radius-10.0f;
        sf::Vector2f p1{center.x + std::cos(a)*innerTick,
                        center.y + std::sin(a)*innerTick};
        sf::Vector2f p2{center.x + std::cos(a)*(radius+8.0f),
                        center.y + std::sin(a)*(radius+8.0f)};
        drawLine(p1,p2,(deg%30==0) ? 2.5f : 1.2f,sf::Color(210,210,220,210));
    }

    for(float boundary : {zStart,zEnd}){
        const float a = boundary*PI/180.0f;
        drawLine(center,
                 {center.x + std::cos(a)*(radius+20.0f),
                  center.y + std::sin(a)*(radius+20.0f)},
                 5.0f,sf::Color(225,255,220));
    }

    const float angleDeg = mg->getArrowAngle();
    const float angle = angleDeg*PI/180.0f;
    const sf::Vector2f tip{center.x + std::cos(angle)*(radius+18.0f),
                           center.y + std::sin(angle)*(radius+18.0f)};

    drawLine(center,tip,8.0f,sf::Color(255,70,70));
    drawLine(center,tip,3.0f,sf::Color(255,210,210));

    sf::CircleShape arrowHead(13.0f,3);
    arrowHead.setOrigin({13.0f,13.0f});
    arrowHead.setPosition(tip);
    arrowHead.setRotation(sf::degrees(angleDeg+90.0f));
    arrowHead.setFillColor(sf::Color(255,85,85));
    arrowHead.setOutlineThickness(1.5f);
    arrowHead.setOutlineColor(sf::Color(255,230,230));
    window.draw(arrowHead);

    sf::CircleShape hub(18.0f);
    hub.setOrigin({18.0f,18.0f});
    hub.setPosition(center);
    hub.setFillColor(sf::Color(245,220,110));
    hub.setOutlineThickness(3.0f);
    hub.setOutlineColor(sf::Color(70,50,25));
    window.draw(hub);

    drawCenteredText("GREEN = CLIMB LADDER", 15,
                     makeRect(0.0f, 596.0f, windowWidth, 30.0f),
                     sf::Color(220,255,220));

    drawCenteredText("Time: " + std::to_string(static_cast<int>(std::ceil(mg->getTimeRemaining()))) + " s",
                     16, makeRect(0.0f, 635.0f, windowWidth, 35.0f),
                     colorTextLight);
}

void Frontend::drawSequenceMinigame(const SequenceMiniGame* mg) {
    sf::RectangleShape bg({ static_cast<float>(windowWidth),
                            static_cast<float>(windowHeight) });
    bg.setFillColor(sf::Color(24, 20, 34));
    window.draw(bg);

    sf::RectangleShape ribbon({ 800.0f, 60.0f });
    ribbon.setPosition({ 240.0f, 28.0f });
    ribbon.setFillColor(sf::Color(38, 25, 18, 230));
    ribbon.setOutlineThickness(3.0f);
    ribbon.setOutlineColor(colorAccentGold);
    window.draw(ribbon);

    drawCenteredText("SEQUENCE CHALLENGE", 24,
                     makeRect(240.0f, 28.0f, 800.0f, 60.0f),
                     colorAccentGold);
    drawCenteredText("Repeat the pattern using LEFT / RIGHT / SPACE",
                     12, makeRect(0.0f, 100.0f, windowWidth, 30.0f),
                     colorTextLight);

    const std::vector<int>& sequence = mg->getSequence();
    const int currentIndex = mg->getCurrentIndex();

    const float boxW = 120.0f;
    const float boxH = 80.0f;
    const float gap = 14.0f;
    const float totalW = sequence.size()*boxW + (sequence.size()-1)*gap;
    const float startX = (static_cast<float>(windowWidth)-totalW)/2.0f;
    const float y = 300.0f;

    for(int i=0;i<(int)sequence.size();i++){
        sf::RectangleShape box({boxW,boxH});
        box.setPosition({startX + i*(boxW+gap),y});

        if(i < currentIndex) box.setFillColor(sf::Color(70,160,80));
        else if(i == currentIndex) box.setFillColor(sf::Color(220,170,60));
        else box.setFillColor(sf::Color(80,70,95));

        box.setOutlineThickness(3.0f);
        box.setOutlineColor(sf::Color::White);
        window.draw(box);

        std::string label;
        if(sequence[i] == 0) label = "LEFT";
        else if(sequence[i] == 1) label = "RIGHT";
        else label = "SPACE";

        drawCenteredText(label, 12,
                         makeRect(startX + i*(boxW+gap),y,boxW,boxH),
                         colorTextLight);
    }

    drawCenteredText("Wrong key resets progress, not instant fail", 11,
                     makeRect(0.0f, 430.0f, windowWidth, 30.0f),
                     sf::Color(220,220,230));

    drawCenteredText("Time: " + std::to_string(static_cast<int>(std::ceil(mg->getTimeRemaining()))) + " s",
                     16, makeRect(0.0f, 620.0f, windowWidth, 35.0f),
                     colorTextLight);
}

void Frontend::drawGameOverOverlay() {
    if (!game) return;

    sf::RectangleShape shade({ static_cast<float>(windowWidth),
                               static_cast<float>(windowHeight) });
    shade.setFillColor(sf::Color(0, 0, 0, 190));
    window.draw(shade);

    sf::RectangleShape panel({ 620.0f, 320.0f });
    panel.setPosition({ 330.0f, 200.0f });
    panel.setFillColor(colorPanelBg);
    panel.setOutlineThickness(4.0f);
    panel.setOutlineColor(colorAccentGold);
    window.draw(panel);

    drawCenteredText("GAME OVER", 32,
                     makeRect(330.0f, 230.0f, 620.0f, 60.0f),
                     colorAccentGold);

    const int winner = game->getWinnerIndex();
    drawCenteredText("PLAYER " + std::to_string(winner + 1) + " WINS!", 22,
                     makeRect(330.0f, 310.0f, 620.0f, 40.0f),
                     colorTextLight);

    const int texIdx = textureIndexForPlayer(winner);
    if (texIdx >= 0 && characterLoaded[texIdx]) {
        sf::Sprite sp(characterTextures[texIdx]);
        const sf::Vector2u sz = characterTextures[texIdx].getSize();
        const float scale = 80.0f / static_cast<float>(std::max(sz.x, sz.y));
        sp.setScale({scale, scale});
        const sf::FloatRect b = sp.getLocalBounds();
        sp.setOrigin({ b.position.x + b.size.x / 2.0f,
                       b.position.y + b.size.y / 2.0f });
        sp.setPosition({ 640.0f, 380.0f });
        window.draw(sp);
    }

    drawButton({ makeRect(485.0f, 440.0f, 310.0f, 60.0f), "MAIN MENU" }, true);
}


sf::Vector2f Frontend::lerp(sf::Vector2f start, sf::Vector2f end, float t) const {
    return { start.x + (end.x - start.x) * t,
             start.y + (end.y - start.y) * t };
}

void Frontend::drawText(const std::string& text, unsigned int size,
                        sf::Vector2f position, sf::Color color) {
    if (!fontLoaded) return;
    sf::Text drawable(font, text, size);
    drawable.setFillColor(color);
    drawable.setPosition(position);
    window.draw(drawable);
}

void Frontend::drawCenteredText(const std::string& text, unsigned int size,
                                sf::FloatRect area, sf::Color color) {
    if (!fontLoaded) return;
    sf::Text drawable(font, text, size);
    drawable.setFillColor(color);
    const sf::FloatRect b = drawable.getLocalBounds();
    drawable.setPosition({
        area.position.x + (area.size.x - b.size.x) / 2.0f - b.position.x,
        area.position.y + (area.size.y - b.size.y) / 2.0f - b.position.y
    });
    window.draw(drawable);
}

bool Frontend::drawButton(const Button& button, bool highlighted) {
    sf::RectangleShape shape(button.rect.size);
    shape.setPosition(button.rect.position);
    shape.setFillColor(highlighted ? colorButtonHL : colorButtonBg);
    shape.setOutlineThickness(3.0f);
    shape.setOutlineColor(colorAccentGold);
    window.draw(shape);
    drawCenteredText(button.label, 20, button.rect,
                     highlighted ? colorTextDark : colorTextLight);
    return true;
}

void Frontend::drawLine(sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    const sf::Vector2f d = b - a;
    const float len   = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.0001f) return;
    sf::RectangleShape r({ len, thickness });
    r.setOrigin({ 0.0f, thickness / 2.0f });
    r.setPosition(a);
    r.setRotation(sf::degrees(std::atan2(d.y, d.x) * 180.0f / PI));
    r.setFillColor(color);
    window.draw(r);
}

void Frontend::drawTaperedLine(sf::Vector2f a, sf::Vector2f b,
                               float t0, float t1, sf::Color color) {
    const sf::Vector2f d = b - a;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.0001f) return;
    const sf::Vector2f n{ -d.y / len, d.x / len };
    sf::ConvexShape shape;
    shape.setPointCount(4);
    shape.setPoint(0, a + n * (t0 / 2.0f));
    shape.setPoint(1, b + n * (t1 / 2.0f));
    shape.setPoint(2, b - n * (t1 / 2.0f));
    shape.setPoint(3, a - n * (t0 / 2.0f));
    shape.setFillColor(color);
    window.draw(shape);
}

void Frontend::drawTextureToRect(const sf::Texture& tex, sf::FloatRect rect) {
    sf::Sprite s(tex);
    const sf::Vector2u sz = tex.getSize();
    if (sz.x == 0 || sz.y == 0) return;
    s.setScale({ rect.size.x / sz.x, rect.size.y / sz.y });
    s.setPosition(rect.position);
    window.draw(s);
}

int Frontend::getVisibleDiceFace() const {
    if (!game) return -1;
    if (diceAnimationActive) return animatedDiceFace;
    const int n = game->getLastDiceRoll();
    if (n >= 1 && n <= 6) return n - 1;
    return -1;
}

std::string Frontend::difficultyName() const {
    if (selectedDifficulty == 1) return "EASY";
    if (selectedDifficulty == 2) return "MEDIUM";
    if (selectedDifficulty == 3) return "HARD";
    return "?";
}

std::string Frontend::gameStateName() const {
    if (!game) return "-";
    switch (game->getState()) {
        case GameState::WaitingForRoll: return "WAITING";
        case GameState::DiceRolling:    return "ROLLING";
        case GameState::Walking:        return "WALKING";
        case GameState::InMinigame:     return "MINIGAME";
        case GameState::Sliding:        return "SLIDING";
        case GameState::GameOver:       return "GAME OVER";
    }
    return "?";
}

int Frontend::textureIndexForPlayer(int playerIndex) const {
    if (playerIndex < 0 || playerIndex >= (int)chosenCharacter.size()) return -1;
    return chosenCharacter[playerIndex];
}

sf::Color Frontend::playerColor(int playerIndex) const {
    const int idx = textureIndexForPlayer(playerIndex);
    switch (idx) {
        case 0: return sf::Color(220, 60, 60);
        case 1: return sf::Color(70, 130, 220);
        case 2: return sf::Color(80, 190, 80);
        case 3: return sf::Color(240, 220, 90);
        default: return sf::Color(180, 180, 180);
    }
}
