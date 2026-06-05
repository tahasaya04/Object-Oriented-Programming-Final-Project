#pragma once
#include <vector>
#include <memory>
#include "Players.h"
#include "Board.h"
#include "Minigames.h"

enum class GameState {
    WaitingForRoll,   
    DiceRolling,      
    Walking,         
    InMinigame,       
    Sliding,         
    GameOver         
};

class GameManager {
private:
    std::vector<Players> player;
    Board board;
    int difficultyLevel;
    int currentPlayerIndex;

    GameState state;
    int lastDiceRoll;       
    int animFromTile;      
    int animToTile;         
    int winnerIndex;       

    std::unique_ptr<Minigames> actminigame;
    bool playingforLadder;

    // internal helpers
    void resolveTileLanding();
    void advanceTurn();

public:
    GameManager(int numPlayers, int difficulty);

    void requestDiceRoll();          
    void onDiceAnimationComplete();  
    void onWalkingComplete();        
    void onMinigameComplete();       
    void onSlideComplete();       

    void updateMinigame(float deltaTime);

    void minigamePressSpace();   
    void minigameMoveLeft();    
    void minigameMoveRight();    

    GameState         getState()              const;
    int               getCurrentPlayerIndex() const;
    int               getNumPlayers()         const;
    int               getLastDiceRoll()       const;
    int               getAnimFromTile()       const;  
    int               getAnimToTile()         const;
    int               getWinnerIndex()        const;
    const Players&    getPlayer(int index)    const;
    const Board&      getBoard()              const;
    const Minigames*  getActiveMinigame()     const;  
    bool              isPlayingForLadder()    const;
};