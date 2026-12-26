#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

// if using CPUlator, you should copy+paste contents of the file below instead of using #include
//#include "address_map_niosv.h"
/*******************************************************************************
 * This file provides address values that exist in the DE10-Lite Computer
 * This file also works for DE1-SoC, except change #define DE10LITE to 0
 ******************************************************************************/

#ifndef __SYSTEM_INFO__
#define __SYSTEM_INFO__

#define DE10LITE 0 // change to 0 for CPUlator or DE1-SoC, 1 for DE10-Lite

/* do not change anything after this line */

#if DE10LITE
 #define BOARD				"DE10-Lite"
 #define MAX_X		160
 #define MAX_Y		120
 #define YSHIFT		  8
#else
 #define MAX_X		320
 #define MAX_Y		240
 #define YSHIFT		  9
#endif


/* Memory */
#define SDRAM_BASE			0x00000000
#define SDRAM_END			0x03FFFFFF
#define FPGA_PIXEL_BUF_BASE		0x08000000
#define FPGA_PIXEL_BUF_END		0x0800FFFF
#define FPGA_CHAR_BASE			0x09000000
#define FPGA_CHAR_END			0x09001FFF

/* Devices */
#define LED_BASE			0xFF200000
#define LEDR_BASE			0xFF200000
#define HEX3_HEX0_BASE			0xFF200020
#define HEX5_HEX4_BASE			0xFF200030
#define SW_BASE				0xFF200040
#define KEY_BASE			0xFF200050
#define JP1_BASE			0xFF200060
#define ARDUINO_GPIO			0xFF200100
#define ARDUINO_RESET_N			0xFF200110
#define JTAG_UART_BASE			0xFF201000
#define TIMER_BASE			0xFF202000
#define TIMER_2_BASE			0xFF202020
#define MTIMER_BASE			0xFF202100
#define RGB_RESAMPLER_BASE    		0xFF203010
#define PIXEL_BUF_CTRL_BASE		0xFF203020
#define CHAR_BUF_CTRL_BASE		0xFF203030
#define ADC_BASE			0xFF204000
#define ACCELEROMETER_BASE		0xFF204020

/* Nios V memory-mapped registers */
#define MTIME_BASE             		0xFF202100

#endif

//========================================================================//

typedef uint16_t pixel_t;

typedef struct { //struct for storing coords of a point
	int x;
	int y;
} point_t;

volatile pixel_t *pVGA = (pixel_t *)FPGA_PIXEL_BUF_BASE;
//declare timer to get random numbers
volatile uint32_t *pMTIME = (uint32_t*)MTIME_BASE;
//declare buttons for turning snake
volatile int *pKEY = (int*)KEY_BASE;
//declare hex 0-3 and create loopup table
volatile int *pHEX3_0 = (int*) HEX3_HEX0_BASE;
const uint8_t seg7[10] = {
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111  // 9
};

const pixel_t blk = 0x0000;
const pixel_t wht = 0xffff;
const pixel_t red = 0xf800;
const pixel_t grn = 0x07e0;
const pixel_t blu = 0x001f;

void delay( int N )
{
	for( int i=0; i<N; i++ ) 
		*pVGA; // read volatile memory location to waste time
}

/* STARTER CODE BELOW. FEEL FREE TO DELETE IT AND START OVER */

void drawPixel( int y, int x, pixel_t colour )
{
	*(pVGA + (y<<YSHIFT) + x ) = colour; //does y * 512 (2^9) to get to row y
}

pixel_t makePixel( uint8_t r8, uint8_t g8, uint8_t b8 )
{
	// inputs: 8b of each: red, green, blue
	const uint16_t r5 = (r8 & 0xf8)>>3; // keep 5b red
	const uint16_t g6 = (g8 & 0xfc)>>2; // keep 6b green
	const uint16_t b5 = (b8 & 0xf8)>>3; // keep 5b blue
	return (pixel_t)( (r5<<11) | (g6<<5) | b5 );
}

void rect( int y1, int y2, int x1, int x2, pixel_t c )
{
	for( int y=y1; y<y2; y++ )
		for( int x=x1; x<x2; x++ )
			drawPixel( y, x, c );
}

pixel_t readPixel( int y, int x ) { //returns the colour at that pixel
	return *(pVGA + (y<<YSHIFT) + x );
}

void displayScores(int current_score, int high_score) {
	//high score on hex 1 and current score on hex 0, can also use + instead of |
	*pHEX3_0 = (seg7[high_score] << 8) | seg7[current_score];	
}

int main()
{
	int high_score = 0;
	
	while(1) {
		//pixel_t colour;
		const int half_y = MAX_Y/2;
		const int half_x = MAX_X/2;
		const int border = 5;
		int timeStep = 500000;
		int direction = 0; //up = 0, right = 1, down = 2, left = 3
		int prev_key0 = 0;
		int prev_key1 = 0;
		int curr_score = 0;
		//bool
		int snake_length = 1;
		int growth = 1;
		int food_growth = 0;
		int food = 0;
		int food_present = 0;
		printf( "start\n" );

		rect( 0, MAX_Y, 0, MAX_X, wht );
		rect( border, MAX_Y - border, border, MAX_X - border, blk);
		rect( 50, 67, 67, 78, wht);

		point_t headPosition = { half_x, half_y - 1};
		point_t tailPosition = { half_x, half_y };

		while((readPixel(headPosition.y, headPosition.x) == blk ||
			   readPixel(headPosition.y, headPosition.x) == grn) && 
			   curr_score < 9) {
			
			//generate food in random location
			if(food_present == 0) {
				srand(*pMTIME); //generate random coords for food pellet
				int rand_x = (rand() % MAX_X);
				int rand_y = (rand() % MAX_Y);

				while(readPixel(rand_y, rand_x) != blk) { //check that food goes to black pixel
					rand_x = (rand() % MAX_X) + 1;
					rand_y = (rand() % MAX_Y) + 1;	
				}
				drawPixel(rand_y, rand_x, grn);
				food_present = 1;
			}
			
			//check if you ate food
			if(readPixel(headPosition.y, headPosition.x) == grn) { //check if it ate food
				food = 1;
				food_present = 0;
				curr_score++;
				timeStep = timeStep * 0.9; //increase speed
			}

			//code for the snake's 3 different states (starting growth, normal, ate food)
			
			if(snake_length <= 10) { //starting growth to length of 10
				drawPixel(headPosition.y, headPosition.x, red);
				snake_length++;	
			}
			else if(snake_length > 10 && !food) { //grow length by 1 each 2 timesteps
				if(growth) {
					drawPixel(headPosition.y, headPosition.x, red);
					snake_length++;	
					growth = 0;
				}
				else if(!growth) {
					drawPixel(headPosition.y, headPosition.x, red);
					//change tail pixel to next red one and remove its tip
					drawPixel(tailPosition.y, tailPosition.x, blk);
					if(readPixel(tailPosition.y - 1, tailPosition.x) == red) {
						tailPosition.y--;
					}
					else if(readPixel(tailPosition.y, tailPosition.x + 1) == red) {
						drawPixel(tailPosition.y, tailPosition.x, blk);
						tailPosition.x++;
					}
					else if(readPixel(tailPosition.y + 1, tailPosition.x) == red) {
						tailPosition.y++;
					}
					else if(readPixel(tailPosition.y, tailPosition.x - 1) == red) {
						tailPosition.x--;
					}
					growth = 1;
				}
			}
			else if(snake_length > 10 && food) { //1 pixel per timestep for 10 * score timesteps
				drawPixel(headPosition.y, headPosition.x, red);
				snake_length++;	

				food_growth++;

				if(food_growth > 10 * curr_score) { //exit if statement once food_growth reaches 10 * score
					food = 0;
					food_growth = 0;
				}

			}	

			int curr_key0 = (pKEY[0] & 0x1);        // Bit 0 -> KEY0
			int pressed0 = curr_key0 & !prev_key0; //pressed now, but not last loop

			int curr_key1 = (pKEY[0] & 0x2) >> 1;   // Bit 1 -> KEY1 (shifted to 0 or 1)
			int pressed1 = curr_key1 & !prev_key1; //pressed now, but not last loop

			if(pressed0) { //if KEY[0] pressed 
				direction = (direction + 1) % 4; //move CW
				prev_key0 = 1;
			}
			else if(pressed1) { //if KEY[1] pressed
				direction = (direction + 3) % 4; //move CCW
				prev_key1 = 1;
			}
			prev_key0 = curr_key0;
			prev_key1 = curr_key1;

			switch(direction) { //check which direction snake is moving
				case 0: //up
					headPosition.y--;
					break;
				case 1: //right
					headPosition.x++;
					break;
				case 2: //down
					headPosition.y++;
					break;
				case 3: //right
					headPosition.x--;
					break;
			}		

			//display curr score, high score, and win
			if (curr_score > high_score) {
				high_score = curr_score;
			}
			displayScores(curr_score, high_score);

			delay(timeStep);
		}
		//end of round results
		if (curr_score >= 9) {
        	rect(0, MAX_Y, 0, MAX_X, grn); // win screen
		} 
		else {
			rect(0, MAX_Y, 0, MAX_X, red); // lose screen
		}
		delay(timeStep * 20); // pause so player sees win/death screen before reset

	}
	rect( 0, MAX_Y, 0, MAX_X, red );

}



	
