# MacGyver: Code Red Mission

English | [Português (Brasil)](README.pt-BR.md)

A reflex and coordination game built on an Arduino Uno and simulated in Tinkercad, developed as a group project for the Embedded Systems course at SENAI CIMATEC. The player has to "defuse" modules: at each step the LCD shows a command (adjust a potentiometer, change the light, temperature or distance, tilt the sensor or press a button) while the level timer is running.

<!-- To add the demo, put docs/demo.gif in the repo and uncomment the line below -->
<!-- ![Game demo](docs/demo.gif) -->

<!-- To add the simulation, paste the shareable Tinkercad link here -->

## How the game works

| Level | Steps | Time limit | Servo position |
|-------|-------|------------|----------------|
| 1 | 4 | 10 s | 50° |
| 2 | 6 | 15 s | 100° |
| 3 | 8 | 20 s | 150° |

- The **Start** button (D2) starts and restarts the game. Each game draws a new random sequence of modules.
- At each step, the 16x2 LCD shows the command and the remaining time. Examples: `POT1 -> 45%`, `LUZ -> 120`, `TEMP -> 25C`, `DIST -> 100cm`, `INCLINE AGORA`, `APERTE B2`. The on-screen text is in Portuguese.
- A step is cleared when the matching sensor is brought within tolerance of the requested value. The buzzer and the LEDs signal a hit, a completed level and a failure.
- If time runs out, the game ends and the LCD shows `B5 - REINICIAR` (press B5 to restart).
- After the 3 levels, the game shows the total time and keeps the best time of the session.

The modules drawn at each step are: potentiometers, light sensor, temperature, distance, tilt and buttons. In levels 1 and 2 modules do not repeat; in level 3 they can.

## Technical highlight: Timer2 in CTC mode

The level countdown and the buzzer sound run in a **Timer2** interrupt configured in CTC mode to fire every 1 ms (16 MHz with a prescaler of 64 gives 250 kHz, and 250 counts of 4 µs make 1 ms). Because `tone()` also uses Timer2, the buzzer is driven directly inside the interrupt by toggling pin 13. The other timers were already in use (for example, by the `Servo` library).

Buttons use external and pin-change interrupts, so a press is never missed while the game is reading the sensors.

## Hardware

Full parts list in [`docs/lista_de_pecas.csv`](docs/lista_de_pecas.csv) (exported from Tinkercad, in Portuguese).

| Component | Qty |
|-----------|-----|
| Arduino Uno R3 | 1 |
| 250 kΩ potentiometer | 2 |
| TMP36 temperature sensor | 1 |
| Ultrasonic distance sensor (PING) | 1 |
| Tilt sensor | 1 |
| Light sensor (listed as a photodiode in Tinkercad) | 1 |
| Push button | 5 |
| LED (red, green and yellow) | 3 |
| Positional micro servo | 1 |
| 16x2 I2C LCD (PCF8574, address 0x20) | 1 |
| Piezo (buzzer) | 1 |
| Resistors (10 kΩ x7, 330 Ω x2, 150 Ω x1) | 10 |
| Breadboards | 2 |

### Pin map

| Pin | Component | Function |
|-----|-----------|----------|
| A0 | Potentiometer 1 | Analog input |
| A1 | Potentiometer 2 | Analog input |
| A2 | TMP36 | Temperature |
| A3 | Light sensor | Brightness |
| D2 | Start button | Start and restart |
| D3 | Button 4 | Answer |
| D4 | Tilt sensor | Digital input |
| D5 | Ultrasonic sensor | Distance |
| D6 | Servo | Level indicator |
| D7 | Red LED | Signaling |
| D8 | Button 3 | Answer |
| D9 | Button 2 | Answer |
| D10 | Button 1 | Answer |
| D11 | Green LED (hit) | Signaling |
| D12 | Yellow LED (game running) | Signaling |
| D13 | Buzzer | Sound via Timer2 |
| SDA and SCL | I2C LCD | Display |

![Circuit in Tinkercad](docs/circuito.png)

### Schematic

![Schematic, sheet 1](docs/esquematico-1.png)

![Schematic, sheet 2](docs/esquematico-2.png)

The schematic is also available as a [PDF](docs/esquematico.pdf).

## How to run

**In Tinkercad:** open the project, paste the code from the `.ino` file into the code editor and click *Start Simulation*.

**In the Arduino IDE:** open `src/macgyver_codigo_vermelho/macgyver_codigo_vermelho.ino`, install the `LiquidCrystal I2C` library (`Servo` ships with the IDE) and upload it to an Arduino Uno wired according to the pin map.

## Authors

Group project for the Embedded Systems course, SENAI CIMATEC.

- Henri Salarolli Santana ([@intkasako](https://github.com/intkasako))
- Luiz Fernando Cunha ([@Luizinho-Com-Z](https://github.com/Luizinho-Com-Z))

<!-- Add the other group members here -->
