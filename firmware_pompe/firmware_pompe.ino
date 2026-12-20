// Version Arduino IDE du firmware complet de la pompe (identique a src/main.cpp).
// Carte "Arduino Uno". Bibliotheques a installer : ClickEncoder (github.com/0xPIT/encoder, en .zip) et TimerOne (gestionnaire de bibliotheques).
/*
 * Pompe péristaltique iGEM - firmware porté pour PlatformIO (Arduino Uno)
 *
 * Source : iGEM Aachen 2017, Open-Source-Peristaltic-Pump,
 *          Peristaltic_Pump_Software_v1.01.ino
 *          https://github.com/iGEM-Aachen/Open-Source-Peristaltic-Pump
 *
 * Modifications par rapport à l'original (marquées PORTAGE, CORRECTIF ou AJOUT) :
 *  - #include <Arduino.h> et prototypes des fonctions (pour PlatformIO)
 *  - comparaisons de chaînes "==" remplacées par strcmp()
 *  - EEPROM vierge : valeurs bornées, Calib. = 5.000 mL / 30 tours et Débit = 10.0 par défaut
 *    (Calib. = 0 provoquait une division par zéro : le moteur ne tournait pas)
 *  - temporisations des pas en long + wait_us() (débordement aux vitesses lentes),
 *    vitesse plafonnée (demi-période min. 300 us) pour que le moteur ne décroche pas
 *  - encodeur : brochage réel (bouton D3, rotation D2/D4) et décodage de la rotation
 *    maison dans timerIsr() ; ClickEncoder ne gère plus que le bouton
 *  - menu en français, flèche sur la ligne sélectionnée, "Start" devient "Stop" en marche
 *  - sens de rotation : Horaire = DIR HIGH
 *  - correction de "val_change==false;" (comparaison sans effet) en affectation
 *
 * Câblage : voir README.md et hardware/kicad (PCB v2 : RESET ponté à SLEEP).
 */
#include <Arduino.h> // PORTAGE
// include the library code:
#include <LiquidCrystal.h> //https://www.arduino.cc/en/Reference/LiquidCrystal -> LCD control
#include <ClickEncoder.h> //https://github.com/0xPIT/encoder/blob/master/README.md -> Encoder processing (timer based)
#include <TimerOne.h> //required for ClickEncoder.h 
#include <EEPROM.h> //write and read EEPROM (to save and load settings)


//LCD -----------------------------------------------------------------------------------
#define LCD_PIN_D4 8
#define LCD_PIN_D5 9
#define LCD_PIN_D6 10
#define LCD_PIN_D7 11
#define LCD_PIN_RS 13
#define LCD_PIN_EN 12
#define LCD_COLUMNS 16
#define LCD_ROWS 2
// initialize the library with the numbers of the interface pins
LiquidCrystal lcd(LCD_PIN_RS, LCD_PIN_EN, LCD_PIN_D4, LCD_PIN_D5, LCD_PIN_D6, LCD_PIN_D7);

//ENCODER --------------------------------------------------------------------------------
// CORRECTIF : brochage réel mesuré avec test_encodeur (bouton sur D3, rotation sur D2/D4).
// Si le menu défile à l'envers, échanger les valeurs de ENCODER_PIN_A et ENCODER_PIN_B.
#define ENCODER_PIN_BUTTON 3
#define ENCODER_PIN_A 2
#define ENCODER_PIN_B 4
ClickEncoder *encoder; // utilisé seulement pour le bouton (clic, double clic, appui long)
int16_t last, value;
// AJOUT : décodeur de rotation maison (dans les deux sens, 1 cran = 1 pas).
volatile int16_t enc_delta = 0; // crans accumulés depuis la dernière lecture
volatile uint8_t enc_prev = 3;   // dernier état A/B (3 = repos, les deux à 1)
volatile int8_t enc_acc = 0;     // transitions accumulées depuis le dernier cran
unsigned long enc_last_ms = 0;   // pour l'accélération en mode réglage de valeur
int16_t read_encoder();

//STEP MOTOR -----------------------------------------------------------------------------
#define MOTOR_STEP_PIN 7
#define MOTOR_DIR_PIN 6
#define STEP_MODE 4 // (1: Full Step, 2: Half Step, 4: Quarter Step, ...)
#define STEPS_PER_FULL_ROT 200 // @ full steps

// Câblage A4988 (PCB v2) : seuls STEP (J2-3 -> D7), DIR (J2-2 -> D6) et GND (J2-1) vont à l'Arduino.
// RESET est ponté à SLEEP sur le PCB, et SLEEP est tiré à 5 V par la carte Pololu : driver toujours actif.
// MS1 et MS3 ne sont pas connectés (pull-down internes -> LOW). MS2 est relié au 5 V : quart de pas.
// ATTENTION : J2-7 (MS2) est relié au 5V sur le PCB. Ne pas le raccorder à une broche Arduino.
// CORRECTIF : demi-période minimale entre deux fronts STEP. En dessous, le moteur
// décroche (il vibre ou reste immobile). 300 us en quart de pas = ~2 tours/s (125 rpm).
#define MIN_HALF_PERIOD_US 300
// CORRECTIF : valeurs par défaut si l'EEPROM est vierge ou à 0.
// Cal. = volume en mL (3 décimales) pompé en 30 tours. 5.000 mL = estimation, à recalibrer.
#define DEFAULT_CAL 5000
#define DEFAULT_SPEED 100 // 10.0 dans l'unité choisie (mL/min par défaut)
long delay_us;
long steps;
long step_counter = 0;

//CALIBRATION -----------------------------------------------------------------------------
#define CALIBR_ROTATIONS 30
#define CALIBR_DURATION 30 // seconds
#define CALIBR_DECIMALS 3
const int CALIBR_DECIMAL_CORR = pow(10,CALIBR_DECIMALS);

//SERIAL COMMUNICATION ---------------------------------------------------------------------
#define BAUD 9600
String inputString = "";         // a String to hold incoming data
boolean stringComplete = false;  // whether the string is complete
long vol_uL=0;
long rate_uL_min =0;
int cal=0;
boolean usb_start=0;
char inChar;


//STATE ------------------------------------------------------------------------------------
boolean in_menu=0;
volatile boolean in_action=0;
boolean menu_entered=0;
boolean menu_left=0;

//GENERAL -----------------------------------------------------------------------------------
#define MICROSEC_PER_SEC 1000000

const unsigned int CALIBR_STEPS = CALIBR_ROTATIONS * STEPS_PER_FULL_ROT * STEP_MODE;
const unsigned int CALIBR_DELAY_US = (CALIBR_DURATION * MICROSEC_PER_SEC)/(CALIBR_STEPS*2);


//MENU ---------------------------------------------------------------------------------------
#define MAX_NUM_OF_OPTIONS 4
#define NUM_OF_MENU_ITEMS 10
#define VALUE_MAX_DIGITS 4
int menu_number_1=0; // élément sélectionné (celui désigné par la flèche)
int menu_number_2=1; // élément affiché sur l'autre ligne
uint8_t sel_row=0;   // AJOUT : ligne de l'écran (0 ou 1) où se trouve la flèche
boolean val_change =0;
double value_dbl;
char value_str[VALUE_MAX_DIGITS+1];

enum menu_type {
  VALUE,
  OPTION,
  ACTION
};

typedef struct 
{
  const char* name_;
  menu_type type; //0: value type, 1:option type, 2:action type
  int value;
  int decimals;
  int lim;
  const char* options[4];
  const char* suffix;
}menu_item;
int menu_items_limit = 10-1;
menu_item menu[10];


// PORTAGE : prototypes (générés automatiquement par l'IDE Arduino, pas par PlatformIO)
void timerIsr();
boolean dose(long _steps, long _delay_us, long & inc);
void pump(long _delay_us);
void wait_us(long us);
void exit_action_menu();
long steps_calc(long volume, int unit_mode, int calibr, int decimals);
long delay_us_calc(long vol_per_min, int unit_mode, int calibr, int decimals);
void update_lcd();
void print_menu_item(uint8_t row, int idx, bool selected);
boolean encoder_selection(int & x, int lim);
boolean encoder_value_selection(int & x, int lim);
boolean encoder_selection(int & x, int & y, int lim);
void eepromWriteInt(int adr, int wert);
int eepromReadInt(int adr);

//███ SETUP ████████████████████████████████████████████████████████████████████████████████████████████████████
void setup(){
  
 pinMode(MOTOR_STEP_PIN,OUTPUT); 
 pinMode(MOTOR_DIR_PIN,OUTPUT);
 digitalWrite(MOTOR_DIR_PIN,LOW);
 digitalWrite(MOTOR_STEP_PIN,LOW);

 delay(2); // le A4988 demande ~1 ms après la mise sous tension avant le premier pas

 // FR : menu traduit sans accents (l'ecran HD44780 n'a pas de caracteres accentues).
 // Les unites (mL, uL, rpm...) restent inchangees : le code les compare avec strcmp().
 menu[0].name_ = "Start"; // devient "Stop" pendant que la pompe tourne
 menu[0].type = ACTION;
 menu[0].value = 0;
 menu[0].lim = 0;
 menu[0].suffix = "EN COURS";

 menu[1].name_ = "Volume";
 menu[1].type = VALUE;
 menu[1].value = 0;
 menu[1].decimals = 1;
 menu[1].lim = 9999;
 menu[1].suffix="mL";

 menu[2].name_ = "Unite V:";
 menu[2].type = OPTION;
 menu[2].value = 0;
 menu[2].lim = 3-1;
 menu[2].options[0] = "mL";
 menu[2].options[1] = "uL";
 menu[2].options[2] = "rot";

 menu[3].name_ = "Debit";
 menu[3].type = VALUE;
 menu[3].value = 0;
 menu[3].decimals = 1;
 menu[3].lim = 999;
 menu[3].suffix="mL/min";

 menu[4].name_ = "Unite D:";
 menu[4].type = OPTION;
 menu[4].value = 0;
 menu[4].lim = 3-1;
 menu[4].options[0] = "mL/min";
 menu[4].options[1] = "uL/min";
 menu[4].options[2] = "rpm";

 menu[5].name_ = "Sens:";
 menu[5].type = OPTION;
 menu[5].value = 0;
 menu[5].lim = 2-1;
 menu[5].options[0] = "Horaire";
 menu[5].options[1] = "Anti-hor.";

 menu[6].name_ = "Mode:";
 menu[6].type = OPTION;
 menu[6].value = 0;
 menu[6].lim = 3-1;
 menu[6].options[0] = "Dose";
 menu[6].options[1] = "Pompe";
 menu[6].options[2] = "Calib.";

 menu[7].name_ = "Calib.";
 menu[7].type = VALUE;
 menu[7].value = 0;
 menu[7].decimals = CALIBR_DECIMALS;
 menu[7].lim = 20000;
 menu[7].suffix="mL";

 menu[8].name_ = "Sauver";
 menu[8].type = ACTION;
 menu[8].value = 0;
 menu[8].lim = 0;
 menu[8].suffix = "OK!";

 menu[9].name_ = "Ctrl USB";
 menu[9].type = ACTION;
 menu[9].value = 0;
 menu[9].lim = 0;
 menu[9].suffix = "ACTIF";

  for (int i=0; i <= menu_items_limit; i++){
      menu[i].value = eepromReadInt(i*2);
      // PORTAGE : EEPROM vierge = 0xFFFF (-1) -> index d'option invalide. On borne entre 0 et lim.
      if (menu[i].value < 0 || menu[i].value > menu[i].lim) menu[i].value = 0;
  }
  // CORRECTIF : Cal. = 0 donnait une division par zéro (nombre de pas et vitesse infinis),
  // et Speed = 0 une vitesse nulle : dans les deux cas le moteur ne tournait pas.
  if (menu[7].value <= 0) menu[7].value = DEFAULT_CAL;
  if (menu[3].value <= 0) menu[3].value = DEFAULT_SPEED;
  // CORRECTIF : appliquer le sens enregistré dès le démarrage
  // CORRECTIF : sens inversé constaté sur la pompe -> Horaire (0) = DIR HIGH
  digitalWrite(MOTOR_DIR_PIN, menu[5].value == 0 ? HIGH : LOW);
  
  encoder = new ClickEncoder(ENCODER_PIN_B, ENCODER_PIN_A, ENCODER_PIN_BUTTON, 4); //(Encoder A, Encoder B, PushButton)
  encoder->setAccelerationEnabled(false);
  Timer1.initialize(1000);
  Timer1.attachInterrupt(timerIsr);
  last = 0;
  
  Serial.begin(BAUD);
  inputString.reserve(200);
  // set up the LCD's number of columns and rows:
  lcd.begin(LCD_COLUMNS, LCD_ROWS);
  // Print a message to the LCD.
  menu[1].suffix = menu[2].options[menu[2].value];
  if (strcmp(menu[1].suffix,"uL")==0 /* PORTAGE: strcmp */){
    menu[1].decimals = 0;
  } else {
    menu[1].decimals = 1;
  }
  menu[3].suffix = menu[4].options[menu[4].value]; // PORTAGE : déplacé avant le test (ordre inversé dans l'original)
  if (strcmp(menu[3].suffix,"uL/min")==0 /* PORTAGE: strcmp */){
    menu[3].decimals = 0;
  } else {
    menu[3].decimals = 1;
  }
  update_lcd();
  steps = steps_calc(menu[1].value, menu[2].value, menu[7].value, menu[1].decimals);
  delay_us = delay_us_calc(menu[3].value, menu[4].value, menu[7].value, menu[3].decimals);
  
}



//███ LOOP ████████████████████████████████████████████████████████████████████████████████████████████████████

void loop() {
  
// BUTTON HANDLING ////////////////////////////////////////////////////////////////////////////////

ClickEncoder::Button b = encoder->getButton();
  if (b != ClickEncoder::Open) {
    switch (b) {
      case ClickEncoder::Clicked:
        if(menu[menu_number_1].type == VALUE ||menu[menu_number_1].type == OPTION){ // if value or option type
          in_menu =!in_menu;
        }
        if(menu[menu_number_1].type == ACTION){ // if action type
          in_action=!in_action;
          step_counter= 0;
        }
        
        if (in_action == true ||in_menu ==true){ //menu entered
          menu_entered = true;
        }
        
        if (in_action == false && in_menu ==false){ //menu left
          menu_left = true;
        }
        break;
        
      case ClickEncoder::DoubleClicked:
          if (menu[menu_number_1].type == VALUE){
          menu[menu_number_1].value = menu[menu_number_1].value + menu[menu_number_1].lim/10;
          val_change=true;
          }
        break;
      case ClickEncoder::Held:
          if (menu[menu_number_1].type == VALUE){
          menu[menu_number_1].value = 0;
          val_change=true;
          }
        break;
      case ClickEncoder::Released:
        break;
        }
  }


/// SETUP ////////////////////////////////////////////////////////////////////////////////

if (menu_entered){
  lcd.blink();
  if (menu_number_1 == 0){ // AJOUT : "Start" devient "Stop" pendant le fonctionnement
    menu[0].name_ = "Stop";
    update_lcd();
    lcd.noBlink();
  } else if (menu[menu_number_1].type == ACTION){
    lcd.setCursor((LCD_COLUMNS - strlen(menu[menu_number_1].suffix)), sel_row);
    lcd.print(menu[menu_number_1].suffix);
    lcd.setCursor(15, sel_row);
  }
  if (menu[menu_number_1].type == VALUE){
    encoder->setAccelerationEnabled(true);
  }
  menu_entered = false;
}



/// ACTIONS ////////////////////////////////////////////////////////////////////////////////

if (in_action){
  switch (menu_number_1){
  case 0: //Start
  if (delay_us <= 0 && menu[6].value != 2){ // CORRECTIF : Speed = 0 -> rien à faire
    exit_action_menu();
  } else if (menu[6].value == 0){ //Dose
    if (dose(steps, delay_us, step_counter)){
      exit_action_menu();
    }
  } else if (menu[6].value == 1){ //Pump
    pump(delay_us);
  } else if (menu[6].value == 2){ //Cal.
    if (dose(CALIBR_STEPS, CALIBR_DELAY_US, step_counter)){
      exit_action_menu();
    }
  }
  break;

  case 8:
   for (int i=0; i <= menu_items_limit; i++){
      eepromWriteInt(i*2,menu[i].value);
   }
   delay(700);
   menu_left = true;
  break;
  
  case 9:
  while (Serial.available()) {
    inChar = (char)Serial.read();     // get the new byte:
    step_counter = 0;
    if (inChar == 'p'){
      rate_uL_min=Serial.parseInt();
      cal=Serial.parseInt();
      if(cal==0){
        cal = menu[7].value;
      }
      delay_us = delay_us_calc(rate_uL_min, 1, cal, 0);
      usb_start=true;
    } else if (inChar == 'd'){
      vol_uL=Serial.parseInt();
      rate_uL_min=Serial.parseInt();
      cal=Serial.parseInt();
      if(cal==0){
        cal = menu[7].value;
      }
      steps = steps_calc(vol_uL, 1, cal, 0);
      delay_us = delay_us_calc(rate_uL_min, 1, cal, 0);
      usb_start=true;
    } else if (inChar == 'c'){
      usb_start=true;
    } else if (inChar == 'w'){
      cal=Serial.parseInt();
      menu[7].value =cal;
      for (int i=0; i <= menu_items_limit; i++){
      eepromWriteInt(i*2,menu[i].value);
      }
      usb_start=false;
    } else if (inChar == 'x'){
      usb_start=false;
    }
  }
  
  if (usb_start) {
    if(inChar == 'p'){
      pump(delay_us);
    } else if (inChar == 'd') {
      if (dose(steps, delay_us, step_counter)){
        usb_start = false;
      }
    } else if (inChar == 'c'){
      if (dose(CALIBR_STEPS, CALIBR_DELAY_US, step_counter)){
        usb_start = false;
      }
    }
  }
  break;
}

/// MENU (no action) ////////////////////////////////////////////////////////////////////////////////

} else if (!in_action){

if (val_change==true){
  update_lcd();
  val_change=false; // PORTAGE : était "==" (sans effet)
}
  
value += read_encoder(); // AJOUT : décodeur maison (au lieu de encoder->getValue())

if (!in_menu){ // no menu selected
  val_change = encoder_selection(menu_number_1, menu_number_2, menu_items_limit); //process value change

}else if(in_menu){ // menu selected
  if(menu[menu_number_1].type == 0){
    val_change = encoder_value_selection(menu[menu_number_1].value, menu[menu_number_1].lim);
  } else {
    val_change = encoder_selection(menu[menu_number_1].value, menu[menu_number_1].lim);
  }
}

}

/// CLOSE ////////////////////////////////////////////////////////////////////////////////

if (menu_left){
  lcd.noBlink();
  if (menu[menu_number_1].type == ACTION){
    exit_action_menu();
  }
  if (menu[menu_number_1].type == VALUE){
    encoder->setAccelerationEnabled(false);
  }
  
  if (menu_number_1 == 2){
    menu[menu_number_1-1].suffix = menu[menu_number_1].options[menu[menu_number_1].value];
      if (strcmp(menu[1].suffix,"uL")==0 /* PORTAGE: strcmp */){
        menu[1].decimals = 0;
      } else {
        menu[1].decimals = 1;
       }
  }

  if (menu_number_1 == 4){
    menu[menu_number_1-1].suffix = menu[menu_number_1].options[menu[menu_number_1].value];
    if (strcmp(menu[3].suffix,"uL/min")==0 /* PORTAGE: strcmp */){
      menu[3].decimals = 0;
    } else {
      menu[3].decimals = 1;
    }
  }
  if (menu_number_1 == 5){ //Change Direction
    if (menu[5].value == 0){ // CORRECTIF : Horaire = DIR HIGH (sens inversé constaté)
      digitalWrite(MOTOR_DIR_PIN,HIGH); 
    }else{
      digitalWrite(MOTOR_DIR_PIN,LOW);
    }
  }
  steps = steps_calc(menu[1].value, menu[2].value, menu[7].value, menu[1].decimals);
  delay_us = delay_us_calc(menu[3].value, menu[4].value, menu[7].value, menu[3].decimals);
  update_lcd(); // AJOUT
  menu_left = false;
}

} 

//███ FUNCTION DECLARATION █████████████████████████████████████████████████████████████████████████████████████████████████

//_____________________________________________________________________________________________

void timerIsr() {
  encoder->service();
  // AJOUT : décodage quadrature par table de transitions. Les rebonds s'annulent
  // (aller-retour = +1 puis -1). Un cran est compté au retour à l'état de repos (A=1, B=1).
  static const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
  uint8_t cur = (digitalRead(ENCODER_PIN_A) << 1) | digitalRead(ENCODER_PIN_B);
  enc_acc += table[(enc_prev << 2) | cur];
  enc_prev = cur;
  if (cur == 3) {
    if (enc_acc >= 2) enc_delta++;
    else if (enc_acc <= -2) enc_delta--;
    enc_acc = 0;
  }
}

// AJOUT : renvoie les crans tournés depuis le dernier appel (positif = sens horaire).
// En réglage d'une valeur, rotation rapide = pas de 10.
int16_t read_encoder() {
  noInterrupts();
  int16_t d = enc_delta;
  enc_delta = 0;
  interrupts();
  if (d != 0) {
    unsigned long now = millis();
    if (in_menu && menu[menu_number_1].type == VALUE && now - enc_last_ms < 80) d *= 10;
    enc_last_ms = now;
  }
  return d;
}

//_____________________________________________________________________________________________

// CORRECTIF : attente longue possible. delayMicroseconds() n'est fiable que jusqu'à 16383 us
// et l'ancien paramètre int débordait au-delà de 32767 us (vitesses lentes).
void wait_us(long us) {
  if (us < MIN_HALF_PERIOD_US) us = MIN_HALF_PERIOD_US;
  while (us > 10000) {
    delayMicroseconds(10000);
    us -= 10000;
  }
  delayMicroseconds((unsigned int)us);
}

boolean dose(long _steps, long _delay_us, long & inc) {
      if(inc < _steps){
        digitalWrite(MOTOR_STEP_PIN,HIGH); 
        wait_us(_delay_us);
        digitalWrite(MOTOR_STEP_PIN,LOW); 
        wait_us(_delay_us);
        inc++;
        return false;
      } else {
        inc=0;
        return true;
      }
}
//_____________________________________________________________________________________________
/*
void dose_slow(long _steps, int _delay_us, long & inc) {
      if(inc < _steps){
        digitalWrite(MOTOR_STEP_PIN,HIGH); 
        delay(_delay_us/1000); 
        digitalWrite(MOTOR_STEP_PIN,LOW); 
        delay(_delay_us/1000);
        inc++;
      } else {
        inc=0;
        exit_action_menu();
      }
}*/
//_____________________________________________________________________________________________

void pump(long _delay_us) {
        digitalWrite(MOTOR_STEP_PIN,HIGH); 
        wait_us(_delay_us); 
        digitalWrite(MOTOR_STEP_PIN,LOW); 
        wait_us(_delay_us);
}
//_____________________________________________________________________________________________

void exit_action_menu(){
   in_action = false;
   menu[0].name_ = "Start"; // AJOUT : retour à "Start" à l'arrêt
   update_lcd(); // AJOUT : redessine le menu (efface "RUNNING!" sur la bonne ligne)
   lcd.noBlink();
}
//_____________________________________________________________________________________________

long steps_calc(long volume, int unit_mode, int calibr, int decimals){ 
//unit_mode = menu[2].value, volume = menu[1].value, calib = mL/10rot
  
long _steps;
int decimal_corr;
double conv; // rotations/volume
double cal; //volume/rotation

decimal_corr = pow(10,decimals);
if (calibr <= 0) return 0; // CORRECTIF : division par zéro si Cal. = 0
cal = calibr;
cal = (cal/CALIBR_ROTATIONS)/CALIBR_DECIMAL_CORR;

  if(unit_mode == 2){ //rot
    conv = 1.0;
  } else if (unit_mode == 1){ //uL
    conv = 1.0/cal/1000;
  } else if (unit_mode == 0){ //mL
    conv = 1.0/cal;
  }

  _steps = STEPS_PER_FULL_ROT * STEP_MODE * conv * volume/decimal_corr;
return _steps;
}
//_____________________________________________________________________________________________

long delay_us_calc(long vol_per_min, int unit_mode, int calibr, int decimals){
  
double d_delay_us;
long _delay_us;
int decimal_corr;
double conv; // rotations/volume
double cal;  

decimal_corr = pow(10,decimals);

cal = calibr;
cal = (cal/CALIBR_ROTATIONS)/CALIBR_DECIMAL_CORR;

  if(unit_mode == 2){ //rot
    conv = 1.0;
  } else if (unit_mode == 1){ //uL
    conv = 1.0/cal/1000;
  } else if (unit_mode == 0){ //mL
    conv = 1.0/cal;
  }
  
  // CORRECTIF : vitesse nulle ou calibration nulle -> pas de division par zéro
  if (vol_per_min <= 0 || calibr <= 0) return 0;
  d_delay_us = (1/(STEPS_PER_FULL_ROT * STEP_MODE * conv * vol_per_min/decimal_corr))*60*MICROSEC_PER_SEC/2;
  if (d_delay_us > 2000000000.0) d_delay_us = 2000000000.0;
  _delay_us = d_delay_us;
  if (_delay_us < MIN_HALF_PERIOD_US) _delay_us = MIN_HALF_PERIOD_US;
  return _delay_us;
}

//_____________________________________________________________________________________________

// AJOUT : affiche un élément du menu sur une ligne, précédé de la flèche s'il est sélectionné
void print_menu_item(uint8_t row, int idx, bool selected){
  lcd.setCursor(0, row);
  if (selected) lcd.write((uint8_t)0x7E); // flèche -> du jeu de caractères HD44780
  else lcd.print(" ");
  lcd.print(menu[idx].name_);
  if (menu[idx].type == 0){         //if value type
    value_dbl = menu[idx].value;
    value_dbl = value_dbl/pow(10,menu[idx].decimals);
    dtostrf(value_dbl, VALUE_MAX_DIGITS, menu[idx].decimals, value_str );
    lcd.print(" ");
    lcd.print(value_str); //print value
    lcd.print(menu[idx].suffix);
  } else if (menu[idx].type == 1){  //if option type
    lcd.print(" ");
    lcd.print(menu[idx].options[menu[idx].value]);
  }
}

void update_lcd(){
  lcd.clear();
  // AJOUT : la flèche reste sur la ligne sel_row, l'autre ligne montre l'élément voisin
  print_menu_item(sel_row, menu_number_1, true);
  print_menu_item(1 - sel_row, menu_number_2, false);
  lcd.setCursor(0, sel_row);
}
//_____________________________________________________________________________________________

boolean encoder_selection(int & x, int lim){ //sub menu
  if (value > last) {
    x++;
    if(x>lim){
      x=0;
    }
    last = value;
    return true;
  }else if(value < last){
    x--;
    if(x<0){
      x=lim;
    }
    last = value;
    return true;
  } else {
    return false;
  }
}
//_____________________________________________________________________________________________

boolean encoder_value_selection(int & x, int lim){ //sub menu
  if (value != last) {
    x = x + value - last;
    if(x>lim){
      x=0;
    }
    if(x<0){
      x=lim;
    }
    last = value;
    return true;
  } else {
    return false;
  }
}
//_____________________________________________________________________________________________

boolean encoder_selection(int & x, int & y, int lim){ //main menu
  // AJOUT : la flèche descend/monte d'une ligne ; l'écran ne défile que si elle sort de la fenêtre.
  if (value == last) return false;
  int steps_ = value - last;
  last = value;
  while (steps_ > 0) { // vers le bas (sens horaire)
    x = (x >= lim) ? 0 : x + 1;
    if (sel_row == 0) sel_row = 1;
    steps_--;
  }
  while (steps_ < 0) { // vers le haut (sens antihoraire)
    x = (x <= 0) ? lim : x - 1;
    if (sel_row == 1) sel_row = 0;
    steps_++;
  }
  // l'autre ligne : l'élément suivant si la flèche est en haut, le précédent si elle est en bas
  if (sel_row == 0) y = (x >= lim) ? 0 : x + 1;
  else              y = (x <= 0) ? lim : x - 1;
  return true;
}
//_____________________________________________________________________________________________

void eepromWriteInt(int adr, int wert) { 
//http://shelvin.de/eine-integer-zahl-in-das-arduiono-eeprom-schreiben/
byte low, high;

  low=wert&0xFF;
  high=(wert>>8)&0xFF;
  EEPROM.write(adr, low); // dauert 3,3ms 
  EEPROM.write(adr+1, high);
  return;
} //eepromWriteInt
//_____________________________________________________________________________________________

int eepromReadInt(int adr) { 
//http://shelvin.de/eine-integer-zahl-in-das-arduiono-eeprom-schreiben/
byte low, high;

  low=EEPROM.read(adr);
  high=EEPROM.read(adr+1);
  return low + ((high << 8)&0xFF00);
} //eepromReadInt


