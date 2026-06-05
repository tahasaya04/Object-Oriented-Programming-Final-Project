#include "Minigames.h"
#include <algorithm>

Minigames::Minigames(int diff)
    : difficultylevel(diff), complete(false), playerWon(false) {}

bool Minigames::isComplete() const { return complete; }
bool Minigames::didwin() const { return playerWon; }


MashMiniGame::MashMiniGame(int diff):Minigames(diff){
    currentpresses = 0;

    if(difficultylevel == 1){
        targetpresses = 125;
        Timeremaining = 30.0f;
    }
    else if(difficultylevel == 2){
        targetpresses = 150;
        Timeremaining = 25.0f;
    }
    else{
        targetpresses = 175;
        Timeremaining = 20.0f;
    }
}

void MashMiniGame::pressSpaceBar(){
    if(complete) return;

    currentpresses++;
    if(currentpresses >= targetpresses){
        complete = true;
        playerWon = true;
    }
}

void MashMiniGame::update(float deltaTime){
    if(complete) return;

    Timeremaining -= deltaTime;
    if(Timeremaining <= 0.0f){
        Timeremaining = 0.0f;
        complete = true;
        playerWon = false;
    }
}

int MashMiniGame::getRemainingPresses() const {
    return std::max(0,targetpresses-currentpresses);
}

int MashMiniGame::getTargetPresses() const {
    return targetpresses;
}

int MashMiniGame::getCurrentPresses() const {
    return currentpresses;
}

float MashMiniGame::getRemainingTime() const {
    return Timeremaining;
}

DodgeMiniGame::DodgeMiniGame(int diff):Minigames(diff){
    playerColumn = 2;
    spawnTimer = 0.0f;

    if(difficultylevel == 1){
        timeRemaining = 10.0f;
        fallSpeed = 95.0f;
        spawnRate = 0.72f;
    }
    else if(difficultylevel == 2){
        timeRemaining = 12.0f;
        fallSpeed = 155.0f;
        spawnRate = 0.42f;
    }
    else{
        timeRemaining = 14.0f;
        fallSpeed = 220.0f;
        spawnRate = 0.30f;
    }
}

void DodgeMiniGame::moveLeft(){
    if(!complete && playerColumn > 0) playerColumn--;
}

void DodgeMiniGame::moveRight(){
    if(!complete && playerColumn < 4) playerColumn++;
}

void DodgeMiniGame::update(float deltaTime){
    if(complete) return;

    timeRemaining -= deltaTime;
    if(timeRemaining <= 0.0f){
        timeRemaining = 0.0f;
        complete = true;
        playerWon = true;
        return;
    }

    spawnTimer += deltaTime;
    while(spawnTimer >= spawnRate){
        spawnTimer -= spawnRate;

        if(snakes.size() < 22){
            fallingsnakes newSnake;
            newSnake.column = std::rand()%5;
            newSnake.ypos = -8.0f;
            snakes.push_back(newSnake);
        }
    }

    for(int i=(int)snakes.size()-1;i>=0;i--){
        snakes[i].ypos += fallSpeed*deltaTime;

        if(snakes[i].ypos >= 88.0f && snakes[i].column == playerColumn){
            complete = true;
            playerWon = false;
            return;
        }

        if(snakes[i].ypos >= 108.0f){
            snakes.erase(snakes.begin()+i);
        }
    }
}

int DodgeMiniGame::getPlayerColumn() const { return playerColumn; }
const std::vector<fallingsnakes>& DodgeMiniGame::getsnakes() const { return snakes; }
float DodgeMiniGame::getTimeRemaining() const { return timeRemaining; }

TimingminiGame::TimingminiGame(int diff):Minigames(diff){
    arrowAngle = 0.0f;

 
    if(difficultylevel == 1){
        speed = 360.0f;
        greenZoneStart = 20.0f;
        greenZoneEnd = 200.0f;
        timeRemaining = 8.0f;
    }
    else if(difficultylevel == 2){
        speed = 500.0f;
        greenZoneStart = 30.0f;
        greenZoneEnd = 185.0f;
        timeRemaining = 7.0f;
    }
    else{
        speed = 640.0f;
        greenZoneStart = 40.0f;
        greenZoneEnd = 170.0f;
        timeRemaining = 6.0f;
    }
}

void TimingminiGame::update(float deltaTime){
    if(complete) return;

    arrowAngle += speed*deltaTime;
    while(arrowAngle >= 360.0f) arrowAngle -= 360.0f;

    timeRemaining -= deltaTime;
    if(timeRemaining <= 0.0f){
        timeRemaining = 0.0f;
        complete = true;
        playerWon = false;
    }
}

void TimingminiGame::pressSpceBar(){
    if(complete) return;

    complete = true;

    float angle = arrowAngle;
    while(angle < 0.0f) angle += 360.0f;
    while(angle >= 360.0f) angle -= 360.0f;

  
    float tolerance = 20.0f;
    if(difficultylevel == 2) tolerance = 18.0f;
    else if(difficultylevel == 3) tolerance = 16.0f;

    float start = greenZoneStart - tolerance;
    float end = greenZoneEnd + tolerance;
    if(start < 0.0f) start = 0.0f;
    if(end > 360.0f) end = 360.0f;

    playerWon = (angle >= start && angle <= end);
}

float TimingminiGame::getArrowAngle() const { return arrowAngle; }
float TimingminiGame::getZoneStart() const { return greenZoneStart; }
float TimingminiGame::getZoneEnd() const { return greenZoneEnd; }
float TimingminiGame::getTimeRemaining() const { return timeRemaining; }


SequenceMiniGame::SequenceMiniGame(int diff):Minigames(diff){
    currentIndex = 0;

    int length = 4;
    timeRemaining = 10.0f;

    if(difficultylevel == 2){
        length = 6;
        timeRemaining = 8.0f;
    }
    else if(difficultylevel == 3){
        length = 8;
        timeRemaining = 6.0f;
    }

    for(int i=0;i<length;i++){
        sequence.push_back(std::rand()%3);
    }
}

void SequenceMiniGame::update(float deltaTime){
    if(complete) return;

    timeRemaining -= deltaTime;
    if(timeRemaining <= 0.0f){
        timeRemaining = 0.0f;
        complete = true;
        playerWon = false;
    }
}

void SequenceMiniGame::handleInput(int input){
    if(complete) return;

    if(input == sequence[currentIndex]){
        currentIndex++;
        if(currentIndex >= (int)sequence.size()){
            complete = true;
            playerWon = true;
        }
    }
    else{
        currentIndex = 0;
    }
}

void SequenceMiniGame::pressLeft(){ handleInput(0); }
void SequenceMiniGame::pressRight(){ handleInput(1); }
void SequenceMiniGame::pressSpace(){ handleInput(2); }

const std::vector<int>& SequenceMiniGame::getSequence() const { return sequence; }
int SequenceMiniGame::getCurrentIndex() const { return currentIndex; }
float SequenceMiniGame::getTimeRemaining() const { return timeRemaining; }
