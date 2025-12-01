#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/stdio.h"
#include "hardware/timer.h"
#include "hardware/irq.h"

int matrixscanner_init(); // returns number of buttons
bool get_button( int button_index );
