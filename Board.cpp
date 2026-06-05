#include "Board.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>

namespace {
    int rowOfTile(int tile) {
        return (tile - 1) / 10;
    }

    bool sameRow(int a,int b) {
        return rowOfTile(a) == rowOfTile(b);
    }

    bool isUsed(int tile,const std::map<int,int>& ladders,const std::map<int,int>& snakes) {
        for(const auto& pair:ladders) {
            if(pair.first == tile || pair.second == tile) return true;
        }
        for(const auto& pair:snakes) {
            if(pair.first == tile || pair.second == tile) return true;
        }
        return false;
    }
}

Board::Board(int diff){
    difficultylevel = diff;
    generateBoard();
}

void Board::generateBoard(){
    ladders.clear();
    snakes.clear();

    int targetLadders = 0;
    int targetSnakes = 0;

    if(difficultylevel == 1){
        targetLadders = 5;
        targetSnakes = 3;
    }
    else if(difficultylevel == 2){
        targetLadders = 4;
        targetSnakes = 4;
    }
    else{
        targetLadders = 3;
        targetSnakes = 5;
    }

    int attempts = 0;
    while((int)ladders.size() < targetLadders && attempts < 20000){
        attempts++;

        int start = (std::rand()%88)+2;      
        int jump = (std::rand()%34)+11;   
        int end = start+jump;

        if(end >= 100) continue;      
        if(end <= start) continue;
        if(sameRow(start,end)) continue;   
        if(isUsed(start,ladders,snakes)) continue;
        if(isUsed(end,ladders,snakes)) continue;

        bool ok = true;
        for(const auto& existing:ladders){
            if(std::abs(existing.first-start) < 3) ok = false;
            if(std::abs(existing.second-end) < 3) ok = false;
        }
        if(!ok) continue;

        ladders[start] = end;
    }

    attempts = 0;
    while((int)snakes.size() < targetSnakes && attempts < 30000){
        attempts++;

        int head = (std::rand()%88)+12;     
        int maxDrop = (difficultylevel == 3) ? 30 : 45;
        int minTail = std::max(1,head-maxDrop);
        int tailRange = head-minTail;
        if(tailRange <= 0) continue;
        int tail = minTail + (std::rand()%tailRange);

        if(head >= 100) continue;          
        if(tail >= head) continue;
        if(sameRow(head,tail)) continue;   
        if(isUsed(head,ladders,snakes)) continue;
        if(isUsed(tail,ladders,snakes)) continue;

        bool ok = true;
        for(const auto& existing:snakes){
            if(std::abs(existing.first-head) < 3) ok = false;
            if(std::abs(existing.second-tail) < 3) ok = false;
        }
        if(!ok) continue;

        snakes[head] = tail;
    }
}

bool Board::hasLadder(int tile) const {
    return ladders.count(tile) > 0;
}

bool Board::hasSnake(int tile) const {
    return snakes.count(tile) > 0;
}

int Board::getLadderEnd(int tile) const {
    return ladders.at(tile);
}

int Board::getSnakeEnd(int tile) const {
    return snakes.at(tile);
}

const std::map<int,int>& Board::getLadders() const {
    return ladders;
}

const std::map<int,int>& Board::getSnakes() const {
    return snakes;
}
