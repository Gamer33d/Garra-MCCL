#ifndef MENU_ICONS_H
#define MENU_ICONS_H
#include <avr/pgmspace.h>

static const unsigned char PROGMEM autoIcon[] =
{ 
    0x00, 
    0x3c, 
    0x18, 
    0x18, 
    0x3c, 
    0x66, 
    0x7e, 
    0x00
};


static const unsigned char PROGMEM manualIcon[] =
{ 
    0x00, 
    0x24, 
    0x18, 
    0x7e, 
    0x7e, 
    0x7e, 
    0x18, 
    0x00
};

static const unsigned char PROGMEM exitIcon[] =
{ 
    0x00, 
    0x00, 
    0x08, 
    0x38, 
    0x38, 
    0x08, 
    0x00, 
    0x00
};

static const unsigned char PROGMEM addIcon[] =
{ 
    0x00, 
    0x18, 
    0x18, 
    0x66, 
    0x66, 
    0x18, 
    0x18, 
    0x00
};


static const unsigned char PROGMEM arrowUp[] = {
    0x00, 
    0x18, 
    0x3c, 
    0x66, 
    0x42, 
    0x00, 
    0x00, 
    0x00
};

static const unsigned char PROGMEM arrowDown[] = {
    0x00, 
    0x00, 
    0x00, 
    0x42, 
    0x66, 
    0x3c, 
    0x18, 
    0x00
};


static const unsigned char PROGMEM checkMark[] = {
    0x00, 
    0x02, 
    0x07, 
    0x4e, 
    0xfc, 
    0x78, 
    0x30, 
    0x00
};

#endif
