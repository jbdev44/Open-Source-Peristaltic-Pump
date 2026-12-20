// Version Arduino IDE de test_moteur (identique a src/main.cpp).
// Ouvrir ce fichier dans l IDE Arduino : carte "Arduino Uno", moniteur serie a 115200 bauds.
// Cablage requis : J2-3 STEP -> D7, J2-2 DIR -> D6, J2-1 -> GND, RESET ponte a SLEEP.
/*
 * Test minimal du moteur pas à pas via le driver A4988 (Pololu).
 *
 * Objectif : vérifier, sans LCD ni encodeur, que la chaîne
 * Arduino -> A4988 -> moteur fonctionne. Le moteur doit tourner
 * lentement et en continu dans un seul sens.
 *
 * ---------------------------------------------------------------
 * BROCHAGE (Arduino Uno <-> connecteur J2 du PCB)
 *
 *   J2-1 GND   -> GND Arduino
 *   J2-2 DIR   -> D6                (confirmé : firmware de référence iGEM Aachen)
 *   J2-3 STEP  -> D7                (confirmé : firmware de référence iGEM Aachen)
 *   J2-4 SLEEP -> non branché à l'Arduino (tiré à HIGH sur le module Pololu)
 *   J2-5 RESET -> non branché : IL FLOTTE -> le driver reste bloqué.
 *                 À relier à SLEEP (pont J2-4 <-> J2-5) ou au 5 V.
 *   J2-6 MS3   -> non piloté        (pull-down interne A4988 -> LOW)
 *   J2-7 MS2   -> relié en dur au 5 V sur le PCB -> HIGH
 *   J2-8 MS1   -> non piloté        (pull-down interne A4988 -> LOW)
 *
 *   => MS1=L, MS2=H, MS3=L : quart de pas (4 micro-pas par pas).
 *   ENABLE n'est pas connecté sur le PCB : pull-down interne -> driver actif.
 *
 * Autres broches utilisées sur la carte (non touchées ici) :
 *   encodeur D2, D3, D4 + GND ; LCD D8 à D13.
 *
 * Option : si tu préfères piloter SLEEP/RESET depuis l'Arduino, relie-les
 * à des broches libres (ex. D5 et A0) et passe DRIVE_SLEEP_RESET à true.
 * ---------------------------------------------------------------
 */

#include <Arduino.h>

// --- Broches ---------------------------------------------------
const uint8_t PIN_DIR = 6;    // J2-2
const uint8_t PIN_STEP = 7;   // J2-3
const bool DRIVE_SLEEP_RESET = false; // SLEEP/RESET non branchés à l'Arduino
const uint8_t PIN_SLEEP = 5;          // utilisé seulement si true
const uint8_t PIN_RESET = A0;         // utilisé seulement si true

// --- Paramètres moteur -----------------------------------------
const uint16_t FULL_STEPS_PER_REV = 200; // moteur 1,8° (NEMA 17 standard)
const uint8_t MICROSTEPS = 4;            // quart de pas (MS2 à HIGH)
const float REVS_PER_SECOND = 0.25f;     // 1 tour toutes les 4 s : lent

const uint32_t STEP_INTERVAL_US =
    (uint32_t)(1000000.0f / (FULL_STEPS_PER_REV * MICROSTEPS * REVS_PER_SECOND));
const uint16_t STEP_PULSE_US = 5; // l'A4988 demande au moins 1 µs

uint32_t lastStepUs = 0;
uint32_t lastReportMs = 0;
uint32_t stepCount = 0;

void setup()
{
  Serial.begin(115200);

  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_STEP, OUTPUT);

  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, HIGH); // sens arbitraire

  if (DRIVE_SLEEP_RESET)
  {
    // Sortie de veille + sortie de reset
    pinMode(PIN_SLEEP, OUTPUT);
    pinMode(PIN_RESET, OUTPUT);
    digitalWrite(PIN_RESET, HIGH);
    digitalWrite(PIN_SLEEP, HIGH);
  }
  delay(2); // l'A4988 demande 1 ms après la sortie de SLEEP

  Serial.println(F("Test moteur A4988"));
  Serial.print(F("Intervalle entre micro-pas (us) : "));
  Serial.println(STEP_INTERVAL_US);
  Serial.println(F("DIR=HIGH. Rotation continue. RESET doit etre ponte a SLEEP ou au 5 V."));
}

void loop()
{
  uint32_t nowUs = micros();
  if (nowUs - lastStepUs >= STEP_INTERVAL_US)
  {
    lastStepUs = nowUs;
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(PIN_STEP, LOW);
    stepCount++;
  }

  uint32_t nowMs = millis();
  if (nowMs - lastReportMs >= 1000)
  {
    lastReportMs = nowMs;
    Serial.print(F("Micro-pas envoyes : "));
    Serial.println(stepCount);
  }
}
