#include "GameManager.h"
#include <cstdlib>

GameManager::GameManager(int numPlayers, int diff)
    : board(diff),
      difficultyLevel(diff),
      currentPlayerIndex(0),
      state(GameState::WaitingForRoll),
      lastDiceRoll(0),
      animFromTile(1),
      animToTile(1),
      winnerIndex(-1),
      actminigame(nullptr),
      playingforLadder(false)
{
    for (int i = 1; i <= numPlayers; i++) {
        player.push_back(Players(i));
    }
}



void GameManager::requestDiceRoll() {
    if (state != GameState::WaitingForRoll) return;

    lastDiceRoll = (rand() % 6) + 1;
    const Players& p = player[currentPlayerIndex];
    animFromTile = p.getpositions();

    int target = animFromTile + lastDiceRoll;
    animToTile = (target > 100) ? animFromTile : target;

    state = GameState::DiceRolling;
}

void GameManager::onDiceAnimationComplete() {
    if (state != GameState::DiceRolling) return;

    if (animFromTile == animToTile) {
        advanceTurn();
        return;
    }
    state = GameState::Walking;
}

void GameManager::onWalkingComplete() {
    if (state != GameState::Walking) return;

    Players& p = player[currentPlayerIndex];
    p.setPosition(animToTile);  

    resolveTileLanding();
}

void GameManager::resolveTileLanding() {
    Players& p = player[currentPlayerIndex];
    int tile = p.getpositions();

    if (tile == 100) {
        winnerIndex = currentPlayerIndex;
        state = GameState::GameOver;
        return;
    }

    if (board.hasLadder(tile)) {
        playingforLadder = true;

        int choice = rand() % 2;
        if (choice == 0) actminigame = std::make_unique<TimingminiGame>(difficultyLevel);
        else             actminigame = std::make_unique<SequenceMiniGame>(difficultyLevel);

        state = GameState::InMinigame;
    }
    else if (board.hasSnake(tile)) {
        playingforLadder = false;

      
        int choice = rand() % 2;
        if (choice == 0) actminigame = std::make_unique<DodgeMiniGame>(difficultyLevel);
        else             actminigame = std::make_unique<MashMiniGame>(difficultyLevel);

        state = GameState::InMinigame;
    }
    else {
        advanceTurn();
    }
}

void GameManager::onMinigameComplete() {
    if (state != GameState::InMinigame)        return;
    if (actminigame == nullptr)                return;
    if (!actminigame->isComplete())            return;  

    const Players& p = player[currentPlayerIndex];
    int tile = p.getpositions();
    bool needsSlide = false;
    int  slideDest  = tile;

    if (playingforLadder) {
        if (actminigame->didwin()) {
            slideDest  = board.getLadderEnd(tile);
            needsSlide = true;
        }
    }
    else {
        if (!actminigame->didwin()) {
            slideDest  = board.getSnakeEnd(tile);
            needsSlide = true;
        }
    }

    actminigame = nullptr;  

    if (needsSlide) {
        animFromTile = tile;
        animToTile   = slideDest;
        state        = GameState::Sliding;
    } else {
        advanceTurn();
    }
}

void GameManager::onSlideComplete() {
    if (state != GameState::Sliding) return;

    Players& p = player[currentPlayerIndex];
    p.setPosition(animToTile);

    if (animToTile == 100) {
        winnerIndex = currentPlayerIndex;
        state = GameState::GameOver;
        return;
    }
    advanceTurn();
}

void GameManager::advanceTurn() {
    currentPlayerIndex++;
    if (currentPlayerIndex >= (int)player.size()) currentPlayerIndex = 0;
    state = GameState::WaitingForRoll;
}


void GameManager::updateMinigame(float deltaTime) {
    if (state == GameState::InMinigame && actminigame != nullptr) {
        actminigame->update(deltaTime);
    }
}

void GameManager::minigamePressSpace() {
    if (state != GameState::InMinigame || actminigame == nullptr) return;

    if (auto* timing = dynamic_cast<TimingminiGame*>(actminigame.get())) {
        timing->pressSpceBar();
    }
    else if (auto* sequence = dynamic_cast<SequenceMiniGame*>(actminigame.get())) {
        sequence->pressSpace();
    }
    else if (auto* mash = dynamic_cast<MashMiniGame*>(actminigame.get())) {
        mash->pressSpaceBar();
    }
}

void GameManager::minigameMoveLeft() {
    if (state != GameState::InMinigame || actminigame == nullptr) return;

    if (auto* dodge = dynamic_cast<DodgeMiniGame*>(actminigame.get())) {
        dodge->moveLeft();
    }
    else if (auto* sequence = dynamic_cast<SequenceMiniGame*>(actminigame.get())) {
        sequence->pressLeft();
    }
}

void GameManager::minigameMoveRight() {
    if (state != GameState::InMinigame || actminigame == nullptr) return;

    if (auto* dodge = dynamic_cast<DodgeMiniGame*>(actminigame.get())) {
        dodge->moveRight();
    }
    else if (auto* sequence = dynamic_cast<SequenceMiniGame*>(actminigame.get())) {
        sequence->pressRight();
    }
}



GameState        GameManager::getState()              const { return state; }
int              GameManager::getCurrentPlayerIndex() const { return currentPlayerIndex; }
int              GameManager::getNumPlayers()         const { return (int)player.size(); }
int              GameManager::getLastDiceRoll()       const { return lastDiceRoll; }
int              GameManager::getAnimFromTile()       const { return animFromTile; }
int              GameManager::getAnimToTile()         const { return animToTile; }
int              GameManager::getWinnerIndex()        const { return winnerIndex; }
const Players&   GameManager::getPlayer(int index)    const { return player[index]; }
const Board&     GameManager::getBoard()              const { return board; }
const Minigames* GameManager::getActiveMinigame()     const { return actminigame.get(); }
bool             GameManager::isPlayingForLadder()    const { return playingforLadder; }