# Lost---text---game
'Lost' a text-based game to find a missing person in town

A text-based mystery game that runs on an STM32 Nucleo-F334R8. The board runs all the game logic, and the PC only shows text and sends keystrokes through the ST-LINK virtual COM port.

**Version:** v1.0 (branch: main)

## Requirements
- STM32 Nucleo-F334R8 and a USB cable that carries data
- STM32CubeIDE
- A serial terminal (PuTTY or Tera Term)

## How to run
1. In STM32CubeIDE, choose File > Import > General > Existing Projects into Workspace and select this folder.
2. Build with Project > Build Project.
3. Plug in the board and click Run to flash it.
4. Open a serial terminal (PuTTY or Tera Term) on the "STMicroelectronics STLink Virtual COM Port" with 115200 baud, 8 data bits, no parity, 1 stop bit.
5. Press the black reset button and play.

## How to play
Enter a name, choose Easy (3 lives) or Hard (1 life), and pick numbered options. Solve the puzzles in Dan's bedroom and the diner to get the key and the locker code, which unlock the train lockers.

## Code layout
- `Core/Src/main.c` - game logic in C
- `Core/Src/game_asm.s` - assembly helpers (`str_to_lower`, `str_to_upper`, `has_items`)

## Author
Carson Howard
