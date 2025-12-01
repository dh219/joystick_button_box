#include "matrixscanner.h"

#define MATRIX_INTERVAL 5 // Interval in milliseconds
#define BUTTON_INTERVAL 50 // Interval in milliseconds
#define SAMPLES 3   // Number of samples to take

const uint ROW_PINS[] = {10, 11, 12, 13, 14, 15};
const uint COL_PINS[] = {0,1,2,3,4,5,6,7,8};



int button_samples[sizeof(ROW_PINS)/sizeof(ROW_PINS[0])][sizeof(COL_PINS)/sizeof(COL_PINS[0])][SAMPLES] = {0};
bool buttons[sizeof(ROW_PINS)/sizeof(ROW_PINS[0])*sizeof(COL_PINS)/sizeof(COL_PINS[0])] = {0};

bool get_button( int button_index ) {

    static const int buttonmap[] = {
    49,47,46,50,51,4,3,2,
    1,7,39,37,43,12,11,10,
    16,33,31,30,29,35,28,34,
    32,24,22,21,20,19,25,18,
    23,0,5
    };
    static const int buttonmap_size = sizeof(buttonmap)/sizeof(buttonmap[0]);

    if( button_index < 0 || button_index >= sizeof(buttons)/sizeof(buttons[0]) || button_index > buttonmap_size )
        return false;
    return buttons[buttonmap[button_index]];
}

// Timer interrupt handler
bool matrix_timer_callback(struct repeating_timer *t) {
	static int current_row = 0;
	static int sample_index = 0;

	// This function will be called every INTERVAL ms
//	printf("Timer interrupt triggered at %llu ms\n", time_us_64() / 1000);
	
	// Add your matrix scanning logic here
	
	gpio_set_dir(ROW_PINS[current_row], GPIO_OUT);
	gpio_put(ROW_PINS[current_row], 0); // Activate current row
	for (int col = 0; col < sizeof(COL_PINS)/sizeof(COL_PINS[0]); col++) {
		int state = 1;
		if (gpio_get(COL_PINS[col]) == 0) { // Active low
//			printf("Key pressed at Row %d, Col %d\n", current_row, col);
			state = 0;
		}
		button_samples[current_row][col][sample_index] = state;
	}
	gpio_put(ROW_PINS[current_row], 1); // Deactivate current row
	gpio_set_dir(ROW_PINS[current_row], GPIO_IN);


	current_row = (current_row + 1) % (sizeof(ROW_PINS)/sizeof(ROW_PINS[0]));
	if( current_row == 0 )
		sample_index = (sample_index + 1) % SAMPLES;

	return true; // return true to continue repeating
}

 bool button_timer_callback(struct repeating_timer *t) {
	static char buttonstring[sizeof(buttons)/sizeof(buttons[0]) + 10];
	static char buttonstring_old[sizeof(buttons)/sizeof(buttons[0]) + 10];

	gpio_put(PICO_DEFAULT_LED_PIN, !gpio_get(PICO_DEFAULT_LED_PIN)); // Example: toggle LED

	// This function will be called every BUTTON_INTERVAL ms

	// firstly evaluate the button states based on samples
	for( int row = 0; row < sizeof(ROW_PINS)/sizeof(ROW_PINS[0]); row++) {	
		for (int col = 0; col < sizeof(COL_PINS)/sizeof(COL_PINS[0]); col++) {
			int button_state = 0;
			for (int sample = 0; sample < SAMPLES; sample++)
				button_state += button_samples[row][col][sample];

			buttons[row * (sizeof(COL_PINS)/sizeof(COL_PINS[0])) + col] = (button_state == 0) ? true : false;
		}
	}

	// now report the button states
	buttonstring[0] = 0;
	for( int button = 0; button < sizeof(buttons)/sizeof(buttons[0]) ; button++) {
		if( buttons[button] )
			strcat( buttonstring, "1");
		else
			strcat( buttonstring, "0");
	}

	if( strcmp( buttonstring, buttonstring_old ) != 0 )
		printf("Button states: %s\n", buttonstring);

	strcpy( buttonstring_old, buttonstring );
    return true;
}

bool led_timer_callback(struct repeating_timer *t) {
    static bool led_state = false;
    led_state = !led_state;
    gpio_put(PICO_DEFAULT_LED_PIN, led_state);
    return true;
}

int matrixscanner_init() {
	gpio_init(PICO_DEFAULT_LED_PIN);
	gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
	
	// Add your matrix GPIO initialization here
	// initialise button matrix
	for (int row = 0; row < sizeof(ROW_PINS)/sizeof(ROW_PINS[0]); row++) {	
		for (int col = 0; col < sizeof(COL_PINS)/sizeof(COL_PINS[0]); col++) {
			for (int sample = 0; sample < SAMPLES; sample++) {
				button_samples[row][col][sample] = 1; // not pressed
			}
		}
	}
	
	// Initialize row pins as inputs
	for (int i = 0; i < sizeof(ROW_PINS)/sizeof(ROW_PINS[0]); i++) {
		gpio_init(ROW_PINS[i]);
		gpio_set_dir(ROW_PINS[i], GPIO_IN);
		gpio_pull_up(ROW_PINS[i]);
	}
	
	// Initialize column pins as inputs with pull-ups
	for (int i = 0; i < sizeof(COL_PINS)/sizeof(COL_PINS[0]); i++) {
		gpio_init(COL_PINS[i]);
		gpio_set_dir(COL_PINS[i], GPIO_IN);
		gpio_pull_up(COL_PINS[i]);
	}
	
	
	// Wait for USB serial to connect (optional, but helpful for debugging)
	//sleep_ms(2500);
	printf("Pico Matrix Scanner Initialized!\n");

    // Set up repeating timer for MATRIX_INTERVAL ms intervals
	static struct repeating_timer matrixpolling_timer;
	if (!add_repeating_timer_ms(MATRIX_INTERVAL, matrix_timer_callback, NULL, &matrixpolling_timer)) {
		printf("Failed to create timer!\n");
		return 1;
	}
	static struct repeating_timer button_timer;
	if (!add_repeating_timer_ms(BUTTON_INTERVAL, button_timer_callback, NULL, &button_timer)) {
		printf("Failed to create timer!\n");
		return 1;
	}
    #if 0
	static struct repeating_timer led_timer;
	if (!add_repeating_timer_ms(250, led_timer_callback, NULL, &led_timer)) {
		printf("Failed to create timer!\n");
		return 1;
	}
    #endif

	printf("Timers started successfully\n");
    return sizeof(buttons)/sizeof(buttons[0]);
}