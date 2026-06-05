#pragma once
#include <map>

class Board{
private:
    std::map<int,int> ladders;
    std::map<int,int> snakes;
    int difficultylevel;
    void generateBoard();

public:
    Board(int difficulty);

    bool hasLadder(int tile) const;
    bool hasSnake(int tile) const;

    int getLadderEnd(int tile) const;
    int getSnakeEnd(int tile) const;

    const std::map<int,int>& getLadders() const;
    const std::map<int,int>& getSnakes() const;
};
