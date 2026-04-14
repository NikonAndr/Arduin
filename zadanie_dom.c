#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef _BV
#define _BV(bit) (1 << (bit))
#endif

#ifndef sbi
#define sbi(reg, bit) reg |= _BV(bit)
#endif

#ifndef cbi
#define cbi(reg, bit) reg &= ~_BV(bit)
#endif

const uint8_t seg_tab[10] = {
    0b00111111,
    0b00000110,
    0b01011011,
    0b01001111,
    0b01100110,
    0b01101101,
    0b01111101,
    0b00000111,
    0b01111111,
    0b01101111
};

volatile uint16_t display_value = 0;

#define BUZZER_DDR   DDRB
#define BUZZER_PORT  PORTB
#define BUZZER_PIN   PB4

static void buzzer_on()  { sbi(BUZZER_PORT, BUZZER_PIN); }
static void buzzer_off() { cbi(BUZZER_PORT, BUZZER_PIN); }

static void all_digits_off()
{
    cbi(PORTC, PC0);
    cbi(PORTC, PC1);
    cbi(PORTC, PC2);
    cbi(PORTC, PC3);
}

void display_service(void)
{
    static uint8_t current_digit = 0;
    uint8_t value;

    switch (current_digit) {
        case 0: value = (display_value / 1000) % 10; break;
        case 1: value = (display_value / 100) % 10; break;
        case 2: value = (display_value / 10) % 10; break;
        case 3: value = display_value % 10; break;
        default: value = 0; break;
    }

    all_digits_off();
    PORTD = seg_tab[value];

    switch (current_digit) {
        case 0: sbi(PORTC, PC0); break;
        case 1: sbi(PORTC, PC1); break;
        case 2: sbi(PORTC, PC2); break;
        case 3: sbi(PORTC, PC3); break;
    }

    current_digit++;
    if (current_digit > 3) current_digit = 0;
}

static bool pressed(uint8_t bit)
{
    return bit_is_clear(PINB, bit);
}

int main()
{
    DDRD = 0xFF;
    PORTD = 0x00;

    sbi(DDRC, PC0);
    sbi(DDRC, PC1);
    sbi(DDRC, PC2);
    sbi(DDRC, PC3);
    all_digits_off();

    cbi(DDRB, PB0);
    cbi(DDRB, PB1);
    cbi(DDRB, PB2);
    cbi(DDRB, PB3);

    sbi(PORTB, PB0);
    sbi(PORTB, PB1);
    sbi(PORTB, PB2);
    sbi(PORTB, PB3);

    sbi(BUZZER_DDR, BUZZER_PIN);
    buzzer_off();

    uint16_t set_time = 0;
    uint16_t current_time = 0;

    bool countdown = false;

    bool prev_sw1 = false;
    bool prev_sw2 = false;
    bool prev_sw3 = false;
    bool prev_sw4 = false;

    uint32_t counter_1s = 0;
    uint32_t buzzer_counter = 0;

    while (1)
    {
        display_service();

        bool sw1 = pressed(PB0);
        bool sw2 = pressed(PB1);
        bool sw3 = pressed(PB2);
        bool sw4 = pressed(PB3);

        if (!countdown)
        {
            display_value = set_time;

            if (sw1 && !prev_sw1 && set_time > 0)
                set_time--;

            if (sw2 && !prev_sw2 && set_time < 9999)
                set_time++;

            if (sw3 && !prev_sw3)
                set_time = 0;

            if (sw4 && !prev_sw4 && set_time > 0)
            {
                current_time = set_time;
                countdown = true;
                counter_1s = 0;
            }
        }
        else
        {
            display_value = current_time;

            if (sw3)
            {
                countdown = false;
                set_time = 0;
                current_time = 0;
                buzzer_off();
            }

            counter_1s++;

            if (counter_1s > 30000)
            {
                counter_1s = 0;

                if (current_time > 0)
                    current_time--;

                if (current_time == 0)
                {
                    countdown = false;
                    buzzer_on();
                    buzzer_counter = 0;
                }
            }
        }

        if (!countdown && current_time == 0 && buzzer_counter < 60000)
        {
            buzzer_counter++;
        }
        else if (buzzer_counter >= 60000)
        {
            buzzer_off();
            set_time = 0;
        }

        prev_sw1 = sw1;
        prev_sw2 = sw2;
        prev_sw3 = sw3;
        prev_sw4 = sw4;
    }
}
