#include "./MenuScreen.h" 
#include <Arduino.h>
#include "../../DisplayOled.h"
#include "../../icons/menu_icons.h"
#include "../ScreensAvailables.h"  
#include "../../configs/availablesCommands.h"
#include "../../configs/oledConfigs.h"
#include "../../configs/timeConstants.h"
#include "../../configs/machineStates.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>


//Extern Dependecies
extern Adafruit_SH1106G display; 
void changeScreen(int screen, DisplayOled* d); 
int getAutomatonState();
int getButtonPressedTime();

void updateAlternateLabel();
void drawLoadingCircle(int cx, int cy, int radius, int angleEnd);
void sortOptionsByTime();
int findCurrentOption();
int findNextOption();



namespace {
    constexpr int OPTIONS_LENGHT = 3;

    int btnPressedTime = 0;
    int alternateOptionIndex = 0;
    bool isChoosingOption = false;

    void nothing(){};

    typedef struct {
        const char* label; 
        int   time;
        void (*callback)(DisplayOled* d);
        int iconIndex;

    } Option;

    const char label_register_step[] PROGMEM = "Add. Passo";
    const char label_gravation_mode[] PROGMEM = "Md. Gravac.";
    const char label_automaton_mode[] PROGMEM = "Md. Auto.";
    const char label_manual_mode[] PROGMEM = "Md. Manual";
    const char* label_alternate_m_a_mode;


    
    Option options[OPTIONS_LENGHT] = {
        {label_register_step,      REGISTER_STEP_TIME,      nothing,  0 },
        {label_gravation_mode,     RECORD_MODE_TIME,        nothing,  1 },
        {nullptr,                  CHANGE_MANUAL_MODE_TIME, nothing, -1 },
    };

    Option* optionsSorted[OPTIONS_LENGHT] = {0};

    const unsigned char* const optionsIcons[4] PROGMEM = {
        addIcon,
        arrowUp,
        autoIcon,
        manualIcon
    };




    void menuScreenRender() {
        btnPressedTime = getButtonPressedTime();
        updateAlternateLabel();
        display.clearDisplay();
        display.setTextColor(SH110X_WHITE);
        display.setTextSize(1);

        display.setCursor(10, 0);
        display.print(F("Modo: "));
        switch (getAutomatonState()){
            case AUTOMATON_MANUAL:
                display.print(F("Manual"));
                break;
            case AUTOMATON_RECORDING_STEPS:
                display.print(F("Gravac."));
                break;
            case AUTOMATON_EXECUTING_STEPS:
                display.print(F("Auto."));
                break;
            default:
                break;
        }

        display.drawLine(0, 10, SCREEN_WIDTH, 10, SH110X_WHITE);

        int currentOptionIdx = findCurrentOption();
        int nextOptionIdx = findNextOption();

        int yPos =  38 / 2; 

        // Opt 1
        if(currentOptionIdx != -1){
            if(optionsSorted[currentOptionIdx]->label == label_register_step && getAutomatonState() != AUTOMATON_RECORDING_STEPS){
                yPos =  38 / 2 - 20; 
                
            }else{
                display.drawRect(0, 15, SCREEN_WIDTH - 10, 17, SH110X_WHITE);
                if(isChoosingOption){
                    display.drawBitmap((SCREEN_WIDTH - 25), yPos, checkMark, 8, 8, SH110X_WHITE);
                }
                
                const unsigned char* icon = (const unsigned char*)pgm_read_ptr(&optionsIcons[optionsSorted[currentOptionIdx]->iconIndex]);
                display.drawBitmap(5, yPos, icon, 8, 8, SH110X_WHITE);
                display.setCursor(15, yPos);
                display.print((const __FlashStringHelper*) optionsSorted[currentOptionIdx]->label);
            }
        }
        
        // Opt 2
        if(nextOptionIdx != -1){
            int totalTime = optionsSorted[nextOptionIdx]->time;
            int newAngle = 0;
            
            if(btnPressedTime > totalTime){
                newAngle = 360;
            }else {
                newAngle = map(btnPressedTime, 0, totalTime, 0, 360);
            }


            if(isChoosingOption){
                Serial.print(totalTime);
                Serial.print(" ");
                Serial.print(btnPressedTime);
                Serial.print(" ");
                Serial.println(newAngle);
            }

            const unsigned char* icon2 = (const unsigned char*)pgm_read_ptr(&optionsIcons[optionsSorted[nextOptionIdx]->iconIndex]);
            display.drawBitmap(5, yPos + 20, icon2, 8, 8, SH110X_WHITE);
            drawLoadingCircle(SCREEN_WIDTH - 20, yPos + 24, 5, newAngle);

            display.setCursor(15, yPos + 20);
            display.print((const __FlashStringHelper*) optionsSorted[nextOptionIdx]->label);


        }
       

        
        display.display();
    }


    void menuScreenHandleBtn(int command, DisplayOled* d) {
        if(command == BUTTON_PRESSED){
            isChoosingOption = true;
        }

        if(command == BUTTON_RELEASED){
            isChoosingOption = false;
        }
    }

} 


void sortOptionsByTime() {
    for (int i = 0; i < OPTIONS_LENGHT; i++) {
        optionsSorted[i] = &options[i];

    }

    for (int i = 0; i < OPTIONS_LENGHT - 1; i++) {
        for (int j = 0; j < OPTIONS_LENGHT - i - 1; j++) {
            if (optionsSorted[j]->time > optionsSorted[j + 1]->time) {
                Option* temp = optionsSorted[j];
                optionsSorted[j] = optionsSorted[j + 1];
                optionsSorted[j + 1] = temp;
            }
        }
    }
}

void updateAlternateLabel() {
    if (getAutomatonState() == AUTOMATON_EXECUTING_STEPS) {
        options[alternateOptionIndex].label = label_manual_mode;
        options[alternateOptionIndex].iconIndex = 2;
    } 
    else if (getAutomatonState() == AUTOMATON_MANUAL) {
        options[alternateOptionIndex].label = label_automaton_mode;
        options[alternateOptionIndex].iconIndex = 3;
    }
}



int findCurrentOption() {
    for (int i = OPTIONS_LENGHT - 1; i >= 0; i--) {
        if (btnPressedTime >= optionsSorted[i]->time) {
            return i;
        }
    }
    return 0;
}

int findNextOption() {
    if(getAutomatonState() == AUTOMATON_RECORDING_STEPS){
        return -1;
    }

    for (int i = 0; i < OPTIONS_LENGHT; i++) {
        if (optionsSorted[i]->time > btnPressedTime) {
            return i;
        }
    }

    return -1; 

}


void drawLoadingCircle(int cx, int cy, int radius, int angleEnd) {
  display.fillCircle(cx, cy, radius + 2, SH110X_BLACK);

  for (int a = 270; a < angleEnd + 270; a++) {
    float rad = a * 0.0174533;
    int x = cx + cos(rad) * radius;
    int y = cy + sin(rad) * radius;

    display.drawPixel(x, y, SH110X_WHITE);
  }


}



Screen createMenuScreen() {
    sortOptionsByTime();
    for (int i = 0; i < OPTIONS_LENGHT; i++) {
        if (options[i].time == CHANGE_MANUAL_MODE_TIME) {
            alternateOptionIndex = i;
        }
    }

    Screen MenuScreen;
    MenuScreen.handleBtn = &menuScreenHandleBtn;
    MenuScreen.render = &menuScreenRender;
    return MenuScreen;
}