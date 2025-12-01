/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2019 Ha Thach (tinyusb.org)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "bsp/board_api.h"
#include "tusb.h"
#include "matrixscanner.h"

#include "usb_descriptors.h"

//--------------------------------------------------------------------+
// MACRO CONSTANT TYPEDEF PROTYPES
//--------------------------------------------------------------------+

// Joystick report structure for 56 buttons and 4 axes (a, b, c, d)
typedef struct {
    uint8_t buttons[7];  // 56 buttons (7 bytes = 56 bits)
    int8_t a;            // Axis A (-127 to 127)
    int8_t b;            // Axis B (-127 to 127)
    int8_t c;            // Axis C (-127 to 127)
    int8_t d;            // Axis D (-127 to 127)
} __attribute__((packed)) hid_joystick_report_t;

void hid_task(void);

int button_count = -1;

/*------------- MAIN -------------*/
int main(void)
{
	board_init();


	// init device stack on configured roothub port
	tud_init(BOARD_TUD_RHPORT);

	if (board_init_after_tusb) {
		board_init_after_tusb();
	}

	button_count = matrixscanner_init();

	while (1)
	{
		tud_task(); // tinyusb device task
		hid_task();
	}
}

//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+

// Invoked when device is mounted
void tud_mount_cb(void)
{
}

// Invoked when device is unmounted
void tud_umount_cb(void)
{
}

// Invoked when usb bus is suspended
void tud_suspend_cb(bool remote_wakeup_en)
{
	(void) remote_wakeup_en;
}

// Invoked when usb bus is resumed
void tud_resume_cb(void)
{
}

//--------------------------------------------------------------------+
// Triangle wave generator for smooth axis movement
//--------------------------------------------------------------------+

// Generate triangle wave between -127 and 127
// Enhanced triangle wave generator with different patterns
int8_t triangle_wave(uint32_t time_ms, uint32_t period_ms, int8_t amplitude) {
		uint32_t phase = time_ms % period_ms;
		uint32_t half_period = period_ms / 2;
		
		if (phase < half_period) {
				// Rising from -amplitude to amplitude
				return (int8_t)(-amplitude + (2 * amplitude * phase / half_period));
		} else {
				// Falling from amplitude to -amplitude
				return (int8_t)(amplitude - (2 * amplitude * (phase - half_period) / half_period));
		}
}

static void send_joystick_report(void)
{
    // skip if hid is not ready yet
    if ( !tud_hid_ready() ) return;

    static uint32_t start_ms = 0;
    uint32_t current_ms = board_millis();
    
    // Initialize start time on first call
    if (start_ms == 0) {
        start_ms = current_ms;
    }
    
    uint32_t elapsed_ms = current_ms - start_ms;
    
    // Create joystick report
    hid_joystick_report_t report = {0};
    
    // One-hot test pattern - cycles through each button individually every 200ms
//	uint32_t button_index = (elapsed_ms / 200) % 56;  // Cycle through 0-55 every 11.2 seconds

	for( uint32_t byte_index = 0; byte_index < sizeof(report.buttons)/sizeof(report.buttons[0]) ; byte_index++ )
		report.buttons[byte_index] = 0; // clear all buttons

	for( uint32_t button_index = 0; button_index < button_count ; button_index++ ) {
		
		// Set only one button at a time using bit operations
		uint32_t byte_index = button_index / 8;
		uint32_t bit_index = button_index % 8;
		if( get_button( button_index ) )
			report.buttons[byte_index] |= (1 << bit_index); // add pressed button
	}
	
	// Four axes with different patterns
	#if 0
    report.a = triangle_wave(elapsed_ms, 3000, 127);        // A: full range, 3s period
    report.b = triangle_wave(elapsed_ms + 750, 2500, 100);  // B: ±100, 2.5s period, offset
    report.c = triangle_wave(elapsed_ms + 1500, 4000, 80);  // C: ±80, 4s period, offset
    report.d = triangle_wave(elapsed_ms + 2250, 3500, 60);  // D: ±60, 3.5s period, offset
    #endif
	report.a = 0;
	report.b = 0;
	report.c = 0;
	report.d = 0;
	
    // Send the joystick report
    tud_hid_report(1, &report, sizeof(report));
}



// Every 10ms, send joystick report
void hid_task(void)
{
	// Poll every 10ms
	const uint32_t interval_ms = 10;
	static uint32_t start_ms = 0;

	if ( board_millis() - start_ms < interval_ms) return; // not enough time
	start_ms += interval_ms;

	// Send our custom joystick report
	send_joystick_report();
}

// Invoked when sent REPORT successfully to host
void tud_hid_report_complete_cb(uint8_t instance, uint8_t const* report, uint16_t len)
{
	(void) instance;
	(void) len;
}

// Invoked when received GET_REPORT control request
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen)
{
	(void) instance;
	(void) report_id;
	(void) report_type;
	(void) buffer;
	(void) reqlen;
	return 0;
}

// Invoked when received SET_REPORT control request
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize)
{
	(void) instance;
	(void) report_id;
	(void) report_type;
	(void) buffer;
	(void) bufsize;
}