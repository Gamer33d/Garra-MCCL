#ifndef SCREENS_MANAGER_H
#define SCREENS_MANAGER_H
#include "../DisplayOled.h"
#include "./MenuScreen/MenuScreen.h"
#include "ScreensAvailables.h"



void changeScreen(int screen, DisplayOled* d){
  switch (screen){
    case MENU_SCREEN:
      d->setScreen(createMenuScreen());
    break;


  }
}

#endif