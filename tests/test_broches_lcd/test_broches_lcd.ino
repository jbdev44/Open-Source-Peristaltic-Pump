// Verification des 6 fils Arduino -> LCD, broche par broche, au multimetre.
// Une seule broche est a 5 V a la fois, pendant 4 s ; toutes les autres sont a 0 V.
// Moniteur serie 115200 bauds : il indique quelle broche du LCD doit lire 5 V.
// Mesurer entre la broche du LCD indiquee et GND (broche 1 du LCD).

const uint8_t arduinoPins[] = {13, 12, 8, 9, 10, 11};
const char *lcdNames[] = {
    "RS (broche 4 du LCD)",
    "E  (broche 6 du LCD)",
    "D4 (broche 11 du LCD)",
    "D5 (broche 12 du LCD)",
    "D6 (broche 13 du LCD)",
    "D7 (broche 14 du LCD)"};
const uint8_t NUM_PINS = sizeof(arduinoPins) / sizeof(arduinoPins[0]);

void setup()
{
  Serial.begin(115200);
  for (uint8_t i = 0; i < NUM_PINS; i++)
  {
    pinMode(arduinoPins[i], OUTPUT);
    digitalWrite(arduinoPins[i], LOW);
  }
}

void loop()
{
  for (uint8_t i = 0; i < NUM_PINS; i++)
  {
    digitalWrite(arduinoPins[i], HIGH);
    Serial.print(F("Arduino D"));
    Serial.print(arduinoPins[i]);
    Serial.print(F(" a 5 V -> mesurer sur "));
    Serial.println(lcdNames[i]);
    delay(4000);
    digitalWrite(arduinoPins[i], LOW);
  }
  Serial.println(F("--- nouveau cycle ---"));
}
