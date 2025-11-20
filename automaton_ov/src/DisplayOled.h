#ifndef DISPLAY_OLED_H
#define DISPLAY_OLED_H

class DisplayOled;

struct Screen {
    void (*render)();
    void (*handleBtn)(int command, DisplayOled* d);
};

class DisplayOled {
    private:
        Screen screen;
    
    public:
        void setScreen(Screen newScreen);
        void render();
        void handleInteraction(int command);
};



#endif