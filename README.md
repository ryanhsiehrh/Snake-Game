# RISC-V Snake Game (Embedded C)

A bare-metal Snake game written in C for a Nios V (RISC-V RV32) computer system, driving a VGA pixel buffer, push buttons, hardware timer (`MTIME`), and 7-segment displays. Runs on DE10-Lite / DE1-SoC FPGA hardware or in [CPUlator](http://cpulator.01xz.net). Built as a UBC course lab.

## Features
- **VGA Rendering & Collision:** Direct memory-mapped reads/writes to the VGA pixel buffer for the white border, fixed obstacle, red snake body, and green food pellets.
- **Snake Growth & Speed Scaling:**
  - Starts as a single pixel and grows by 1 pixel/timestep until reaching length 10.
  - Grows by 1 pixel every 2 timesteps during normal movement.
  - Eating a pellet increments the score (`P`), adds `10P` pixels of rapid growth (1 pixel/timestep), and reduces the timestep delay.
- **Random Food Spawning:** Uses the Nios V `MTIME` register to seed `rand()` and places green pellets on open black pixels inside the arena.
- **Controls & Edge Detection:** `KEY0` turns the snake clockwise (right) and `KEY1` turns it counter-clockwise (left) using rising-edge detection so holding a button only registers one turn.
- **7-Segment Displays:** Tracks and displays the current score on `HEX0` and the session high score on `HEX1`.
- **Win/Loss & Reset:** Reach a score of 9 to fill the screen green (win); hitting a border, obstacle, or yourself fills the screen red (loss). Automatically restarts after a short delay.

## Hardware / Platform Toggle
In `address_map_niosv.h` (or at the top of `vga.c` for single-file CPUlator builds):
- `#define DE10LITE 1` — DE10-Lite (`160×120` VGA)
- `#define DE10LITE 0` — DE1-SoC or CPUlator (`320×240` VGA)

## Running the Project

### On FPGA Hardware (Nios V Command Shell)
1. Program the board and start the GDB server (use `make DE1-SoC` if on a DE1-SoC):
   ```bash
   make DE10-Lite
   make GDB_SERVER
