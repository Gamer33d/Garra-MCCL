#include <Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "./src/DisplayOled.h"
#include "./src/configs/oledConfigs.h"
#include "./src/configs/availablesCommands.h"
#include "./src/configs/machineStates.h"
#include "./src/configs/timeConstants.h"
#include "./src/screens/ScreensManager.h"


//Definições de Pinos
#define RegisterStepsBtn 2
#define INDICATOR_LED_PIN 12
int servosPins[4] = { 11, 10, 9, 5 };
int potPins[4] = { A0, A1, A3, A2 };


//Configuarações
#define POTENTIOMETER_SAMPLES 2
#define INTERVAL_BETWEEN_SAMPLES 10
#define NUMBER_OF_STEPS 4

const int maxAngles[4] = {180, 230, 230, 85};
const int minAngles[4] = {0, 0, 0, 15};

//States
int potentiometer_state = POTENCIOMETRO_ESPERANDO;
int automaton_state = AUTOMATON_INICIO;
int indicator_led_state = INDICATOR_LED_INITIAL_STATE;
int displayState = DISPLAY_INITIAL_STATE;


// Objects Instaces
Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DisplayOled displayOled;


// Timers & Flags
bool isReadyForNextStep = false;
bool isSetPointHasReached = false;
int potentiometer_timer = 0;

bool isButtonStateChanged = true;;
bool isButtonPressed = false;
bool isButtonReleased = false;
int timer_bounce = 0;
int button_pressed_time = 0;

int servo_move_timer = 0;
int interval_between_steps_time = 0;
int interval_between_samples_pot = 0;
int indicator_led_blink_timer = 0;

int update_screen_timer = 0;
int timer = 0;

//Values
int potValues[4] = {0, 0, 0, 0};
int potSamples[4];
int currentSample = 0;

int potReadingCounter = 0;
float currentAngles[4] = {0, 0, 0, 0};

int steps[NUMBER_OF_STEPS][4] = {
  {134,30,107,66},
  {134,30,107,66},
  {134,30,107,66},
  {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66},
  // {134,30,107,66}
};
int writeStepPointer = 0;
int actualStep = 0;

//Prototypes

//Getters
int getAutomatonState();
int getButtonPressed();

//Utils
void handleRegisterStepsBtn();
void handleServo();
int readPotentiomenter();


//Machine States
void handleDisplayState();
void handlePotentiometerState();
void handleAutomatonRobot();
void handleIndicatorLed();
void handleDisplayState();

void setup()
{
  Serial.begin(9600);
  servo1.attach(servosPins[0]);
  servo2.attach(servosPins[1]);
  servo3.attach(servosPins[2]);
  servo4.attach(servosPins[3]);
  pinMode(RegisterStepsBtn, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(RegisterStepsBtn), myInterrupt1, CHANGE);

  
  //Início - configuração do Timer de 1ms por interrupção
    TCCR0A=(1<<WGM01);     //Setar o modo CTC   
    OCR0A=0xF9;            //Valor de ORC0A para 1ms 

    TIMSK0|=(1<<OCIE0A);   //Setar a requisição de interrupção
    sei();                 //Habilita as Interrupções

    TCCR0B|=(1<<CS01);     //Set o prescale 1/64 clock
    TCCR0B|=(1<<CS00);
    //Fim - configuração do Timer de 1ms por interrupção

}

void myInterrupt1(){
  timer_bounce = 0;
  isButtonStateChanged = true;
  
}

void loop()
{
  handleRegisterStepsBtn();
  handleAutomatonRobot();
  handlePotentiometerState();
  handleIndicatorLed();
  handleDisplayState();
  
}

int getAutomatonState(){
  return automaton_state;
}

int getButtonPressedTime(){
  return button_pressed_time;
}

void handleRegisterStepsBtn(){
  if(isButtonStateChanged && timer_bounce > 100){
    isButtonStateChanged = false;
	
    if(digitalRead(RegisterStepsBtn) == LOW){isButtonPressed = true; isButtonReleased = false; displayOled.handleInteraction(BUTTON_PRESSED);}
    if(digitalRead(RegisterStepsBtn) == HIGH){isButtonReleased = true; displayOled.handleInteraction(BUTTON_RELEASED); }
    
    if(isButtonPressed && isButtonReleased){
      displayOled.handleInteraction(BUTTON_CLICKED);
      isButtonPressed = false;
      isButtonReleased = false;
      if(button_pressed_time >= RECORD_MODE_TIME){
        Serial.println(F("Modo de gravacao selecionado"));
        automaton_state = AUTOMATON_RECORDING_STEPS;
        writeStepPointer = 0;
      }

      if(button_pressed_time >= CHANGE_MANUAL_MODE_TIME){
        if(automaton_state == AUTOMATON_MANUAL) {
          Serial.println(F("Modo automatico selecionado."));
          automaton_state = AUTOMATON_EXECUTING_STEPS;
        }else if(automaton_state == AUTOMATON_EXECUTING_STEPS) {
          Serial.println(F("Modo manual selecionado"));
          automaton_state = AUTOMATON_MANUAL;
        }
      }

      if(button_pressed_time < TEMPO_2_SEGUNDOS && automaton_state == AUTOMATON_RECORDING_STEPS){
        isReadyForNextStep = true;
      }

      Serial.print(F("Botao pressionado: "));
      Serial.println(button_pressed_time);
      button_pressed_time = 0;

    
    }
  }	
    
    
}

int readPotentiomenter(int pin){
  if(interval_between_samples_pot > 0) return -50;

  if(currentSample >= POTENTIOMETER_SAMPLES - 1 ){
    int totalSum = 0;
    for(int i = 0; i < POTENTIOMETER_SAMPLES; i++){
      totalSum += potSamples[i];
    }

    int avg_value = totalSum / POTENTIOMETER_SAMPLES;
    currentSample = 0;
    return avg_value;
  }
  interval_between_samples_pot = INTERVAL_BETWEEN_SAMPLES;

  potSamples[currentSample] = analogRead(pin);
  currentSample++;
  return -50;


}

void handlePotentiometerState(){
  switch(potentiometer_state){
	case POTENCIOMETRO_LENDO:
      if(potentiometer_timer == 0){
          if(potReadingCounter <= 4){
            potentiometer_timer = TEMPO_5_MILISEGUNDOS;
            int value = readPotentiomenter(potPins[potReadingCounter]);
            if(value == -50) return;

            potValues[potReadingCounter] = map(value, 0, 1023, 0, 180);
          	potReadingCounter++;
          }else {
            potentiometer_state = POTENCIOMETRO_ESPERANDO;
            potReadingCounter = 0;
            potentiometer_timer = TEMPO_15_MILISEGUNDOS;

          }
      }
      
    break;
    case POTENCIOMETRO_ESPERANDO:
      if(potentiometer_timer <= 0){
		    potentiometer_state = POTENCIOMETRO_LENDO;
      }
    break;
  }
}

void handleServo(int stepCounter){
    if(servo_move_timer > 0) return;
    servo_move_timer = TEMPO_10_MILISEGUNDOS;

    int angles[4];
  	int newAngles[4];
  
  	if (automaton_state == AUTOMATON_MANUAL || automaton_state == AUTOMATON_RECORDING_STEPS) {
        memcpy(angles, potValues, sizeof(angles));
    }
    if (automaton_state == AUTOMATON_EXECUTING_STEPS) {
        memcpy(angles, steps[stepCounter], sizeof(angles));
    }
  
    for(int i = 0; i < sizeof(angles)/sizeof(int); i++){
		  newAngles[i] = map(angles[i], 0, 180, minAngles[i], maxAngles[i]);
    }	

    isSetPointHasReached = true;

    for(int i = 0; i < sizeof(currentAngles)/sizeof(float); i++){
      if(automaton_state == AUTOMATON_EXECUTING_STEPS){
        if(currentAngles[i] != newAngles[i]){
          isSetPointHasReached = false;
        }
      }

      if(currentAngles[i] > newAngles[i]){
        currentAngles[i]--;
        if(currentAngles[i] <= newAngles[i]) currentAngles[i] = newAngles[i];
        
      }else {
        currentAngles[i]++;
        if(currentAngles[i] >= newAngles[i]) currentAngles[i] = newAngles[i];
        
      }
    }

  
    servo1.write(int(currentAngles[0]));
    servo2.write(int(currentAngles[1]));
    servo3.write(int(currentAngles[2]));
    servo4.write(int(currentAngles[3]));

}

void handleAutomatonRobot(){
  switch(automaton_state){
	case AUTOMATON_INICIO:
    	automaton_state = AUTOMATON_MANUAL;
    break;
    case AUTOMATON_RECORDING_STEPS:
    	handleServo(0);
    	if(isReadyForNextStep) {
          isReadyForNextStep = false;
          steps[writeStepPointer][0] = potValues[0];
          steps[writeStepPointer][1] = potValues[1];
          steps[writeStepPointer][2] = potValues[2];
          steps[writeStepPointer][3] = potValues[3];

          writeStepPointer++;
          Serial.println(F("Passo registrado!"));
        };
    
        if(writeStepPointer > NUMBER_OF_STEPS-1){
			automaton_state = AUTOMATON_EXECUTING_STEPS;
        };
    break;
    case AUTOMATON_EXECUTING_STEPS:
      handleServo(actualStep);

      if(interval_between_steps_time <= 0 && (isSetPointHasReached || actualStep == 0)){
        Serial.print(F("Executando passo: "));
        Serial.println(actualStep);
        Serial.println(F("Angulos:"));
        Serial.println(steps[actualStep][0]);
        Serial.println(steps[actualStep][1]);
        Serial.println(steps[actualStep][2]);
        Serial.println(steps[actualStep][3]);
        actualStep++;
        

        if(actualStep > NUMBER_OF_STEPS-1){
          Serial.println(F("Fim de ciclo, reiniciando."));
          actualStep = 0;
          interval_between_steps_time = TEMPO_3_SEGUNDOS;
        }else {
          interval_between_steps_time = TEMPO_1_SEGUNDO;
        }
      }
    break;
    case AUTOMATON_MANUAL:
    	// Serial.println(F("Modo manual"));

    	handleServo(0);
    break;
  }
}


void handleIndicatorLed(){
  //Sync
  if(indicator_led_state != INDICATOR_LED_INITIAL_STATE){
    if(isButtonPressed){
      indicator_led_state = INDICATOR_LED_PRESSING_BUTTON;
    }
    else  if( automaton_state == AUTOMATON_MANUAL )          indicator_led_state = INDICATOR_LED_MODE1;
    else  if( automaton_state == AUTOMATON_RECORDING_STEPS ) indicator_led_state = INDICATOR_LED_MODE2;
    else  if( automaton_state == AUTOMATON_EXECUTING_STEPS ) indicator_led_state = INDICATOR_LED_MODE3;
  }

  

  switch(indicator_led_state){
    case INDICATOR_LED_INITIAL_STATE:
      pinMode(INDICATOR_LED_PIN, OUTPUT);
      digitalWrite(INDICATOR_LED_PIN, LOW);
      indicator_led_state = INDICATOR_LED_MODE1;
    break;
    case INDICATOR_LED_MODE1:
      digitalWrite(INDICATOR_LED_PIN, LOW);
    break;
    case INDICATOR_LED_MODE2:
      if(indicator_led_blink_timer <= 0){
        indicator_led_blink_timer = TEMPO_500_MILISEGUNDOS;
        digitalWrite(INDICATOR_LED_PIN, !digitalRead(INDICATOR_LED_PIN));
      }
    break;
    case INDICATOR_LED_MODE3:
      digitalWrite(INDICATOR_LED_PIN, HIGH);

    break;
    case INDICATOR_LED_PRESSING_BUTTON:
      if(indicator_led_blink_timer <= 0){
        if(button_pressed_time >= RECORD_MODE_TIME){
          indicator_led_blink_timer = TEMPO_50_MILISEGUNDOS;
          digitalWrite(INDICATOR_LED_PIN, !digitalRead(INDICATOR_LED_PIN));

        }else if(button_pressed_time >= CHANGE_MANUAL_MODE_TIME){
          indicator_led_blink_timer = TEMPO_200_MILISEGUNDOS;
          digitalWrite(INDICATOR_LED_PIN, !digitalRead(INDICATOR_LED_PIN));
        }else{
          indicator_led_blink_timer = TEMPO_500_MILISEGUNDOS;
          digitalWrite(INDICATOR_LED_PIN, !digitalRead(INDICATOR_LED_PIN));
        }
      }
    break;
  }
}

void handleDisplayState(){

  switch(displayState){
    case DISPLAY_INITIAL_STATE: 

      display.begin(OLED_ADDRESS, true);
      display.clearDisplay();

      changeScreen(MENU_SCREEN, &displayOled);
      displayState = DISPLAY_RENDERING_STATE;
    break;
    case DISPLAY_RENDERING_STATE:
      if(update_screen_timer <= 0){
        update_screen_timer = TEMPO_200_MILISEGUNDOS;
        displayOled.render();
      }
    break;
  }
  
}

ISR(TIMER0_COMPA_vect){//Esta é a subrorina de interrupção

  if(potentiometer_timer > 0) potentiometer_timer--;
  if(isButtonPressed){ button_pressed_time++;}
  if(interval_between_steps_time > 0) interval_between_steps_time--;
  if(timer_bounce < 1000) timer_bounce++;
  if(servo_move_timer > 0) servo_move_timer--;
  if(interval_between_samples_pot > 0) interval_between_samples_pot--;
  if(indicator_led_blink_timer > 0) indicator_led_blink_timer--;
  if(update_screen_timer > 0) update_screen_timer--;
}