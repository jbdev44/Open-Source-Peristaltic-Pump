// Test LCD 16x2 : un texte fixe sur chacune des 2 lignes.
// Brochage : RS(4)->D13, E(6)->D12, D4(11)->D8, D5(12)->D9, D6(13)->D10, D7(14)->D11, RW(5)->GND.
#include <LiquidCrystal.h>

LiquidCrystal lcd(13, 12, 8, 9, 10, 11); // RS, EN, D4, D5, D6, D7

void setup()
{
  Serial.begin(115200);
  delay(200); // laisse le temps a l'ecran de demarrer avant l'initialisation
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ligne 1 : OK");
  lcd.setCursor(0, 1);
  lcd.print("Ligne 2 : OK");
  Serial.println(F("Texte envoye sur les 2 lignes"));
}

void loop()
{
}
