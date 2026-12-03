/** !
 * Battleship implementation
 *
 * @file battleship.c
 *
 * @author Jacob Smith
 */

// headers
#include "tmpl.h"
#include <stdio.h>
#include <stdbool.h>

// forward declarations
static void poll_switches ( void );
static void poll_potentiometers ( void );
static void store_message ( const char *p_message );

static fn_state state_start;
static fn_state state_p1_place;
static fn_state state_p2_place;
static fn_state state_p1_turn;
static fn_state state_p2_turn;
static fn_state state_result;

// Check and place a ship on the player's map
static bool place_ship(player *p, int row, int column, int vertical, int size);

static bool fire_shot(player *opponent, int row,
	int column, int vertical);

// data
static fn_state *_pfn_states[] =
{
	[STATE_START]    = state_start,
	[STATE_P1_PLACE] = state_p1_place,
	[STATE_P2_PLACE] = state_p2_place,
	[STATE_P1_TURN]  = state_p1_turn,
	[STATE_P2_TURN]  = state_p2_turn,
	[STATE_RESULT]   = state_result,
};

struct
{
	unsigned short sw;     // the switches (16 switches -> 16 bits -> short)
	unsigned short ld;     // the led's (16 leds -> 16 bits -> short)
	bool pc10;             // true IF PC10 is down ELSE false
	bool pc11;             // true IF PC11 is down ELSE false
	unsigned short _pa[3]; // raw potentiometer values (3 potentiometers -> 3 values -> array of 3 shorts)
	volatile unsigned int time;     // the time (in ms) since the board started (incremented by timer interrupt)
	int cursor_row;
	int cursor_column;
	bool cursor_vertical;
	bool fire_pressed;
} 
device_state =
{
	.sw   = 0,
	.ld   = 0,
	.pc10 = false,
	.pc11 = false,
	._pa  = 
	{ 
		0, // <- PA1
		0, // <- PA2
		0, // <- PA3
	},
};

// player data 
player players[PLAYER_QUANTITY]  =
{

	// player A's data
	[PLAYER_A] =
	{

		// player A's maps
		.maps =
		{

			// player A's ship map is empty when the game starts
			[SHIP] =
			{
				.horizontal = 
				{ 
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
				},
				.vertical =
				{
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
				},
			},

			// player A's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = { { 0 } },
				.vertical   = { { 0 } },
			}
		}
		
	},

	// Player B's data
	[PLAYER_B] =
	{

		// player B's maps
		.maps =
		{

			// player B's ship map is empty when the game starts
			[SHIP] =
			{
				.horizontal = { { 0 } },
				.vertical   = { { 0 } },
			},

			// player B's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = { { 0 } },
				.vertical   = { { 0 } },
			}
		},
	},
};

extern void input_poll ( void )
{

	// poll the switches
	poll_switches();

	// poll the potentiometers
	poll_potentiometers();

	// todo: poll any other input devices
	//

	// done
	return;
}

static void poll_switches ( void )
{

	// todo: store the state of the switches in device_state.sw
	//

	// done
	return;
}

static void poll_potentiometers ( void )
{

	// todo: iterate through each potentiometer and store the value in the corresponding index of device_state._pa
	//

	// done
	return;
}

extern void timer_step ( void )
{

	// todo: call this function from the SysTick handler
	//

	// increment the time
	device_state.time++;

	// done
	return;
}

extern void draw_board ( map _map )
{

	// initialized data
	unsigned char _board[8] = { 0 };

	//Misses display at 50% brightness
	bool should_dim   = (device_state.time % 10 < 2 ); // 50% brightness is still visually pretty similar to full, I lowered it to 20 for now

	//Cursor blinks every 250 milliseconds
	bool should_blink = ( (device_state.time / 250) % 2 == 0 );

	// draw the horizontal segments
	for (size_t i = 0; i < 8; i++)
	{
		// set the top segment based on the horizontal[0] map
		switch(_map.horizontal[0][i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_TOP;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_TOP : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_TOP : 0;
				break;
		}

		// Set the middle horizontal segment
		switch (_map.horizontal[1][i])
		{
			case STILL:
			break;

			case HIT:
			_board[i] |= SEG7_MIDDLE;
			break;

			case MISS:
			_board[i] |= should_dim ? SEG7_MIDDLE : 0;
			break;

			case CURSOR:
			_board[i] |= should_blink ? SEG7_MIDDLE : 0;
			break;
		}

		// Set the bottom horizontal segment
		switch (_map.horizontal[2][i])
		{
			case STILL:
			break;

			case HIT:
			_board[i] |= SEG7_BOTTOM;
			break;

			case MISS:
			_board[i] |= should_dim ? SEG7_BOTTOM : 0;
			break;

			case CURSOR:
			_board[i] |= should_blink ? SEG7_BOTTOM : 0;
			break;
		}
	}

	// draw the vertical segments
	for (size_t i = 0; i < 8; i++)
	{

		// Set the top left segment
		switch(_map.vertical[0][2*i])
		{
			case STILL:
			break;

			case HIT:
			_board[i] |= SEG7_TOP_LEFT;
			break;

			case MISS:
			_board[i] |= should_dim ? SEG7_TOP_LEFT : 0;
			break;

			case CURSOR:
			_board[i] |= should_blink ? SEG7_TOP_LEFT : 0;
			break;
		}

		// Set the top right segment
		switch (_map.vertical[0][2*i + 1])
		{
			case STILL:
			break;

			case HIT:
			_board[i] |= SEG7_TOP_RIGHT;
			break;

			case MISS:
			_board[i] |= should_dim ? SEG7_TOP_RIGHT : 0;
			break;

			case CURSOR: 
			_board[i] |= should_blink ? SEG7_TOP_RIGHT : 0;
			break;
		}

		// Set the bottom left segment
		switch (_map.vertical[1][2*i])
		{
			case STILL:
				break;

			case HIT:
				_board[i] |= SEG7_BOTTOM_LEFT;
				break;

			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM_LEFT : 0;
				break;

			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM_LEFT : 0;
				break;
		}

		// Set the bottom right segment
		switch (_map.vertical[1][2*i + 1])
		{
			case STILL:
				break;

			case HIT:
				_board[i] |= SEG7_BOTTOM_RIGHT;
				break;

			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM_RIGHT : 0;
				break;

			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM_RIGHT : 0;
				break;
		}
	}

	// write the board array to the seven segment display
	for(int i = 0; i < 8; i++) {
		GPIOE->ODR = (0XFF00 | ~(uint32_t)_board[i]) & ~(1<<((7-i)+8));
		GPIOE->ODR |= 0xFF00;
	}
	// done
	return;
}

extern void game_logic ( void )
{

	// static data
	static int state = STATE_START;

	// update
	_pfn_states[state]();

	// state transition
	switch (state)
	{
		case STATE_START:
		// Start the game when PC11 is pressed
			if ( device_state.pc11 )
				state = STATE_P1_PLACE;
			break;
		
		// player 1 places boats
		case STATE_P1_PLACE:

			// transition
			if (players[PLAYER_A].boats == 5) 
				state = STATE_P2_PLACE;
			
			break;
		
		// player 2 places boats
		case STATE_P2_PLACE:

			// Move to Player 1's turn after Player 2 places all 5 boats
			if (players[PLAYER_B].boats == 5) 
				state = STATE_P1_TURN;

			break;
		
		// player 1 takes a shot
		case STATE_P1_TURN:

			// transition
			if ( 0 ) 
				state = STATE_P2_TURN;
			else if ( 0 )
				state = STATE_RESULT;

			break;
		
		// player 2 takes a shot
		case STATE_P2_TURN:

			// transition
			if ( 0 ) 
				state = STATE_P1_TURN;
			else 
				state = STATE_RESULT;

			break;

		// game over
		case STATE_RESULT:
			if ( device_state.pc10 )
				state = STATE_START;
			break;

		// unknown state -> reset
		default: 
			state = STATE_START; 
			break;
	}
	
	// done
	return;
}

void state_start ( void ) 
{

	// todo
	//

	// done
	return;
}

void state_p1_place ( void )
{
    int size;

    // First 3 boats are single-segment battleships
    if (players[PLAYER_A].boats < 3)
    {
        size = 1;
    }
    // Last 2 boats are double-segment carriers
    else
    {
        size = 2;
    }

    // Place boat when fire button is pressed
    if (device_state.fire_pressed &&
        players[PLAYER_A].boats < 5)
    {
        place_ship(&players[PLAYER_A],
                   device_state.cursor_row,
                   device_state.cursor_column,
                   device_state.cursor_vertical,
                   size);
    }

    return;
}

void state_p2_place ( void ) 
{
    int size;

    // First 3 boats are single-segment battleships
    if (players[PLAYER_B].boats < 3)
    {
        size = 1;
    }
    // Last 2 boats are double-segment carriers
    else
    {
        size = 2;
    }

    // Place boat when fire button is pressed
    if (device_state.fire_pressed &&
        players[PLAYER_B].boats < 5)
    {
        place_ship(&players[PLAYER_B],
                   device_state.cursor_row,
                   device_state.cursor_column,
                   device_state.cursor_vertical,
                   size);
    }

	return;
}

void state_p1_turn ( void ) 
{

	// todo
	//

	// done
	return;
}

void state_p2_turn ( void ) 
{

	// todo
	//

	// done
	return;
}

void state_result ( void ) 
{

	// todo
	//

	// done
	return;
}

// Places a ship on the selected player's map
// Returns true if placement succeeds, false if invalid
static bool place_ship(player *p, int row, int column,
	int vertical, int size)
{
// Select the player's ship map
map *ship_map = &p->maps[SHIP];

// Make sure ship size is valid
if (size != 1 && size != 2)
return false;

// Place ship on horizontal segment map
if (!vertical)
{
// Check map boundaries
if (row < 0 || row >= 3 ||
column < 0 || column + size > 8)
return false;

// Check for overlapping boats
for (int i = 0; i < size; i++)
{
if (ship_map->horizontal[row][column + i] != STILL)
return false;
}

// Store the ship positions
for (int i = 0; i < size; i++)
{
ship_map->horizontal[row][column + i] = HIT;
}
}
else
{
// Check map boundaries
if (row < 0 || row >= 2 ||
column < 0 || column + size > 16)
return false;

// Check for overlapping boats
for (int i = 0; i < size; i++)
{
if (ship_map->vertical[row][column + i] != STILL)
return false;
}

// Store the ship positions
for (int i = 0; i < size; i++)
{
ship_map->vertical[row][column + i] = HIT;
}
}

// Count the successfully placed boat
p->boats++;

return true;
}

// Fires a shot at the opponent's map
// Returns true if the shot is valid
static bool fire_shot(player *opponent, int row,
	int column, int vertical)
{
map *ship_map = &opponent->maps[SHIP];
map *shot_map = &opponent->maps[SHOT];

if (!vertical)
{
// Check boundaries
if (row < 0 || row >= 3 ||
column < 0 || column >= 8)
return false;

// Check if location was already attacked
if (shot_map->horizontal[row][column] != STILL)
return false;

// Determine hit or miss
if (ship_map->horizontal[row][column] == HIT)
shot_map->horizontal[row][column] = HIT;
else
shot_map->horizontal[row][column] = MISS;
}
else
{
// Check boundaries
if (row < 0 || row >= 2 ||
column < 0 || column >= 16)
return false;

// Check if location was already attacked
if (shot_map->vertical[row][column] != STILL)
return false;

// Determine hit or miss
if (ship_map->vertical[row][column] == HIT)
shot_map->vertical[row][column] = HIT;
else
shot_map->vertical[row][column] = MISS;
}

return true;
}