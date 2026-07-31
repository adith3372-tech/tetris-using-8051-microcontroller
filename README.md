# 8051 Microcontroller Tetris

Proteus simulation and Embedded C source code for an 8051-based Tetris game.

## How to Run the Simulation

1. **Compile Source:** Open `tetris.c` in Keil µVision and ensure **Create HEX File** is enabled in Target Options (`Alt + F7` > Output tab). Rebuild the project to generate the `.hex` file.
2. **Open Schematic:** Extract `Tetris simulation.pdsprj.zip` and open the schematic file in Proteus.
3. **Load Hex File:** Double-click the 8051 microcontroller in the schematic and select the generated `.hex` file under **Program File**.
4. **Run:** Press **Play** in Proteus to run the simulation.
