#include "./DisplayOled.h"
#include <Arduino.h>

void DisplayOled::setScreen(Screen newScreen){
    this->screen = newScreen;
}

void DisplayOled::render(){
    if(this->screen.render != nullptr){
        this->screen.render();
    }
}

void DisplayOled::handleInteraction(int command){
    if(this->screen.handleBtn != nullptr){
        this->screen.handleBtn(command, this);
    }
}