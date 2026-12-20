# Checklist de mesures avant / pendant le test moteur

Multimètre requis. Les numéros de broches J2, J3, J5 viennent du PCB KiCad
(`electronic file/pompePerilistique`).

> ⚠️ Ne jamais brancher ni débrancher le moteur quand VMOT est alimenté :
> ça peut détruire l'A4988.

## 1. Hors tension

- [ ] **Paires de bobines du moteur** (ohmmètre, entre les 4 fils du moteur) :
  deux paires doivent donner quelques ohms (typiquement 1 à 5 Ω pour un NEMA 17),
  et l'infini entre deux fils de paires différentes.
- [ ] **Câblage J5** : une paire sur J5-1 (1B) et J5-2 (1A), l'autre sur
  J5-3 (2A) et J5-4 (2B). Une bobine "à cheval" sur 1A/2A = le moteur vibre
  sans tourner.
- [ ] **Pas de court-circuit** entre VMOT et GND, et entre 5 V et GND.
- [ ] **Condensateur 100 µF** bien monté entre VMOT et GND, polarité respectée.

## 2. Sous tension, sketch `test_moteur` téléversé

- [ ] **VMOT** entre la broche VMOT de l'A4988 et GND : **8 à 35 V**
  (12 V attendu). En dessous de 8 V, l'A4988 ne pilote pas le moteur.
  Noter d'où vient VMOT : le PCB n'a pas de connecteur 12 V dédié
  (J3 = 5V / VMOT / cathode de D1).
- [ ] **VDD** (logique) sur l'A4988 : environ **5 V**.
- [ ] **Pont RESET–SLEEP** : RESET (J2-5) n'est branché nulle part, il faut
  le relier à SLEEP (J2-4) ou au 5 V **avant** de mettre sous tension.
- [ ] **SLEEP** (J2-4) : **5 V** (tirage à HIGH sur le module Pololu).
- [ ] **RESET** (J2-5) : **5 V** une fois ponté. S'il flotte, le driver ne fait rien.
- [ ] **MS2** (J2-7) : 5 V ; **MS1** (J2-8) et **MS3** (J2-6) : 0 V
  (donc quart de pas).
- [ ] **ENABLE** : 0 V ou flottant (il n'est pas connecté sur le PCB, la
  résistance de tirage interne le met à LOW, donc le driver est actif).
- [ ] **STEP** (J2-3) : impulsions de 5 µs toutes les 5 ms. Un multimètre en DC
  lit presque 0 V, c'est normal ; pour voir le signal, il faut un oscilloscope
  ou une LED avec résistance en série.
- [ ] **GND commun** : la masse de l'Arduino, la masse 12 V et la masse de
  l'A4988 doivent être reliées.

## 3. Vref (réglage du courant)

Mesurer entre le curseur du potentiomètre de l'A4988 (ou la via Vref) et GND,
VMOT branché.

Formule Pololu : `Imax = Vref / (8 × Rs)`

| Version du module Pololu | Rs     | Vref pour 1 A |
|---|---|---|
| Récente (R068 sérigraphié près des résistances de mesure) | 0,068 Ω | 0,54 V |
| Ancienne (R050) | 0,050 Ω | 0,40 V |

- [ ] Lire le courant nominal du moteur sur sa fiche technique ; commencer
  vers **70 %** de ce courant.
- [ ] **Vref = 0 V** ou presque → le moteur ne recevra aucun courant :
  tourner le potentiomètre dans le sens horaire.

## 4. Si le moteur ne tourne toujours pas

| Symptôme | Cause probable |
|---|---|
| Rien, pas de couple à l'arrêt | RESET ou SLEEP pas à 5 V, VMOT absent, Vref à 0 |
| Le moteur se bloque (il résiste à la main) mais ne tourne pas | Pas d'impulsions STEP (mauvaise broche, GND non commun) |
| Le moteur vibre / grogne | Paires de bobines inversées sur J5, ou Vref trop bas |
| L'A4988 chauffe très vite | Vref trop haut, ajouter un dissipateur ou baisser Vref |
