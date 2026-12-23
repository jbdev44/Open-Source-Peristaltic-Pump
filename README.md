# Open-Source-Peristaltic-Pump

[Français](#français) · [English](#english)

Fork of the iGEM Aachen 2017 peristaltic pump
([iGEM-Aachen/Open-Source-Peristaltic-Pump](https://github.com/iGEM-Aachen/Open-Source-Peristaltic-Pump),
[Instructables](https://www.instructables.com/Open-Source-Peristaltic-Pump/),
[Thingiverse 2619479](https://www.thingiverse.com/thing:2619479)), with a fixed firmware,
test sketches and a KiCad board.

---

## Français

### Contenu du dépôt

| Dossier / fichier | Rôle |
|---|---|
| `firmware_pompe/firmware_pompe.ino` | **Firmware de la pompe (v2)**, à ouvrir dans l'IDE Arduino |
| `platformio/` | Le même firmware en projet PlatformIO (`src/main.cpp`) |
| `tests/test_moteur/` | Rotation lente et continue du moteur, sans LCD ni encodeur, et `MESURES.md` (mesures au multimètre) |
| `tests/test_lcd/` | Affiche un texte sur les 2 lignes du LCD |
| `tests/test_broches_lcd/` | Met une broche du LCD à 5 V à la fois, pour vérifier les fils au multimètre |
| `tests/test_encodeur/` | Affiche l'état brut de l'encodeur dans le moniteur série (115200 bauds) |
| `hardware/kicad/` | Schéma et PCB KiCad 9 (carte A4988 + connecteurs) |
| `stl/` | Emplacement des pièces à imprimer en 3D (dossier vide) : [télécharger les STL sur Thingiverse](https://www.thingiverse.com/thing:2619479) |
| `Peristaltic_Pump_Software_v1.0*.ino` | Firmware original iGEM Aachen, conservé pour référence |

### Matériel

- Arduino Uno
- Driver de moteur pas à pas **Pololu A4988**
- Moteur pas à pas NEMA 17 (200 pas/tour)
- Écran LCD 16x2 parallèle (HD44780), potentiomètre de contraste 10 kΩ
- Encodeur rotatif avec bouton poussoir
- Alimentation 12 V pour le moteur (VMOT entre 8 et 35 V)

### Branchements

**Driver A4988, connecteur J2 du PCB → Arduino**

| J2 | Signal A4988 | Arduino | Remarque |
|---|---|---|---|
| 1 | GND | GND | masse commune obligatoire |
| 2 | DIR | **D6** | |
| 3 | STEP | **D7** | |
| 4 | SLEEP | — | ponté à RESET sur le PCB v2, tiré à 5 V par la carte Pololu |
| 5 | RESET | — | ponté à SLEEP (sinon il flotte et le moteur reste bloqué) |
| 6 | MS3 | — | non connecté (pull-down : 0) |
| 7 | MS2 | — | relié au 5 V sur le PCB ; **ne pas le brancher sur une broche Arduino** |
| 8 | MS1 | — | non connecté (pull-down : 0) |

MS1 = 0, MS2 = 1, MS3 = 0 : quart de pas, soit 800 micro-pas par tour.
ENABLE n'est pas connecté : le driver est toujours actif.

**Moteur, connecteur J5** : une bobine sur J5-1/J5-2 (1B/1A), l'autre sur J5-3/J5-4 (2A/2B).
Pour trouver les paires, mesurer la résistance entre les fils du moteur : quelques ohms dans une même bobine,
l'infini entre deux bobines. Si le moteur fait des allers-retours sans tourner, les bobines sont mal appairées :
échanger les deux fils du milieu. **Ne jamais brancher ou débrancher le moteur sous tension.**

**Écran LCD 16x2**

| Broche LCD | Signal | Arduino |
|---|---|---|
| 1 | VSS | GND |
| 2 | VDD | 5 V |
| 3 | V0 (contraste) | curseur du potentiomètre 10 kΩ |
| 4 | RS | **D13** |
| 5 | RW | GND |
| 6 | E | **D12** |
| 7 à 10 | D0 à D3 | non connectées (mode 4 bits) |
| 11 à 14 | D4 à D7 | **D8, D9, D10, D11** |
| 15 / 16 | rétroéclairage A / K | 5 V (via environ 220 Ω) / GND |

**Encodeur rotatif**

| Encodeur | Arduino |
|---|---|
| voie A (CLK) | **D2** |
| voie B (DT) | **D4** |
| bouton (SW) | **D3** |
| commun | GND (et `+` sur 5 V pour un module à 5 broches) |

Si le menu défile à l'envers, échanger `ENCODER_PIN_A` et `ENCODER_PIN_B` dans le firmware.

**Réglage du courant (Vref)** : `Imax = Vref / (8 × Rs)`, avec Rs = 0,068 Ω sur les cartes Pololu récentes
(environ 0,54 V pour 1 A). Commencer vers 70 % du courant nominal du moteur.

### Installation du firmware

**IDE Arduino**
1. Installer les bibliothèques **TimerOne** (Paul Stoffregen, depuis le gestionnaire de bibliothèques) et
   **ClickEncoder** ([0xPIT/encoder](https://github.com/0xPIT/encoder), via *Croquis > Inclure une bibliothèque > Ajouter la bibliothèque .ZIP*).
2. Ouvrir `firmware_pompe/firmware_pompe.ino`, carte **Arduino Uno**, puis téléverser.

**PlatformIO** : `cd platformio && pio run -t upload` (les bibliothèques s'installent toutes seules).

Si le téléversement échoue avec `not in sync`, débrancher ce qui est sur D0/D1, fermer le moniteur série,
vérifier la carte et le port, ou appuyer sur RESET au début du téléversement.

### Utilisation

Tourner l'encodeur pour déplacer la flèche `→`, cliquer pour entrer dans un réglage ou en sortir.
En réglage d'une valeur, une rotation rapide avance de 10 en 10, un double clic ajoute 10 % de la plage,
un appui long remet à zéro.

| Menu | Rôle |
|---|---|
| Start / Stop | Lance la pompe ; la ligne affiche « Stop » pendant la marche, un clic l'arrête |
| Volume | Volume à distribuer en mode Dose |
| Unite V | Unité du volume : mL, uL ou tours |
| Debit | Vitesse : mL/min, uL/min ou rpm |
| Unite D | Unité du débit |
| Sens | Horaire ou anti-horaire |
| Mode | **Dose** (s'arrête après le volume), **Pompe** (continu), **Calib.** (30 tours en 30 s) |
| Calib. | Volume mesuré pendant la calibration (mL pour 30 tours) |
| Sauver | Enregistre les réglages en EEPROM |
| Ctrl USB | Pilotage par le port série (9600 bauds), voir le firmware d'origine |

**Calibration** : choisir le mode *Calib.*, lancer avec *Start*, peser ou mesurer le liquide pompé,
entrer ce volume dans *Calib.*, puis *Sauver*. Tant que ce n'est pas fait, le firmware suppose 5.000 mL pour 30 tours.

### Fonctionnement du code

- `setup()` : configure STEP/DIR, construit le menu (10 éléments), relit l'EEPROM (valeurs bornées,
  valeurs par défaut si elle est vierge), démarre le Timer1 à 1 kHz et initialise le LCD.
- `timerIsr()` (toutes les 1 ms) : sert le bouton via ClickEncoder et décode la rotation de l'encodeur
  avec une table de transitions. Un cran est compté au retour à la position de repos, ce qui filtre les rebonds.
- `loop()` : gère le bouton (entrer ou sortir d'un menu, Start/Stop), la navigation, puis, si une action
  est en cours, envoie **un pas moteur par tour de boucle** (`pump()` ou `dose()`).
- `steps_calc()` / `delay_us_calc()` : convertissent volume et débit en nombre de pas et en demi-période
  entre deux impulsions STEP, à partir de la calibration (mL pour 30 tours) et du quart de pas (800 pas/tour).
- `wait_us()` : attente longue précise ; la demi-période minimale est de 300 µs (environ 125 tr/min au maximum).
- `update_lcd()` / `print_menu_item()` : affichent deux éléments du menu, la flèche sur la ligne sélectionnée.

### Changements par rapport à l'original

Voir l'en-tête de `firmware_pompe.ino`. En résumé : division par zéro quand l'EEPROM était vierge (le moteur ne tournait pas),
débordement des temporisations aux vitesses lentes, brochage réel de l'encodeur, menu en français avec flèche,
Start/Stop, sens de rotation corrigé.

### PCB (KiCad)

`hardware/kicad/` contient le schéma et le PCB de la carte A4988. Dans la **v2**, RESET est ponté à SLEEP
(fil dans le schéma, piste sur la couche B.Cu du PCB), et le schéma porte une note avec le câblage complet vers l'Arduino.
Après ouverture dans KiCad, lancer un DRC avant de commander la carte. Le LCD et l'encodeur ne sont pas sur le PCB :
ils sont câblés directement sur l'Arduino.

---

## English

### Repository contents

| Folder / file | Purpose |
|---|---|
| `firmware_pompe/firmware_pompe.ino` | **Pump firmware (v2)**, open it in the Arduino IDE |
| `platformio/` | Same firmware as a PlatformIO project (`src/main.cpp`) |
| `tests/test_moteur/` | Slow continuous motor rotation, no LCD or encoder, plus `MESURES.md` (multimeter checklist, French) |
| `tests/test_lcd/` | Prints a line of text on each LCD row |
| `tests/test_broches_lcd/` | Drives one LCD pin at a time to 5 V, to check the wires with a multimeter |
| `tests/test_encodeur/` | Prints raw encoder states on the serial monitor (115200 baud) |
| `hardware/kicad/` | KiCad 9 schematic and PCB (A4988 carrier + connectors) |
| `stl/` | Location for the 3D-printed parts (empty folder): [download the STL files from Thingiverse](https://www.thingiverse.com/thing:2619479) |
| `Peristaltic_Pump_Software_v1.0*.ino` | Original iGEM Aachen firmware, kept for reference |

### Hardware

Arduino Uno, **Pololu A4988** stepper driver, NEMA 17 stepper (200 steps/rev), 16x2 parallel LCD (HD44780)
with a 10 kΩ contrast pot, rotary encoder with push button, 12 V motor supply (VMOT 8 to 35 V).

### Wiring

**A4988 driver, PCB connector J2 → Arduino**

| J2 | A4988 signal | Arduino | Note |
|---|---|---|---|
| 1 | GND | GND | common ground required |
| 2 | DIR | **D6** | |
| 3 | STEP | **D7** | |
| 4 | SLEEP | — | bridged to RESET on PCB v2, pulled up to 5 V by the Pololu board |
| 5 | RESET | — | bridged to SLEEP (if it floats, the motor never moves) |
| 6 | MS3 | — | not connected (pull-down: 0) |
| 7 | MS2 | — | tied to 5 V on the PCB; **do not connect to an Arduino pin** |
| 8 | MS1 | — | not connected (pull-down: 0) |

MS1 = 0, MS2 = 1, MS3 = 0 means quarter stepping, 800 microsteps per revolution. ENABLE is not connected, so the driver is always enabled.

**Motor, connector J5**: one coil on J5-1/J5-2 (1B/1A), the other on J5-3/J5-4 (2A/2B). Find the pairs with an ohmmeter:
a few ohms within a coil, open circuit between coils. If the motor jitters back and forth, the coils are mixed up:
swap the two middle wires. **Never plug or unplug the motor while powered.**

**16x2 LCD**

| LCD pin | Signal | Arduino |
|---|---|---|
| 1 | VSS | GND |
| 2 | VDD | 5 V |
| 3 | V0 (contrast) | 10 kΩ pot wiper |
| 4 | RS | **D13** |
| 5 | RW | GND |
| 6 | E | **D12** |
| 7 to 10 | D0 to D3 | not connected (4-bit mode) |
| 11 to 14 | D4 to D7 | **D8, D9, D10, D11** |
| 15 / 16 | backlight A / K | 5 V (through about 220 Ω) / GND |

**Rotary encoder**

| Encoder | Arduino |
|---|---|
| channel A (CLK) | **D2** |
| channel B (DT) | **D4** |
| button (SW) | **D3** |
| common | GND (and `+` to 5 V on a 5-pin module) |

If the menu scrolls the wrong way, swap `ENCODER_PIN_A` and `ENCODER_PIN_B` in the firmware.

**Current limit (Vref)**: `Imax = Vref / (8 × Rs)`, with Rs = 0.068 Ω on recent Pololu boards
(about 0.54 V for 1 A). Start around 70 % of the motor's rated current.

### Installing the firmware

**Arduino IDE**
1. Install **TimerOne** (Paul Stoffregen, from the Library Manager) and **ClickEncoder**
   ([0xPIT/encoder](https://github.com/0xPIT/encoder), via *Sketch > Include Library > Add .ZIP Library*).
2. Open `firmware_pompe/firmware_pompe.ino`, select **Arduino Uno**, and upload.

**PlatformIO**: `cd platformio && pio run -t upload` (libraries install automatically).

If the upload fails with `not in sync`, disconnect anything on D0/D1, close the serial monitor,
check the board and port, or press RESET as the upload starts.

### Usage

Turn the encoder to move the `→` arrow; click to enter or leave a setting. While editing a value, turning fast
steps by 10, a double click adds 10 % of the range, and a long press resets it to zero.
The menu labels are in French:

| Menu | Meaning |
|---|---|
| Start / Stop | Starts the pump; the row shows "Stop" while running, click again to stop |
| Volume | Volume to dispense in Dose mode |
| Unite V | Volume unit: mL, uL or revolutions |
| Debit | Flow rate: mL/min, uL/min or rpm |
| Unite D | Flow-rate unit |
| Sens | Direction: Horaire (clockwise) or Anti-hor. (counter-clockwise) |
| Mode | **Dose** (stops after the volume), **Pompe** (continuous), **Calib.** (30 revolutions in 30 s) |
| Calib. | Volume measured during calibration (mL per 30 revolutions) |
| Sauver | Saves the settings to EEPROM |
| Ctrl USB | Serial control (9600 baud), see the original firmware |

**Calibration**: select mode *Calib.*, press *Start*, weigh or measure the pumped liquid, enter that volume
in *Calib.*, then *Sauver*. Until you do, the firmware assumes 5.000 mL per 30 revolutions.

### How the code works

- `setup()`: configures STEP/DIR, builds the 10-item menu, reads the EEPROM (values bounded, defaults when blank),
  starts Timer1 at 1 kHz and initializes the LCD.
- `timerIsr()` (every 1 ms): services the button through ClickEncoder and decodes encoder rotation with a
  transition table. A detent counts when the encoder returns to rest, which filters contact bounce.
- `loop()`: handles the button (enter or leave a menu, Start/Stop) and navigation; while an action runs it sends
  **one motor step per loop iteration** (`pump()` or `dose()`).
- `steps_calc()` / `delay_us_calc()`: convert volume and flow rate into a step count and a STEP half-period,
  from the calibration (mL per 30 revolutions) and quarter stepping (800 steps/rev).
- `wait_us()`: accurate long delay; the minimum half-period is 300 µs (about 125 rpm maximum).
- `update_lcd()` / `print_menu_item()`: show two menu items, with the arrow on the selected row.

### Changes from the original

See the header of `firmware_pompe.ino`. In short: a division by zero with a blank EEPROM (the motor never turned),
delay overflow at slow speeds, the actual encoder pinout, a French menu with an arrow, Start/Stop,
and a corrected rotation direction.

### PCB (KiCad)

`hardware/kicad/` holds the schematic and PCB of the A4988 carrier. In **v2**, RESET is bridged to SLEEP
(a wire in the schematic, a B.Cu track on the PCB), and the schematic carries a note with the full wiring to the Arduino.
Run a DRC in KiCad before ordering boards. The LCD and encoder are not on the PCB; they are wired directly to the Arduino.

---

Original design: iGEM Aachen 2017. Required libraries:
[ClickEncoder](https://github.com/0xPIT/encoder), [TimerOne](https://github.com/PaulStoffregen/TimerOne).
