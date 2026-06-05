#include "Players.h"

Players::Players(int i){
    playersID = i;
    currentposition = 1;
}

int Players::getID() const{
    return playersID;
}

int Players::getpositions()const{
    return currentposition;

}

void Players::move_forward(int steps){
    setPosition(currentposition+steps);
}

void Players::setPosition(int pos){
    if (pos > 100) {
        return; 
    }
    if (pos < 1) {
        currentposition = 1;
        return;
    }
    currentposition = pos;
}