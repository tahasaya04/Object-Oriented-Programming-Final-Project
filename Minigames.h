#pragma once
#include <vector>
#include <cstdlib>

class Minigames {
protected:
    int difficultylevel;
    bool complete;
    bool playerWon;

public:
    Minigames(int diff);
    virtual ~Minigames() = default;
    virtual void update(float deltaTime) = 0;

    bool isComplete() const;
    bool didwin() const;
};


class MashMiniGame : public Minigames {
private:
    int targetpresses;
    int currentpresses;
    float Timeremaining;
public:
    MashMiniGame(int diff);
    void pressSpaceBar();
    int getRemainingPresses() const;
    int getTargetPresses() const;
    int getCurrentPresses() const;
    float getRemainingTime() const;
    void update(float deltaTime) override;
};

struct fallingsnakes {
    int column;
    float ypos;
};

class DodgeMiniGame : public Minigames {
private:
    float timeRemaining;
    int playerColumn;
    std::vector<fallingsnakes> snakes;
    float fallSpeed;
    float spawnTimer;
    float spawnRate;

public:
    DodgeMiniGame(int diff);
    void update(float deltaTime) override;
    void moveLeft();
    void moveRight();

    int getPlayerColumn() const;
    const std::vector<fallingsnakes>& getsnakes() const;
    float getTimeRemaining() const;
};

class TimingminiGame : public Minigames {
private:
    float arrowAngle;
    float speed;
    float greenZoneStart;
    float greenZoneEnd;
    float timeRemaining;

public:
    TimingminiGame(int diff);
    void update(float deltaTime) override;
    void pressSpceBar();

    float getArrowAngle() const;
    float getZoneStart() const;
    float getZoneEnd() const;
    float getTimeRemaining() const;
};

// 0 = left, 1 = right, 2 = space
class SequenceMiniGame : public Minigames {
private:
    std::vector<int> sequence;
    int currentIndex;
    float timeRemaining;

    void handleInput(int input);

public:
    SequenceMiniGame(int diff);
    void update(float deltaTime) override;

    void pressLeft();
    void pressRight();
    void pressSpace();

    const std::vector<int>& getSequence() const;
    int getCurrentIndex() const;
    float getTimeRemaining() const;
};
