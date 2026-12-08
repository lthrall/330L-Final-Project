/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c  LAB6
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_host.h"
#include "seg7.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "tmpl.h"
#include <string.h>
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */



/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

I2S_HandleTypeDef hi2s3;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim7;

/* USER CODE BEGIN PV */
int DelayValue = 50;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM7_Init(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */
//void Play_Note(int note,int size,int tempo,int space);
//extern void Seven_Segment_Digit (unsigned char digit, unsigned char hex_char, unsigned char dot);
//extern void Seven_Segment(unsigned int HexValue);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// Coordinate helper function, row 0 -> 6 = top, up left, up right, middle, low left, low right, bottom
static unsigned char *segment_ptr (map *m, int row, int col) {
	switch (row) {
		case 0: return &m->horizontal[0][col];
		case 1: return &m->vertical[0][2*col];
		case 2: return &m->vertical[0][2*col + 1];
		case 3: return &m->horizontal[1][col];
		case 4: return &m->vertical[1][2*col];
		case 5: return &m->vertical[1][2*col + 1];
		default: return &m->horizontal[2][col];
	}
}

// Segment mask for rows in the same order as above
static const unsigned char row_mask[7] =
{
	SEG7_TOP, SEG7_TOP_LEFT, SEG7_TOP_RIGHT, SEG7_MIDDLE,
	SEG7_BOTTOM_LEFT, SEG7_BOTTOM_RIGHT, SEG7_BOTTOM,
};

// Convert glyph to active-high for draw_board
static unsigned char glyph (char c) {
	return ~_7SEG_ASCII[(unsigned char)c] & 0x7F;
}


char ramp = 0;
char RED_BRT = 0;
char GREEN_BRT = 0;
char BLUE_BRT = 0;
char RED_STEP = 1;
char GREEN_STEP = 2;
char BLUE_STEP = 3;
char DIM_Enable = 0;
char Music_ON = 0;
int TONE = 0;
int COUNT = 0;
int INDEX = 0;
int Note = 0;
int Save_Note = 0;
int Vibrato_Depth = 1;
int Vibrato_Rate = 40;
int Vibrato_Count = 0;
char Animate_On = 0;
char Message_Length = 0;
char *Message_Pointer;
char *Save_Pointer;
int Delay_msec = 0;
int Delay_counter = 0;

int CRC_Tx = 0x1df78869;
int CRC_Rx = 0;

//Sound Effects

// Title Song
static const Music title_song[] =
{
		{ rest        , whole  ,  1829,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , whole  ,   835,  10, 0 },
		{ G4          , whole  ,   116,  10, 0 },
		{ rest        , whole  ,   184,   0, 0 },
		{ D5          , whole  ,   297,  10, 0 },
		{ rest        , whole  ,  2458,   0, 0 },
		{ D3          , _8th   ,  2087,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ Fs4_Gb4     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ Ds4_Eb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   158,   0, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   160,   0, 0 },
		{ As3_Bb3     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   161,   0, 0 },
		{ D4          , whole  ,   105,  10, 0 },
		{ rest        , whole  ,   165,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ A4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Fs4_Gb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,    78,  10, 0 },
		{ C5          , whole  ,    79,  10, 0 },
		{ As4_Bb4     , whole  ,    86,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ F3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , quarter,  2087,  10, 0 },
		{ D4          , _8th   ,  2087,  10, 0 },
		{ F4          , whole  ,   243,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   158,   0, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   161,   0, 0 },
		{ D4          , whole  ,   105,  10, 0 },
		{ rest        , whole  ,   165,   0, 0 },
		{ G4          , whole  ,   281,  10, 0 },
		{ As3_Bb3     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ A4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Fs4_Gb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,    78,  10, 0 },
		{ C5          , whole  ,    79,  10, 0 },
		{ As4_Bb4     , whole  ,    86,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ F3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , quarter,  2087,  10, 0 },
		{ D4          , _8th   ,  2087,  10, 0 },
		{ F4          , whole  ,   243,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ B3          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ B3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds5_Eb5     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F5          , _8th   ,  2087,  10, 0 },
		{ Ds5_Eb5     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Gs4_Ab4     , _8th   ,  2087,  10, 0 },
		{ Ds5_Eb5     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As3_Bb3     , _8th   ,  2087,  10, 0 },
		{ G4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds5_Eb5     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F5          , whole  ,   244,  10, 0 },
		{ Ds5_Eb5     , whole  ,    78,  10, 0 },
		{ F5          , whole  ,    79,  10, 0 },
		{ Ds5_Eb5     , whole  ,    83,  10, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , whole  ,   117,  10, 0 },
		{ D5          , whole  ,    95,  10, 0 },
		{ C5          , whole  ,    50,  10, 0 },
		{ D4          , whole  ,    50,  10, 0 },
		{ D5          , whole  ,    95,  10, 0 },
		{ C5          , whole  ,   100,  10, 0 },
		{ As4_Bb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Cs5_Db5     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ Ds4_Eb4     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E5          , _8th   ,  2087,  10, 0 },
		{ Cs4_Db4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G5          , whole  ,   108,  10, 0 },
		{ Fs5_Gb5     , _32nd  ,  2087,  10, 0 },
		{ G5          , _32nd  ,  2087,  10, 0 },
		{ Fs5_Gb5     , _8th   ,  2087,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ Fs4_Gb4     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ Ds4_Eb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ A4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Fs4_Gb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,    78,  10, 0 },
		{ C5          , whole  ,    79,  10, 0 },
		{ As4_Bb4     , whole  ,    86,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ F3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , quarter,  2087,  10, 0 },
		{ D4          , _8th   ,  2087,  10, 0 },
		{ F4          , whole  ,   243,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   158,   0, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   161,   0, 0 },
		{ D4          , whole  ,   105,  10, 0 },
		{ rest        , whole  ,   165,   0, 0 },
		{ G4          , whole  ,   281,  10, 0 },
		{ As3_Bb3     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ A4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Fs4_Gb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,    78,  10, 0 },
		{ C5          , whole  ,    79,  10, 0 },
		{ As4_Bb4     , whole  ,    86,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ As4_Bb4     , _8th   ,  2087,  10, 0 },
		{ C5          , whole  ,   146,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ F3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , quarter,  2087,  10, 0 },
		{ D4          , _8th   ,  2087,  10, 0 },
		{ F4          , whole  ,   243,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ B3          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ B3          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds5_Eb5     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F5          , _8th   ,  2087,  10, 0 },
		{ Ds5_Eb5     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As4_Bb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Gs4_Ab4     , _8th   ,  2087,  10, 0 },
		{ Ds5_Eb5     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ G3          , _8th   ,  2087,  10, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As3_Bb3     , _8th   ,  2087,  10, 0 },
		{ G4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ C4          , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds4_Eb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Ds5_Eb5     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ F5          , whole  ,   244,  10, 0 },
		{ Ds5_Eb5     , whole  ,    78,  10, 0 },
		{ F5          , whole  ,    79,  10, 0 },
		{ Ds5_Eb5     , whole  ,    83,  10, 0 },
		{ D5          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ C5          , whole  ,   117,  10, 0 },
		{ D5          , whole  ,    95,  10, 0 },
		{ C5          , whole  ,    50,  10, 0 },
		{ D4          , whole  ,    50,  10, 0 },
		{ D5          , whole  ,    95,  10, 0 },
		{ C5          , whole  ,   100,  10, 0 },
		{ As4_Bb4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , _8th   ,  2087,  10, 0 },
		{ D4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ Cs5_Db5     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D5          , whole  ,   101,  10, 0 },
		{ rest        , whole  ,   159,   0, 0 },
		{ Ds5_Eb5     , _8th   ,  2087,  10, 0 },
		{ Ds4_Eb4     , whole  ,   102,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C5          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E5          , _8th   ,  2087,  10, 0 },
		{ Cs4_Db4     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ E4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ G5          , whole  ,   108,  10, 0 },
		{ Fs5_Gb5     , _32nd  ,  2087,  10, 0 },
		{ G5          , _32nd  ,  2087,  10, 0 },
		{ Fs5_Gb5     , _8th   ,  2087,  10, 0 },
		{ G4          , _8th   ,  2087,  10, 0 },
		{ Fs4_Gb4     , whole  ,   145,  10, 0 },
		{ rest        , whole  ,   113,   0, 0 },
		{ Ds4_Eb4     , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ D4          , whole  ,   103,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ C4          , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 0 },
		{ As3_Bb3     , whole  ,   100,  10, 0 },
		{ rest        , whole  ,   157,   0, 1 }, // end
};

// Boat placed
const Music sfx_select[] =
{
	{ C5,   _32nd,   1000, 5, 0 },
	{ G5,   _16th,   1000, 5, 0 },
	{ rest, quarter, 1000, 0, 1 },
};

// Shot fired
const Music sfx_fire[] =
{
	{ C4,   _32nd,   1000, 0, 0 },
	{ E4,   _32nd,   1000, 0, 0 },
	{ G4,   _32nd,   1000, 0, 0 },
	{ C5,   _32nd,   1000, 0, 0 },
	{ E5,   _32nd,   1000, 0, 0 },
	{ rest, quarter, 1000, 0, 1 },
};

// Shot miss
const Music sfx_miss[] =
{
	{ C6,   _32nd,   1000, 0, 0 },
	{ A5,   _32nd,   1000, 0, 0 },
	{ F5,   _32nd,   1000, 0, 0 },
	{ D5,   _32nd,   1000, 0, 0 },
	{ A4,   _32nd,   1000, 0, 0 },
	{ rest, _32nd,   1000, 0, 0 },
	{ E4,   _16th,   1000, 20, 0 },
	{ rest, quarter, 1000, 0, 1 },
};

// Ship hit
const Music sfx_hit[] =
{
	{ C3,       _32nd,   1000, 0, 0 },
	{ Fs2_Gb2,  _32nd,   1000, 0, 0 },
	{ B2,       _32nd,   1000, 0, 0 },
	{ F2,       _32nd,   1000, 0, 0 },
	{ As2_Bb2,  _32nd,   1000, 0, 0 },
	{ E2,       _32nd,   1000, 0, 0 },
	{ A2,       _32nd,   1000, 0, 0 },
	{ Ds2_Eb2,  _32nd,   1000, 0, 0 },
	{ Gs2_Ab2,  _32nd,   1000, 0, 0 },
	{ D2,       _32nd,   1000, 0, 0 },
	{ G2,       _32nd,   1000, 0, 0 },
	{ Cs2_Db2,  _32nd,   1000, 0, 0 },
	{ rest,     quarter, 1000, 0, 1 },
};

// Ship sunk
const Music sfx_sunk[] =
{
	{ C3,       _32nd,   1000, 0, 0 },
	{ Fs2_Gb2,  _32nd,   1000, 0, 0 },
	{ B2,       _32nd,   1000, 0, 0 },
	{ F2,       _32nd,   1000, 0, 0 },
	{ As2_Bb2,  _32nd,   1000, 0, 0 },
	{ E2,       _32nd,   1000, 0, 0 },
	{ rest,     _16th,   1000, 0, 0 },
	{ G4,       _8th,    1000, 15, 0 },
	{ E4,       _8th,    1000, 15, 0 },
	{ C4,       _8th,    1000, 15, 0 },
	{ C3,       quarter, 1000, 30, 0 },
	{ rest,     quarter, 1000, 0, 1 },
};

// Victory song
const Music sfx_victory[] =
{
		{ D5          , whole  ,   143,  10, 0 },
		{ D5          , whole  ,   143,  10, 0 },
		{ D5          , whole  ,   143,  10, 0 },
		{ D5          , quarter,  1714,  10, 0 },
		{ As4_Bb4     , quarter,  1714,  10, 0 },
		{ C5          , quarter,  1714,  10, 0 },
		{ D5          , whole  ,   143,  10, 0 },
		{ rest        , whole  ,   143,   0, 0 },
		{ C5          , whole  ,   143,  10, 0 },
		{ D5          , whole  ,  1286,  10, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ C5          , quarter,  1714,  10, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ Fs4_Gb4     , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ E4          , quarter,  1714,  10, 0 },
		{ A2          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ B1          , _8th   ,  1714,  10, 0 },
		{ B2          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ C3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ E2          , _8th   ,  1714,  10, 0 },
		{ E3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ C5          , quarter,  1714,  10, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ D5          , quarter,  1714,  10, 0 },
		{ As2_Bb2     , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ C3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ D2          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ F2          , _8th   ,  1714,  10, 0 },
		{ F3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ C5          , quarter,  1714,  10, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ Fs4_Gb4     , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ E4          , quarter,  1714,  10, 0 },
		{ A2          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ B1          , _8th   ,  1714,  10, 0 },
		{ B2          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ C3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ E2          , _8th   ,  1714,  10, 0 },
		{ E3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ C5          , quarter,  1714,  10, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ B4          , _8th   ,  1714,  10, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ G4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ A4          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C5          , _8th   ,  1714,  10, 0 },
		{ D5          , quarter,  1714,  10, 0 },
		{ As2_Bb2     , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ C2          , _8th   ,  1714,  10, 0 },
		{ C3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ D2          , _8th   ,  1714,  10, 0 },
		{ D3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ F2          , _8th   ,  1714,  10, 0 },
		{ F3          , _16th  ,  1714,  10, 0 },
		{ rest        , _16th  ,  1714,   0, 0 },
		{ D5          , whole  ,  1286,  10, 0 },
		{ rest        , quarter,  1714,   0, 1 },  // end
};

/* Declare array for Song */
Music Song[SONG_MAX];

// Play a single sound using the Lab 6 timer system
void sound_play_note(int note, int duration_ms)
{
    if (note <= 0 || duration_ms <= 0)
        return;

    // Protect shared sound variables from timer interrupts
    uint32_t saved_interrupts = __get_PRIMASK();
    __disable_irq();

    Music_ON = 0;

    // Load the sound into the first song entry
    Song[0].note = note;
    Song[0].tempo = duration_ms;
    Song[0].size = 1;
    Song[0].space = 0;
    Song[0].end = 1;

    // Reset playback counters
    INDEX = 0;
    COUNT = 0;
    TONE = 0;
    Save_Note = note;
    Vibrato_Count = 0;

    // Start playback
    Music_ON = 1;

    __set_PRIMASK(saved_interrupts);
}

// Play a sound effect/song stored in a music array
void sound_play_song(const Music *s)
{
    // Protect shared sound variables from timer interrupts
    uint32_t saved_interrupts = __get_PRIMASK();
    __disable_irq();

    Music_ON = 0;

    // Copy the sequence into Song[]
    int i = 0;
    do { Song[i] = s[i]; } while (!s[i++].end && i < SONG_MAX);

    // Reset playback counters
    INDEX = 0;
    COUNT = 0;
    TONE = 0;
    Vibrato_Count = 0;
    Save_Note = Song[0].note;

    // Start playback
    Music_ON = 1;

    __set_PRIMASK(saved_interrupts);
}

// Stop the currently playing sound
void sound_stop(void)
{
    uint32_t saved_interrupts = __get_PRIMASK();
    __disable_irq();

    Music_ON = 0;
    COUNT = 0;
    TONE = 0;

    // Turn off the speaker output
    GPIOD->ODR &= ~(1U << 0);

    __set_PRIMASK(saved_interrupts);
}

//// Sound when a player successfully places a ship
//void sound_place(void)
//{
//    sound_play_note(120, 100);
//}
//
//// Sound when a shot misses
//void sound_miss(void)
//{
//    sound_play_note(240, 200);
//}
//
//// Sound when a carrier is hit
//void sound_hit(void)
//{
//    sound_play_note(100, 150);
//}
//
//// Sound when a battleship or carrier sinks
//void sound_sunk(void)
//{
//    sound_play_note(180, 350);
//}
//
//// Sound when a player wins
//void sound_victory(void)
//{
//    sound_play_note(80, 600);
//}
void sound_title(void)   { sound_play_song(title_song); }
void sound_place(void)   { sound_play_song(sfx_select); }
void sound_miss(void)    { sound_play_song(sfx_miss); }
void sound_hit(void)     { sound_play_song(sfx_hit); }
void sound_sunk(void)    { sound_play_song(sfx_sunk); }
void sound_victory(void) { sound_play_song(sfx_victory); }

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  //MX_I2C1_Init();
  //MX_I2S3_Init();
  //MX_SPI1_Init();
  //MX_USB_HOST_Init();
  MX_TIM7_Init();
  /* USER CODE BEGIN 2 */

  /*** Map Test Pattern ***/
//  players[PLAYER_A].maps[SHIP].horizontal[0][0] = HIT;
//  players[PLAYER_A].maps[SHIP].horizontal[1][1] = MISS;
//  players[PLAYER_A].maps[SHIP].horizontal[2][2] = CURSOR;


  /*** Configure GPIOs ***/
  GPIOD->MODER = 0x55555555; // set all Port D pins to outputs
  GPIOA->MODER |= 0x000000FF; // Port A mode register - make A0 to A3 analog pins
  GPIOE->MODER |= 0x55555555; // Port E mode register - make E0 to E15 outputs
  GPIOC->MODER |= 0x0; // Port C mode register - all inputs
  GPIOE->ODR = 0xFFFF; // Set all Port E pins high

  /*** Configure ADC1 ***/
  RCC->APB2ENR |= 1<<8;  // Turn on ADC1 clock by forcing bit 8 to 1 while keeping other bits unchanged
  ADC1->SMPR2 |= 1; // 15 clock cycles per sample
  ADC1->CR2 |= 1;        // Turn on ADC1 by forcing bit 0 to 1 while keeping other bits unchanged

  /*** Turn on CRC Clock in AHB1ENR to enable CRC hardware ***/
  RCC->AHB1ENR |= 1 << 12;

  /*****************************************************************************************************
  These commands are handled as part of the MX_TIM7_Init() function and don't need to be enabled
  RCC->AHB1ENR |= 1<<5; // Enable clock for timer 7
  __enable_irq(); // Enable interrupts
  NVIC_EnableIRQ(TIM7_IRQn); // Enable Timer 7 Interrupt in the NVIC controller
  *******************************************************************************************************/

  TIM7->PSC = 199; //250Khz timer clock prescaler value, 250Khz = 50Mhz / 200
  TIM7->ARR = 1; // Count to 1 then generate interrupt (divide by 2), 125Khz interrupt rate to increment byte counter for 78Hz PWM
  TIM7->DIER |= 1; // Enable timer 7 interrupt
  TIM7->CR1 |= 1; // Enable timer counting

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */





  while (1)
  {

    /* USER CODE BEGIN 3 */

	  input_poll();
	  game_logic();

	  int r, c;
	  bool vert;
	  get_cursor(&r, &c, &vert);

	  int  digit    = vert ? c / 2 : c;
	  char row_char = vert ? 'B' + 2*r : 'A' + 2*r;
	  char col_char = "0123456789ABCDEF"[c];

	  // Copy of the current map with the cursor on it
	  map src = *display_map();
	  if (vert) src.vertical[r][c]   = CURSOR;
	  else      src.horizontal[r][c] = CURSOR;

	  // Scroll so that the cursor stays visible
	  static int offset = 0;
	  if (digit < offset)     offset = digit;
	  if (digit > offset + 5) offset = digit - 5;

	  // Get coordinate glyphs
	  unsigned char g_row = glyph(row_char);
	  unsigned char g_col = glyph(col_char);

	  // Build map for the display
	  map view;
	  memset(&view, 0, sizeof view);

	  for (int r = 0; r < 7; r++) {

		  // Write coordinates
		  if (g_row & row_mask[r]) *segment_ptr(&view, r, 0) = HIT;
		  if (g_col & row_mask[r]) *segment_ptr(&view, r, 1) = HIT;

		  // Write map
		  for (int d = 0; d < 6; d++) {
			  *segment_ptr(&view, r, d + 2) = *segment_ptr(&src, r, offset + d);
		  }
	  }

	  // Draw board if no message playing
	  if (!Animate_On) draw_board(view);

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */

/**
  * @brief I2S3 Initialization Function
  * @param None
  * @retval None
  */


/**
  * @brief TIM7 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM7_Init(void)
{

  /* USER CODE BEGIN TIM7_Init 0 */

  /* USER CODE END TIM7_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM7_Init 1 */

  /* USER CODE END TIM7_Init 1 */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 0;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 65535;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM7_Init 2 */

  /* USER CODE END TIM7_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(OTG_FS_PowerSwitchOn_GPIO_Port, OTG_FS_PowerSwitchOn_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : CS_I2C_SPI_Pin */
  GPIO_InitStruct.Pin = CS_I2C_SPI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CS_I2C_SPI_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_PowerSwitchOn_Pin */
  GPIO_InitStruct.Pin = OTG_FS_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(OTG_FS_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PDM_OUT_Pin */
  GPIO_InitStruct.Pin = PDM_OUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(PDM_OUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BOOT1_Pin */
  GPIO_InitStruct.Pin = BOOT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BOOT1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : CLK_IN_Pin */
  GPIO_InitStruct.Pin = CLK_IN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(CLK_IN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD4_Pin LD3_Pin LD5_Pin LD6_Pin
                           Audio_RST_Pin */
  GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_OverCurrent_Pin */
  GPIO_InitStruct.Pin = OTG_FS_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(OTG_FS_OverCurrent_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : MEMS_INT2_Pin */
  GPIO_InitStruct.Pin = MEMS_INT2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(MEMS_INT2_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */


/* USER CODE END 4 */



/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
