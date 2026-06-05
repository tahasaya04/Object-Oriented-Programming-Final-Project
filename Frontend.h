#pragma once


#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "GameManager.h"

class Frontend {
public:
    Frontend();
    void run();

private:
    
    enum class Screen {
        Start,            
        SelectPlayers,  
        SelectDifficulty, 
        SelectCharacters,  
        Playing          
    };

    struct Button {
        sf::FloatRect rect;
        std::string   label;
    };

    
    sf::RenderWindow window;
    sf::Font         font;
    bool             fontLoaded;
    std::string      assetBase;   
    std::string      audioBase;   

    Screen                       screen;
    std::unique_ptr<GameManager> game;
    int  selectedPlayerCount;
    int  selectedDifficulty;
    int  characterPickPlayer;
    std::vector<int>   chosenCharacter;
    std::array<bool,4> characterTaken;
    GameState previousGameState;

  
    bool musicMuted;        

    
    sf::Texture boardTexture;        bool boardLoaded;
    sf::Texture startupBgTexture;    bool startupBgLoaded;
    sf::Texture playLabelTexture;    bool playLabelLoaded;
    sf::Texture playersLabelTexture; bool playersLabelLoaded;
    sf::Texture diffLabelTexture;    bool diffLabelLoaded;
    sf::Texture charLabelTexture;    bool charLabelLoaded;
    std::array<sf::Texture,6> diceTextures;        std::array<bool,6> diceLoaded;
    std::array<sf::Texture,4> characterTextures;   std::array<bool,4> characterLoaded;
    sf::Texture mashBgTexture;       bool mashBgLoaded;
    sf::Texture wheelBgTexture;      bool wheelBgLoaded;

  
    sf::Music                    levelMusic;
    sf::SoundBuffer              clickBuffer;
    sf::SoundBuffer              walkBuffer;
    sf::SoundBuffer              winBuffer;
    sf::SoundBuffer              wheelBuffer;
    std::optional<sf::Sound>     clickSound;
    std::optional<sf::Sound>     walkSound;
    std::optional<sf::Sound>     winSound;
    std::optional<sf::Sound>     wheelSound;

   
    bool  diceAnimationActive;
    float diceTimer;
    int   animatedDiceFace;
    bool  timingSpaceWasDown;

    bool  walkingActive;
    int   walkTileFrom;
    int   walkTileTo;
    int   walkDirection;
    float walkSegmentTimer;
    sf::Vector2f movingTokenPosition;

    bool  slidingActive;
    float slideTimer;
    sf::Vector2f slideStartPosition;
    sf::Vector2f slideEndPosition;

    bool  minigameIntroActive;
    float minigameIntroTimer;

    bool  winSoundPlayed;

   
    static constexpr unsigned int windowWidth   = 1280;
    static constexpr unsigned int windowHeight  = 720;

    static constexpr float boardDisplayX = 10.0f;
    static constexpr float boardDisplayY = 30.0f;
    static constexpr float boardDisplayW = 860.0f;
    static constexpr float boardDisplayH = 484.0f;

    

    static constexpr float walkSecondsPerTile  = 0.12f;
    static constexpr float slideSeconds        = 0.25f;
    static constexpr float diceSeconds         = 0.35f;
    static constexpr float minigameIntroSeconds = 0.75f;

    
    void resolveAssetBase();      
    void loadAssets();
    void loadSounds();

    bool tryLoadTexture(sf::Texture& tex, const std::string& relativePath);

    void toggleMusicMute();
    bool isMuteButtonClick(sf::Vector2f mousePosition) const;
    void drawMuteButton();
    sf::FloatRect muteButtonRect() const;

    void handleEvents();
    void handleMouseClick(sf::Vector2f mousePosition);
    void handleKeyPress  (sf::Keyboard::Key key);
    void update          (float deltaTime);
    void draw();

    void startGame();
    void restartToMenu();

   
    void updateDiceAnimation(float deltaTime);
    void beginWalkingIfNeeded();
    void updateWalking      (float deltaTime);
    void beginMinigameIntroIfNeeded();
    void updateMinigame     (float deltaTime);
    void beginSlidingIfNeeded();
    void updateSliding      (float deltaTime);

    void drawStartScreen();
    void drawPlayerSelectScreen();
    void drawDifficultyScreen();
    void drawCharacterScreen();
    void drawGameScreen();

    void drawBoard();
    void drawLadders();
    void drawSnakes();
    void drawTokens();
    void drawSidePanel();
    void drawMinigameOverlay();
    void drawMashMinigame  (const MashMiniGame*   miniGame);
    void drawDodgeMinigame (const DodgeMiniGame*  miniGame);
    void drawTimingMinigame(const TimingminiGame* miniGame);
    void drawSequenceMinigame(const SequenceMiniGame* miniGame);
    void drawGameOverOverlay();

   
    void drawProceduralSnake(sf::Vector2f head, sf::Vector2f tail, int colorSeed);

    sf::Vector2f getTileCenter(int tile) const;
    sf::Vector2f lerp(sf::Vector2f start, sf::Vector2f end, float t) const;
    void  drawText        (const std::string& text, unsigned int size, sf::Vector2f position, sf::Color color = sf::Color::White);
    void  drawCenteredText(const std::string& text, unsigned int size, sf::FloatRect area,    sf::Color color = sf::Color::White);
    bool  drawButton      (const Button& button, bool highlighted = false);
    void  drawLine        (sf::Vector2f start, sf::Vector2f end, float thickness, sf::Color color);
    void  drawTaperedLine (sf::Vector2f start, sf::Vector2f end, float t0, float t1, sf::Color color);
    void  drawTextureToRect(const sf::Texture& tex, sf::FloatRect rect);

    int         getVisibleDiceFace() const;
    std::string difficultyName()    const;
    std::string gameStateName()     const;
    int         textureIndexForPlayer(int playerIndex) const;
    sf::Color   playerColor(int playerIndex)      const;
};
