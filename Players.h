#pragma once
#include <string>


class Players{
    int playersID;
    int currentposition;
    std:: string color;
    public:
    Players(int ID);
     int getpositions()const;
     void move_forward(int steps) ; 
     void setPosition(int pos) ;
     int getID() const ;




};