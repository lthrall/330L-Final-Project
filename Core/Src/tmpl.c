/** !
 * Battleship implementation
 *
 * @file battleship.c
 *
 * @author Jacob Smith
 */

// Headers
#include "tmpl.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

// Forward declarations
static void poll_switches ( void );
static void poll_potentiometers ( void );
static void store_message ( const char *p_message );

// Static data
static int state = STATE_START;
static bool shot_taken = false;
static int winner = -1;
static unsigned int result_start_time = 0;

static fn_state state_start;
static fn_state state_p1_place;
static fn_state state_p2_place;
static fn_state state_p1_turn;
static fn_state state_p2_turn;
static fn_state state_result;

// Check and place a ship on the player's map
static bool place_ship(player *p, int row, int column, int vertical, int size);

// States
static fn_state *_pfn_states[] =
{
	[STATE_START]    = state_start,
	[STATE_P1_PLACE] = state_p1_place,
	[STATE_P2_PLACE] = state_p2_place,
	[STATE_P1_TURN]  = state_p1_turn,
	[STATE_P2_TURN]  = state_p2_turn,
	[STATE_RESULT]   = state_result,
};

// Boat list for tracking shots
typedef struct
{
	int size;
	int hits;
	bool vertical;
	int row[2];
	int col[2];
} boat;

static boat boats[PLAYER_QUANTITY][5];

// Shot types
typedef enum
{
	SHOT_INVALID,
	SHOT_MISS,
	SHOT_BATTLESHIP_SUNK,
	SHOT_CARRIER_HIT,
	SHOT_CARRIER_SUNK
} shot_result;

// Shot results
static const char *result_text[] =
{
		[SHOT_MISS] = "MISS",
		[SHOT_BATTLESHIP_SUNK] = "BATTLESHIP SUNK!",
		[SHOT_CARRIER_HIT] = "CARRIER HIT!",
		[SHOT_CARRIER_SUNK] = "CARRIER SUNK!",
};

static shot_result fire_shot (int target, int row, int column, bool vertical);


struct
{
	unsigned short sw;     // The switches (16 switches -> 16 bits -> short)
	unsigned short ld;     // The led's (16 leds -> 16 bits -> short)
	bool pc10;             // True IF PC10 is down ELSE false
	bool pc11;             // True IF PC11 is down ELSE false
	unsigned short _pa[3]; // Raw potentiometer values (3 potentiometers -> 3 values -> array of 3 shorts)
	volatile unsigned int time;     // The time in ms since the board started (incremented by timer interrupt)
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

// Player data
player players[PLAYER_QUANTITY]  =
{

	// Player A's data
	[PLAYER_A] =
	{

		// Player A's maps
		.maps =
		{

			// Player A's ship map is empty when the game starts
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

			// Player A's shot map is empty when the game starts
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

		// Player B's maps
		.maps =
		{

			// Player B's ship map is empty when the game starts
			[SHIP] =
			{
				.horizontal = { { 0 } },
				.vertical   = { { 0 } },
			},

			// Player B's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = { { 0 } },
				.vertical   = { { 0 } },
			}
		},
	},
};

// Message handling

// Message queue: each entry scrolls once, then the next starts
static char msg_queue[4][32];
static int  msg_count = 0, msg_index = 0;
static unsigned int msg_end_time = 0;
static char msg_buf[48];

// Start scrolling one message now
static void store_message ( const char *p_message )
{
	snprintf(msg_buf, sizeof msg_buf, "        %s        ", p_message);
	Message_Pointer = Save_Pointer = msg_buf;
	Message_Length  = strlen(msg_buf);
	Delay_msec      = 200;
	Delay_counter   = Delay_msec;
	Animate_On      = 1;
	msg_end_time    = device_state.time + (Message_Length - 8) * (Delay_msec + 1);
}

// Add a message to the queue
static void queue_message ( const char *p_message )
{
	if (msg_count < 4) strncpy(msg_queue[msg_count++], p_message, 31);
}

// Call once per loop: advance the queue; returns true while messages are showing
static bool messages_busy ( void )
{
	// Skip scrolling message by pressing PC10
	if (Animate_On && device_state.fire_pressed)
	{
		msg_end_time = 0;
		device_state.fire_pressed = false;
	}
	if (Animate_On && device_state.time < msg_end_time) return true;
	if (msg_index < msg_count) { store_message(msg_queue[msg_index++]); return true; }
	Animate_On = 0;
	msg_count = msg_index = 0;
	return false;
}

// Display player ship count still afloat
static void queue_score ( int pi )
{
	int b = 0, c = 0;
	for (int k = 0; k < players[pi].boats; k++)
		if (boats[pi][k].hits < boats[pi][k].size)
			(boats[pi][k].size == 1) ? b++ : c++;

	char text[32];
	snprintf(text, sizeof text, "PLAYER %d B %d C %d", pi + 1, b, c);
	queue_message(text);
}

// Stop any scrolling message and empty the queue
static void clear_messages ( void )
{
	Animate_On = 0;
	msg_count = msg_index = 0;
}

// Returns number of player's ships still afloat
static int ships_left ( int pi )
{
	int n = 0;
	for (int k = 0; k < players[pi].boats; k++)
		if (boats[pi][k].hits < boats[pi][k].size) n++;
	return n;
}

// Clear and reset for a new game
static void reset_game ( void )
{
	memset(players, 0, sizeof players);
	memset(boats,   0, sizeof boats);
	clear_messages();
	shot_taken = false;
	winner = -1;
}

extern void input_poll ( void )
{
	// Read the hardware
	poll_switches();
	poll_potentiometers();

	// Buttons (from the switch register)
	// PC10 debounced, needs 20 ms press
	static bool pc10_raw_prev = false, pc10_stable = false, pc10_prev = false;
	static unsigned int pc10_change_time = 0;

	bool pc10_raw = (device_state.sw & (1 << 10)) == 0;
	if (pc10_raw != pc10_raw_prev)
	{
		pc10_change_time = device_state.time;
		pc10_raw_prev = pc10_raw;
	}
	if (device_state.time - pc10_change_time >= 20)
		pc10_stable = pc10_raw;

	device_state.pc10 = pc10_stable;
	device_state.fire_pressed = pc10_stable && !pc10_prev;
	pc10_prev = pc10_stable;

	device_state.pc11 = (device_state.sw & (1 << 11)) == 0;

	// Cursor: switch 0 picks the map, pot 1 = row, pot 2 = column
	device_state.cursor_vertical = (device_state.sw & (1 << 0)) == 0;
	if (device_state.cursor_vertical)
	{
		device_state.cursor_row    = device_state._pa[0] * 2  / 4096;  // 0..1
		device_state.cursor_column = device_state._pa[1] * 16 / 4096;  // 0..15
	}
	else
	{
		device_state.cursor_row    = device_state._pa[0] * 3 / 4096;   // 0..2
		device_state.cursor_column = device_state._pa[1] * 8 / 4096;   // 0..7
	}
	return;
}

// Convert and read adc channel
static unsigned short read_adc ( int channel )
{
	ADC1->SQR3 = channel;
	ADC1->CR2 |= (1 << 30);
	while ( !(ADC1->SR & (1 << 1)) );
	return ADC1->DR;
}

static void poll_switches ( void )
{
	// Read the switches into device_state
	device_state.sw = GPIOC->IDR & 0xFFFF;

	return;
}

static void poll_potentiometers ( void )
{
	// Read each potentiometer into device_state
	for (int i = 0; i < 3; i++)
		device_state._pa[i] = read_adc(i + 1);

	return;
}

extern void timer_step ( void )
{
	// Increment the time
	device_state.time++;

	return;
}

// Used to set cursor location from main loop
extern void get_cursor(int *row, int *column, bool *vertical)
{
	*row      = device_state.cursor_row;
	*column   = device_state.cursor_column;
	*vertical = device_state.cursor_vertical;
}

extern void draw_board ( map _map )
{

	// Initialized data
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

	// Draw the vertical segments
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

	// Write the board array to the seven segment display
	for(int i = 0; i < 8; i++) {
		GPIOE->ODR = (0XFF00 | ~(uint32_t)_board[i]) & ~(1<<((7-i)+8));
		GPIOE->ODR |= 0xFF00;
	}
	return;
}

extern void game_logic ( void )
{

	// Update
	_pfn_states[state]();

	// State transition
	switch (state)
	{
		case STATE_START:
		// Start the game when PC11 is pressed
			if ( device_state.pc11 )
			{
				sound_place();
				clear_messages();
				queue_message("PLAYER 1 PLACE");
				state = STATE_P1_PLACE;
			}
			break;
		
		// Player 1 places boats
		case STATE_P1_PLACE:

			// Transition
			if (players[PLAYER_A].boats == 5) 
			{
				clear_messages();
				queue_message("PLAYER 2 PLACE");
				state = STATE_P2_PLACE;
			}
			
			break;
		
		// Player 2 places boats
		case STATE_P2_PLACE:

			// Move to Player 1's turn after Player 2 places all 5 boats
			if (players[PLAYER_B].boats == 5) 
			{
				clear_messages();
				queue_message("PLAYER 1 START");
				state = STATE_P1_TURN;
			}

			break;
		
		// Player 1 takes a shot
		case STATE_P1_TURN:
			if (shot_taken && !Animate_On && msg_index >= msg_count)
			{
				shot_taken = false;
				state = (winner >= 0) ? STATE_RESULT : STATE_P2_TURN;
				if (state == STATE_RESULT) result_start_time = device_state.time; // record game end time
			}
			break;
		
		// Player 2 takes a shot
		case STATE_P2_TURN:
			if (shot_taken && !Animate_On && msg_index >= msg_count)
			{
				shot_taken = false;
				state = (winner >= 0) ? STATE_RESULT : STATE_P1_TURN;
				if (state == STATE_RESULT) result_start_time = device_state.time; // record game end time
			}
			break;

		// Game over, return upon pressing start or after 20 seconds
		case STATE_RESULT:
			if ( device_state.pc10  || device_state.time - result_start_time >= 20000)
			{
				reset_game();
				state = STATE_START;
			}
			break;

		// Unknown state -> reset
		default: 
			state = STATE_START; 
			break;
	}
	
	// done
	return;
}

void state_start ( void ) 
{
	// Loop the title music
	if (!Music_ON || Song[INDEX].end)
	{
		sound_title();
	}

	if (!messages_busy())
	{
		queue_message("BATTLESHIP    PRESS START    ");
	}
	return;
}

void state_p1_place ( void )
{
   // Wait for any messages to finish
	if (messages_busy()) return;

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

    // Place boat when PC10 is pressed
    if (device_state.fire_pressed &&
        players[PLAYER_A].boats < 5)
    {
        if(place_ship(&players[PLAYER_A],
                   device_state.cursor_row,
                   device_state.cursor_column,
                   device_state.cursor_vertical,
                   size))
				   {
					sound_place();
				   }
    }

    return;
}

void state_p2_place ( void ) 
{
    // Wait for any messages to finish
    if (messages_busy()) return;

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

    // Place boat when PC10 is pressed
    if (device_state.fire_pressed &&
        players[PLAYER_B].boats < 5)
    {
        if(place_ship(&players[PLAYER_B],
                   device_state.cursor_row,
                   device_state.cursor_column,
                   device_state.cursor_vertical,
                   size))
				   {
					sound_place();
				   }
    }

	return;
}

void state_p1_turn ( void ) 
{
	if (messages_busy()) return;

	if (device_state.fire_pressed)
	{
		shot_result r = fire_shot(PLAYER_B, device_state.cursor_row, device_state.cursor_column, device_state.cursor_vertical);
		if (r == SHOT_INVALID) return;

		// Play sound based on shot result
switch (r)
{
    case SHOT_MISS:
        sound_miss();
        break;

    case SHOT_CARRIER_HIT:
        sound_hit();
        break;

    case SHOT_BATTLESHIP_SUNK:
    case SHOT_CARRIER_SUNK:
        sound_sunk();
        break;

    default:
        break;
}

		queue_message(result_text[r]);
		queue_score(PLAYER_B);
		if (ships_left(PLAYER_B) == 0)
		{
			queue_message("PLAYER 1 VICTORY!");
			sound_victory();
			winner = PLAYER_A;
		} else
		{
			queue_message("PLAYER 2 START");
		}
		shot_taken = true;
	}
}


void state_p2_turn ( void ) 
{
	if (messages_busy()) return;

		if (device_state.fire_pressed)
		{
			shot_result r = fire_shot(PLAYER_A, device_state.cursor_row, device_state.cursor_column, device_state.cursor_vertical);
			if (r == SHOT_INVALID) return;

			// Play sound based on shot result
switch (r)
{
    case SHOT_MISS:
        sound_miss();
        break;

    case SHOT_CARRIER_HIT:
        sound_hit();
        break;

    case SHOT_BATTLESHIP_SUNK:
    case SHOT_CARRIER_SUNK:
        sound_sunk();
        break;

    default:
        break;
}

			queue_message(result_text[r]);
			queue_score(PLAYER_A);
			if (ships_left(PLAYER_A) == 0)
			{
				queue_message("PLAYER 2 VICTORY!");
				sound_victory();
				winner = PLAYER_B;
			} else
			{
				queue_message("PLAYER 1 START");
			}
			shot_taken = true;
		}
}

void state_result ( void ) 
{
	// Keep scrolling the winner until PC10 is pressed
	if (!messages_busy())
		queue_message(winner == PLAYER_A ? "PLAYER 1 VICTORY!" : "PLAYER 2 VICTORY!");
	return;
}

// Places a ship on the selected player's map
// Returns true if placement succeeds, false if invalid
static bool place_ship(player *p, int row, int column, int vertical, int size)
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
		if (row < 0 || row >= 3 ||column < 0 || column + size > 8)
			return false;

		// Check for overlapping boats
		for (int i = 0; i < size; i++)
		{
			if (ship_map->horizontal[row][column + i] != STILL)
				return false;
		}

		// Store the ship positions
		boat *b = &boats[p - players][p->boats];
		b->size = size;
		b->hits = 0;
		b->vertical = vertical;
		for (int i = 0; i < size; i++)
		{
			ship_map->horizontal[row][column + i] = HIT;
			b->row[i] = row;
			b->col[i] = column + i;
		}
	} else
	{
		// Check map boundaries
		if (row < 0 || row >= 2 || column < 0 || column + size > 16)
			return false;

		// Check for overlapping boats
		for (int i = 0; i < size; i++)
		{
			if (ship_map->vertical[row][column + i] != STILL)
				return false;
		}

		// Store the ship positions
		boat *b = &boats[p - players][p->boats];
		b->size = size;
		b->hits = 0;
		b->vertical = vertical;
		for (int i = 0; i < size; i++)
		{
			ship_map->vertical[row][column + i] = HIT;
			b->row[i] = row;
			b->col[i] = column + i;
		}
	}

	// Count the successfully placed boat
	p->boats++;

	return true;
}

// Locate the boat in a cell
static boat *find_boat (int pi, int row, int col, bool vertical)
{
	for (int k = 0; k < players[pi].boats; k++)
	{
		boat *b = &boats[pi][k];
		if (b->vertical != vertical) continue;
		for (int i = 0; i < b->size; i++)
		{
			if (b->row[i] == row && b->col[i] == col) return b;
		}
	}
	return NULL;
}

// Fire a shot at a target and record hit or miss on the shot map
// Returns shot result
static shot_result fire_shot (int target, int row, int column, bool vertical)
{
	// Check boundaries
	if (vertical)
	{
		if (row < 0 || row >= 2 || column < 0 || column >= 16) return SHOT_INVALID;
	}
	else
	{
		if (row < 0 || row >= 3 || column < 0 || column >= 8) return SHOT_INVALID;
	}

	player *t = &players[target];
	unsigned char *ship = vertical ? &t->maps[SHIP].vertical[row][column] : &t->maps[SHIP].horizontal[row][column];
	unsigned char *shot = vertical ? &t->maps[SHOT].vertical[row][column] : &t->maps[SHOT].horizontal[row][column];

	if (*shot != STILL) return SHOT_INVALID;
	if (*ship == STILL) { *shot = MISS; return SHOT_MISS; }

	*shot = HIT;
	boat *b = find_boat(target, row, column, vertical);
	if (!b) return SHOT_BATTLESHIP_SUNK;   // shouldn't happen
	b->hits++;
	if (b->size == 1) return SHOT_BATTLESHIP_SUNK;
	return (b->hits == b->size) ? SHOT_CARRIER_SUNK : SHOT_CARRIER_HIT;
}

// Select which map should display
extern map *display_map ( void )
{
	switch (state)
	{
		case STATE_P1_PLACE: return &players[PLAYER_A].maps[SHIP];
		case STATE_P2_PLACE: return &players[PLAYER_B].maps[SHIP];
		case STATE_P1_TURN:  return &players[PLAYER_B].maps[SHOT];
		case STATE_P2_TURN:  return &players[PLAYER_A].maps[SHOT];
		default:             return &players[PLAYER_A].maps[SHIP];
	}
}
