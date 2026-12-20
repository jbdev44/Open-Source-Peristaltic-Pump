// Test de l'encodeur rotatif, sans bibliotheque.
// Brochage du firmware : bouton -> D2, A -> D3, B -> D4, broche commune (C) -> GND.
// Moniteur serie 115200 bauds : affiche l'etat brut des 3 broches a chaque changement,
// et un compteur qui doit augmenter dans un sens et diminuer dans l'autre.

const uint8_t PIN_BTN = 2;
const uint8_t PIN_A = 3;
const uint8_t PIN_B = 4;

uint8_t lastA, lastB, lastBtn;
long counter = 0;

void setup()
{
  Serial.begin(115200);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);
  lastA = digitalRead(PIN_A);
  lastB = digitalRead(PIN_B);
  lastBtn = digitalRead(PIN_BTN);
  Serial.println(F("Test encodeur. Au repos : A=1 B=1 BTN=1 (ou A/B a 0 selon le cran)."));
  Serial.println(F("Bouton appuye : BTN=0."));
}

void loop()
{
  uint8_t a = digitalRead(PIN_A);
  uint8_t b = digitalRead(PIN_B);
  uint8_t btn = digitalRead(PIN_BTN);

  if (a != lastA)
  {
    counter += (a == b) ? 1 : -1; // sens de rotation
  }
  if (a != lastA || b != lastB || btn != lastBtn)
  {
    Serial.print(F("A="));
    Serial.print(a);
    Serial.print(F(" B="));
    Serial.print(b);
    Serial.print(F(" BTN="));
    Serial.print(btn);
    Serial.print(F("  compteur="));
    Serial.println(counter);
    lastA = a;
    lastB = b;
    lastBtn = btn;
  }
}
