#include "ch32fun.h"

/*=============================================================================
 * TM1638 Clock Display - Shows HH:MM:SS time
 *
 * Hardware connections:
 *   - TM1638 Module: PD0 (CLK), PD3 (DIO), PD2 (STB)
 *   - Button mapping: SW1-SW4 decrease H/M/S, SW5-SW8 increase H/M/S
 *===========================================================================*/

// ============= TM1638 Configuration =============
#define TM1638_CLK_PIN  0
#define TM1638_DIO_PIN  3
#define TM1638_STB_PIN  2
#define TM1638_CLK_DELAY_US 5
#define TM1638_CMD_DATA     0x40
#define TM1638_CMD_DISPLAY  0x80
#define TM1638_CMD_ADDRESS  0xC0

// ============= Timing Configuration =============
#define MAIN_LOOP_DELAY_MS    20
#define TICKS_PER_SECOND      50  // 1000ms / 20ms

// ============= Global State Variables =============
uint8_t hours = 12;
uint8_t minutes = 0;
uint8_t seconds = 0;
uint32_t tick_counter = 0;
uint8_t last_buttons = 0;
uint32_t button_hold_counter = 0;
uint8_t display_buffer[16];

// ============= Function Prototypes =============
void tm1638_send_command(uint8_t cmd);
void tm1638_clear_display(void);
void tm1638_send_byte(uint8_t data);
uint8_t tm1638_read_byte(void);
void tm1638_update_clock_display(void);

// 7-segment digit patterns (0-9)
const uint8_t digit_segments[] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F, // 9
};

// Delay functions
void delay_us(uint32_t us) {
    uint32_t i;
    for(i = 0; i < us * 8; i++) {
        __asm__("nop");
    }
}

void delay_ms(uint32_t ms) {
    while(ms--) {
        delay_us(1000);
    }
}

// TM1638 functions
void tm1638_init(void) {
    RCC->APB2PCENR |= RCC_APB2Periph_GPIOD;

    // Configure pins as outputs
    GPIOD->CFGLR &= ~(0xF << (TM1638_CLK_PIN*4) | 0xF << (TM1638_DIO_PIN*4) | 0xF << (TM1638_STB_PIN*4));
    GPIOD->CFGLR |= (GPIO_CFGLR_OUT_10Mhz_PP << (TM1638_CLK_PIN*4)) |
                    (GPIO_CFGLR_OUT_10Mhz_PP << (TM1638_DIO_PIN*4)) |
                    (GPIO_CFGLR_OUT_10Mhz_PP << (TM1638_STB_PIN*4));

    // Set initial states
    GPIOD->BSHR = (1 << TM1638_STB_PIN) | (1 << TM1638_CLK_PIN);
    delay_us(10);

    // Configure display
    tm1638_send_command(TM1638_CMD_DATA | 0x00);  // Normal mode, auto address
    tm1638_send_command(TM1638_CMD_DISPLAY | 0x0F); // Display on, max brightness
    tm1638_clear_display();
}

void tm1638_send_byte(uint8_t data) {
    uint8_t i;
    for(i = 0; i < 8; i++) {
        GPIOD->BCR = (1 << TM1638_CLK_PIN);
        if(data & 0x01) {
            GPIOD->BSHR = (1 << TM1638_DIO_PIN);
        } else {
            GPIOD->BCR = (1 << TM1638_DIO_PIN);
        }
        data >>= 1;
        delay_us(TM1638_CLK_DELAY_US);
        GPIOD->BSHR = (1 << TM1638_CLK_PIN);
        delay_us(TM1638_CLK_DELAY_US);
    }
}

uint8_t tm1638_read_byte(void) {
    uint8_t i, data = 0;

    // Configure DIO as input
    GPIOD->CFGLR &= ~(0xF << (TM1638_DIO_PIN*4));
    GPIOD->CFGLR |= (GPIO_CFGLR_IN_FLOAT << (TM1638_DIO_PIN*4));

    for(i = 0; i < 8; i++) {
        GPIOD->BCR = (1 << TM1638_CLK_PIN);
        delay_us(TM1638_CLK_DELAY_US);
        data >>= 1;
        if(GPIOD->INDR & (1 << TM1638_DIO_PIN)) {
            data |= 0x80;
        }
        GPIOD->BSHR = (1 << TM1638_CLK_PIN);
        delay_us(TM1638_CLK_DELAY_US);
    }

    // Configure DIO back to output
    GPIOD->CFGLR &= ~(0xF << (TM1638_DIO_PIN*4));
    GPIOD->CFGLR |= (GPIO_CFGLR_OUT_10Mhz_PP << (TM1638_DIO_PIN*4));

    return data;
}

void tm1638_send_command(uint8_t cmd) {
    GPIOD->BCR = (1 << TM1638_STB_PIN);
    tm1638_send_byte(cmd);
    GPIOD->BSHR = (1 << TM1638_STB_PIN);
}

void tm1638_clear_display(void) {
    uint8_t i;
    GPIOD->BCR = (1 << TM1638_STB_PIN);
    tm1638_send_byte(TM1638_CMD_ADDRESS);
    for(i = 0; i < 16; i++) {
        tm1638_send_byte(0x00);
    }
    GPIOD->BSHR = (1 << TM1638_STB_PIN);
}

uint8_t tm1638_read_buttons(void) {
    uint8_t i, buttons = 0;

    GPIOD->BCR = (1 << TM1638_STB_PIN);
    tm1638_send_byte(0x42);  // Read key scan data

    for(i = 0; i < 4; i++) {
        uint8_t keys = tm1638_read_byte();
        if(keys & 0x01) buttons |= (1 << (i*2));
        if(keys & 0x10) buttons |= (1 << (i*2 + 1));
    }

    GPIOD->BSHR = (1 << TM1638_STB_PIN);
    return buttons;
}

void tm1638_update_clock_display(void) {
    uint8_t i;

    // Display format: HH. MM. SS (dots and spaces as separators)
    // Positions: 0=H1, 1=H2, 2=space, 3=M1, 4=M2, 5=space, 6=S1, 7=S2

    display_buffer[0] = digit_segments[hours / 10];
    display_buffer[2] = digit_segments[hours % 10] | 0x80;  // Add decimal point
    display_buffer[4] = 0x00;  // Space
    display_buffer[6] = digit_segments[minutes / 10];
    display_buffer[8] = digit_segments[minutes % 10] | 0x80;  // Add decimal point
    display_buffer[10] = 0x00;  // Space
    display_buffer[12] = digit_segments[seconds / 10];
    display_buffer[14] = digit_segments[seconds % 10];

    // LED addresses (odd bytes) - all off
    for(i = 0; i < 8; i++) {
        display_buffer[i*2 + 1] = 0x00;
    }

    // Send all data
    GPIOD->BCR = (1 << TM1638_STB_PIN);
    tm1638_send_byte(TM1638_CMD_ADDRESS);
    for(i = 0; i < 16; i++) {
        tm1638_send_byte(display_buffer[i]);
    }
    GPIOD->BSHR = (1 << TM1638_STB_PIN);
}

void process_buttons(uint8_t buttons) {
    // Button mapping:
    // SW1 (0x01): hours -1     SW2 (0x04): hours +1
    // SW3 (0x10): nothing      SW4 (0x40): minutes -1
    // SW5 (0x02): minutes +1   SW6 (0x08): nothing
    // SW7 (0x20): seconds -1   SW8 (0x80): seconds +1

    if(buttons & 0x01) {  // SW1: hours -1
        if(hours > 0) hours--;
        else hours = 23;
    }
    if(buttons & 0x04) {  // SW2: hours +1
        hours = (hours + 1) % 24;
    }
    if(buttons & 0x40) {  // SW4: minutes -1
        if(minutes > 0) minutes--;
        else minutes = 59;
    }
    if(buttons & 0x02) {  // SW5: minutes +1
        minutes = (minutes + 1) % 60;
    }
    if(buttons & 0x20) {  // SW7: seconds -1
        if(seconds > 0) seconds--;
        else seconds = 59;
    }
    if(buttons & 0x80) {  // SW8: seconds +1
        seconds = (seconds + 1) % 60;
    }
}

int main(void) {
    SystemInit();
    delay_us(10000);

    tm1638_init();
    tm1638_update_clock_display();

    // Main loop
    while(1) {
        // Read buttons
        uint8_t buttons = tm1638_read_buttons();

        // Process button presses
        if(buttons != last_buttons) {
            if(buttons) {
                process_buttons(buttons);
                button_hold_counter = 0;
            }
            last_buttons = buttons;
        } else if(buttons) {
            // Button held - repeat action
            button_hold_counter++;
            if(button_hold_counter > 25) {  // 500ms delay
                if((button_hold_counter % 5) == 0) {  // Repeat every 100ms
                    process_buttons(buttons);
                }
            }
        }

        // Update time
        tick_counter++;
        if(tick_counter >= TICKS_PER_SECOND) {
            tick_counter = 0;
            seconds++;
            if(seconds >= 60) {
                seconds = 0;
                minutes++;
                if(minutes >= 60) {
                    minutes = 0;
                    hours++;
                    if(hours >= 24) {
                        hours = 0;
                    }
                }
            }
        }

        // Update display
        tm1638_update_clock_display();

        delay_ms(MAIN_LOOP_DELAY_MS);
    }
}
