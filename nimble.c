/* Nimble/OS runtime - Copyright (c) 2026 Honey Badger Universe LLC. MIT. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <util/atomic.h>
/* Timer and UART divisors assume the stock 16 MHz UNO clock. */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#if F_CPU != 16000000UL
#error "Nimble/OS requires a 16 MHz ATmega328P clock"
#endif
#include <util/delay.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "max7219.h"

/* Select the hardware profile at compile time: MATRIX=1 for MAX7219,
 * MATRIX=0 (the upstream default) for the reconstructed LCD keypad shield. */
#ifndef MATRIX
#define MATRIX 0
#endif
extern uint8_t life_wrap;

/* Timer0 supplies a millisecond clock. The UART receive ISR fills a
 * 64-byte ring buffer; the foreground loop consumes it atomically. */
static volatile uint32_t ticks;
static volatile uint8_t rx_head,rx_tail,rx_lost,rx_buffer[64];
/* Record received bytes without blocking the interrupt handler. */

ISR(USART_RX_vect){
    /* Ring capacity is 63 bytes; one empty slot distinguishes full/empty. */
    uint8_t c = UDR0;
    uint8_t next = (rx_head + 1u) & 63u;
    if (next == rx_tail) {
        rx_lost = 1;
    } else {
        rx_buffer[rx_head] = c;
        rx_head = next;
    }
}
/* Return one queued character, or -1 when no data is waiting. */

static int16_t getch(void)
{
    int16_t c = -1;
    /* The interrupt and scheduler share the index and data. */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (rx_head != rx_tail) {
            c = rx_buffer[rx_tail];
            rx_tail = (rx_tail + 1u) & 63u;
        }
    }
    return c;
}
/* Keep multi-byte tick reads atomic on the 8-bit AVR. */
ISR(TIMER0_COMPA_vect){ ticks++; }
static uint32_t now(void)
{
    uint32_t t;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        t = ticks;
    }
    return t;
}
/* Blocking UART output; immutable messages live in flash, not SRAM. */
static void tx(char c)
{
    while (!(UCSR0A & _BV(UDRE0))) {}
    UDR0 = c;
}

static void out_P(PGM_P text)
{
    char c;
    while ((c = (char)pgm_read_byte(text++)) != '\0')
        tx(c);
}

static void newline(void)
{
    tx('\r');
    tx('\n');
}

static void line_P(PGM_P text)
{
    out_P(text);
    newline();
}

static void number(uint32_t n)
{
    char digits[11]; /* UINT32_MAX plus terminating NUL. */
    ultoa(n, digits, 10);
    for (const char *p = digits; *p; ++p)
        tx(*p);
}

static void value_P(PGM_P label, uint32_t n)
{
    out_P(label);
    number(n);
    newline();
}

/* PSTR is only used with string literals; dynamic buffers stay in RAM. */
#define OUT(s) out_P(PSTR(s))
#define LINE(s) line_P(PSTR(s))
#define VALUE(s, n) value_P(PSTR(s), (n))
/* EEPROM stores settings only after an explicit save. The board itself
 * needs eight bytes: one bit for each of the 64 LED cells. */
static uint8_t EEMEM saved_magic, saved_speed, saved_wrap;
static uint8_t speed=3, running=0, board[8];
#if !MATRIX
static uint8_t menu,screen=255,pattern;
#endif
static uint32_t generation,last_step,watch_start,watch_elapsed;
static uint8_t watching,react,mem_active,mem_index,mem_len,sequence[8];
static uint32_t react_at,react_time,random_state=0x2425,mem_next;
static uint8_t mem_show;
/* Seven application entries and six Life generation intervals in ms. */
static const char names[7][12] PROGMEM = {
    "Tessera", "Reaction", "Memory", "Diagnostics",
    "GPIO", "Stopwatch", "Settings"
};
static const uint16_t intervals[] PROGMEM = {1000, 750, 500, 250, 125, 63};
/* Small deterministic linear congruential generator for patterns/games. */
static uint8_t rnd(void){random_state=random_state*1664525UL+1013904223UL;return random_state>>24;}

#if !MATRIX
/* LCD profile: reconstructed standard 1602 keypad shield pinout.
 * RS D8, E D9, data D4..D7, buttons A0, backlight D10.
 * The previous revision passed a physical test with a protected D10 lead.
 * Verify the exact shield wiring, keypad thresholds and backlight behavior
 * on this revision before release. */
/* LCD-only: communicate over its four-bit parallel bus. */
static void lcd_nibble(uint8_t n){
    PORTD=(PORTD&0x0f)|((n&0xf)<<4);
    PORTB|=_BV(PB1);_delay_us(2);PORTB&=~_BV(PB1);_delay_us(50);
}
static void lcd_byte(uint8_t value,uint8_t data){
    if(data)PORTB|=_BV(PB0);else PORTB&=~_BV(PB0);
    lcd_nibble(value>>4);lcd_nibble(value);
}
/* Render exactly 16 characters; never read past the terminating NUL.
 * Flash and RAM addresses are distinct on AVR, even when both are char*. */
static void lcd_row(uint8_t address, const char *text, uint8_t flash)
{
    lcd_byte(address, 0);
    uint8_t ended = 0;
    for (uint8_t i = 0; i < 16; ++i) {
        char c = ' ';
        if (!ended) {
            c = flash ? (char)pgm_read_byte(text) : *text;
            if (c == '\0') {
                ended = 1;
                c = ' ';
            } else {
                ++text;
            }
        }
        lcd_byte(c, 1);
    }
}

static void lcd_text_P(PGM_P a, PGM_P b)
{
    lcd_row(0x80, a, 1);
    lcd_row(0xc0, b, 1);
}

static void lcd_text_PR(PGM_P a, const char *b)
{
    lcd_row(0x80, a, 1);
    lcd_row(0xc0, b, 0);
}
/* Initialize the display and ADC for the analog resistor-ladder keypad. */
static void lcd_init(void){
    /* D10 (PB2) is the shield backlight control on common 1602 boards.
     * Some shield revisions cannot tolerate an actively driven HIGH on this
     * pin. Keep it as an input with the internal pull-up disabled, allowing
     * the shield's own backlight circuit to establish its safe default.
     * The MAX7219 profile still uses D10/PB2 as its chip-select output. */
    DDRB &= (uint8_t)~_BV(PB2);
    PORTB &= (uint8_t)~_BV(PB2);
    DDRD |= 0xf0;
    DDRB |= _BV(PB0) | _BV(PB1);
    PORTB &= (uint8_t)~(_BV(PB0) | _BV(PB1));
    _delay_ms(40);lcd_nibble(3);_delay_ms(5);lcd_nibble(3);_delay_us(150);lcd_nibble(3);lcd_nibble(2);
    lcd_byte(0x28,0);lcd_byte(0x0c,0);lcd_byte(0x06,0);lcd_byte(1,0);_delay_ms(2);
    ADMUX=_BV(REFS0);ADCSRA=_BV(ADEN)|_BV(ADPS2)|_BV(ADPS1)|_BV(ADPS0);
}
/* Convert the sampled A0 voltage into a logical button identifier. */
static uint8_t button_read(void){
    ADCSRA|=_BV(ADSC);while(ADCSRA&_BV(ADSC)){} uint16_t n=ADC;
    if(n<60)return 1;
    if(n<200)return 2;
    if(n<400)return 3;
    if(n<600)return 4;
    if(n<800)return 5;
    return 0;
}
#endif
/* TesseraGrid Nano patterns: glider, block, blinker, random and edge.
 * Clear the old grid and reset the generation clock before seeding. */
static void seed(uint8_t p){
    memset(board,0,8);
#if !MATRIX
    pattern=p;
#endif
    generation=0;
    /* Each row is a bitmask, with bit x representing column x. The glider
     * occupies five cells; block and blinker provide deterministic tests. */
    if(p==0){board[1]=2;board[2]=4;board[3]=7;}
    else if(p==1){board[2]=6;board[3]=6;}
    else if(p==2)board[3]=0x1c;
    else if(p==3){for(uint8_t i=0;i<8;i++)board[i]=rnd()&rnd();}
    else if(p==4)board[0]=0x83;
    last_step=now();
}
/* Matrix output is direct; the LCD profile renders through its UI. */
static void show(void){
#if MATRIX
    matrix_show(board);
#endif
}
/* Serialize all eight row bytes as sixteen hexadecimal digits. */
static void frame_report(void)
{
    static const char hex[] PROGMEM = "0123456789abcdef";
    OUT("FRAME ");
    for (uint8_t i = 0; i < 8; ++i) {
        tx(pgm_read_byte(&hex[board[i] >> 4]));
        tx(pgm_read_byte(&hex[board[i] & 15]));
    }
    newline();
}
/* Advance one Life generation and update the hardware and timebase. */
static void step(void)
{
    life_step(board);
    ++generation;
    show();
    last_step = now();
}
/* Report and persist validated settings; magic marks initialized EEPROM. */
static void settings(void)
{
    VALUE("SPEED ", speed);
    VALUE("WRAP ", life_wrap);
}

static void save(void)
{
    eeprom_update_byte(&saved_speed, speed);
    eeprom_update_byte(&saved_wrap, life_wrap);
    eeprom_update_byte(&saved_magic, 0x4e);
    LINE("SAVED");
}
/* Reaction game: wait a pseudo-random interval, then measure response. */
static void reaction_start(void){react=1;react_at=now()+1000+(rnd()&0x7f)*10;LINE("WAIT");}
static void reaction_press(void){
    /* State 1: waiting; state 2: GO has been issued. */
    if(react==1){react=0;LINE("TOO SOON");}
    else if(react==2){react=0;VALUE("REACTION MS ",now()-react_time);}
    else LINE("START FIRST");
}
/* Memory game: present four digits, then check the user's answers. */
static void memory_start(void){
    mem_active=1;mem_index=0;mem_len=4;mem_show=1;mem_next=now()+600;
    OUT("SEQUENCE ");for(uint8_t i=0;i<mem_len;i++){sequence[i]=rnd()%4+1;tx('0'+sequence[i]);}newline();
}
static void memory_key(uint8_t key){
    /* Ignore input while showing the sequence; a mismatch ends the round. */
    if(!mem_active){LINE("START FIRST");return;}
    if(mem_show){LINE("WAIT");return;}
    if(key!=sequence[mem_index]){mem_active=0;LINE("OOPS");return;}
    if(++mem_index==mem_len){mem_active=0;LINE("YOU WIN");}else LINE("CORRECT");
}
/* Stopwatch accumulates elapsed time across starts and stops. */
static void stopwatch(uint8_t action){
    uint32_t t=now();
    if(action==1&&!watching){watching=1;watch_start=t;}
    if(action==2&&watching){watch_elapsed+=t-watch_start;watching=0;}
    if(action==3){watch_elapsed=0;watch_start=t;}
    VALUE("STOPWATCH MS ",watch_elapsed+(watching?t-watch_start:0));
}
/* Dispatch the newline-terminated serial command vocabulary. */
static void command(char *s){
    if(!strcmp_P(s, PSTR("help")))LINE("help menu life seed block blinker edge random run pause step frame speed 1..6 wrap 0|1 save settings stopwatch start|stop|reset|status gpio led 0|1 diag reaction start|press memory start|1..4");
    else if(!strcmp_P(s, PSTR("menu"))){for(uint8_t i=0;i<7;i++)line_P(names[i]);}
    else if(!strcmp_P(s, PSTR("life"))||!strcmp_P(s, PSTR("seed"))){running=0;seed(0);show();frame_report();}
    else if(!strcmp_P(s, PSTR("block"))){running=0;seed(1);show();frame_report();}
    else if(!strcmp_P(s, PSTR("blinker"))){running=0;seed(2);show();frame_report();}
    else if(!strcmp_P(s, PSTR("edge"))){running=0;seed(4);show();frame_report();}
    else if(!strcmp_P(s, PSTR("random"))){running=0;seed(3);show();frame_report();}
    else if(!strcmp_P(s, PSTR("run"))){running=1;last_step=now();LINE("RUN");}
    else if(!strcmp_P(s, PSTR("pause"))){running=0;LINE("PAUSE");}
    else if(!strcmp_P(s, PSTR("step"))){running=0;step();frame_report();}
    else if(!strcmp_P(s, PSTR("frame")))frame_report();
    else if(!strncmp_P(s, PSTR("speed "), 6)&&s[6]>='1'&&s[6]<='6'&&!s[7]){speed=s[6]-'0';settings();}
    else if(!strncmp_P(s, PSTR("wrap "), 5)&&(s[5]=='0'||s[5]=='1')&&!s[6]){life_wrap=s[5]-'0';settings();}
    else if(!strcmp_P(s, PSTR("settings")))settings();
    else if(!strcmp_P(s, PSTR("save")))save();
    else if(!strcmp_P(s, PSTR("diag"))){VALUE("UPTIME MS ",now());VALUE("GENERATION ",generation);line_P(MATRIX ? PSTR("PROFILE MAX7219") : PSTR("PROFILE LCD"));}
    else if(!strcmp_P(s, PSTR("gpio")))VALUE("D2 INPUT ",!!(PIND&_BV(PD2)));
    /* D13 is not available as a status LED when used as the matrix clock. */
    else if(!strcmp_P(s, PSTR("led 0"))||!strcmp_P(s, PSTR("led 1"))){
#if MATRIX
        LINE("D13 RESERVED FOR MAX7219 CLK");
#else
        if(s[4]=='1')PORTB|=_BV(PB5);else PORTB&=~_BV(PB5);LINE("LED OK");
#endif
    }
    else if(!strcmp_P(s, PSTR("stopwatch start")))stopwatch(1);
    else if(!strcmp_P(s, PSTR("stopwatch stop")))stopwatch(2);
    else if(!strcmp_P(s, PSTR("stopwatch reset")))stopwatch(3);
    else if(!strcmp_P(s, PSTR("stopwatch status")))stopwatch(0);
    else if(!strcmp_P(s, PSTR("reaction start")))reaction_start();
    else if(!strcmp_P(s, PSTR("reaction press")))reaction_press();
    else if(!strcmp_P(s, PSTR("memory start")))memory_start();
    else if(!strncmp_P(s, PSTR("memory "), 7)&&s[7]>='1'&&s[7]<='4'&&!s[8])memory_key(s[7]-'0');
    else LINE("ERROR UNKNOWN COMMAND");
}
#if !MATRIX
/* LCD-only: menu navigation and application-specific keypad actions. */
static void ui(uint8_t key){
    if(screen==255){
        if(key==2)menu=(menu+6)%7;else if(key==3)menu=(menu+1)%7;else if(key==5){screen=menu;if(screen==0){seed(0);running=1;}}
        return;
    }
    if(key==4 && !(screen==2 && mem_active && !mem_show)){running=0;screen=255;return;}
    switch(screen){
    case 0: if(key==5)running=!running;else if(key==1){seed((pattern+1)%4);show();}else if(key==2&&speed<6)speed++;else if(key==3&&speed>1)speed--;break;
    case 1: if(key==5){if(react)reaction_press();else reaction_start();}break;
    case 2: if(key==5)memory_start();else if(key>=1&&key<=4)memory_key(key);break;
    case 4: if(key==5)PORTB^=_BV(PB5);break;
    case 5: if(key==5)stopwatch(watching?2:1);else if(key==1)stopwatch(3);break;
    case 6: if(key==2&&speed<6)speed++;else if(key==3&&speed>1)speed--;else if(key==1)life_wrap^=1;else if(key==5)save();break;
    default:break;
    }
}
/* LCD-only: eight programmable glyphs represent the 8x8 Life board. */
static void render(void){
    char a[17],b[17];
    if(screen==255){lcd_text_P(PSTR("Nimble/OS"), names[menu]);return;}
    /* Split the Life grid into eight 2x4 tiles, one per HD44780 glyph.
     * Each original cell becomes two horizontal pixels by two scanlines. */
    if(screen==0){
        for(uint8_t tile=0;tile<8;tile++){
            lcd_byte(0x40+tile*8,0);
            for(uint8_t row=0;row<8;row++){
                uint8_t y=(tile/4)*4+row/2,x=(tile%4)*2;
                uint8_t pixels=(board[y]&_BV(x)?0x18:0)|(board[y]&_BV(x+1)?3:0);
                lcd_byte(pixels,1);
            }
        }
        for(uint8_t row=0;row<2;row++){
            lcd_byte(row?0xc0:0x80,0);
            for(uint8_t x=0;x<4;x++)lcd_byte(row*4+x,1);
            lcd_byte(' ',1);
            PGM_P label = row ? (running ? PSTR("RUN ") : PSTR("PAUSE ")) : PSTR("Tessera ");
            uint8_t ended = 0;
            for (uint8_t x = 0; x < 11; ++x) {
                char c = ended ? ' ' : (char)pgm_read_byte(label);
                if (c == '\0') { ended = 1; c = ' '; }
                if (!ended) ++label;
                lcd_byte(c, 1);
            }
        }
    }
    else if(screen==1)lcd_text_P(PSTR("Reaction"), react == 1 ? PSTR("Wait...") : react == 2 ? PSTR("GO! SELECT NOW") : PSTR("SELECT to start"));
    else if(screen==2){if(mem_active&&mem_show){a[0]='0'+sequence[mem_show-1];a[1]=0;lcd_text_PR(PSTR("Repeat sequence"), a);}else lcd_text_P(PSTR("Memory"), mem_active ? PSTR("Enter sequence") : PSTR("SELECT to start"));}
    else if(screen==3){ultoa(now()/1000,b,10);lcd_text_PR(PSTR("Uptime:"), b);}
    else if(screen==4)lcd_text_P(PIND & _BV(PD2) ? PSTR("D2 input: 1") : PSTR("D2 input: 0"), PORTB & _BV(PB5) ? PSTR("D13 LED: ON") : PSTR("D13 LED: OFF"));
    else if(screen==5){ultoa(watch_elapsed+(watching?now()-watch_start:0),b,10);lcd_text_PR(PSTR("Stopwatch ms"), b);}
    else {strcpy_P(a, PSTR("UP speed: "));a[10]='0'+speed;a[11]=0;
        lcd_row(0x80, a, 0);
        lcd_row(0xc0, life_wrap ? PSTR("RIGHT wrap: ON") : PSTR("RIGHT wrap: OFF"), 1);}
}
#endif
/* Set up UART at 9600 baud, Timer0 at 1 ms, inputs and the chosen display. */
int main(void){
    /* 16 MHz / (16 * (103 + 1)) is approximately 9600 baud, 8N1. */
    UBRR0H=0;UBRR0L=103;UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);
    DDRD&=~_BV(PD2);PORTD|=_BV(PD2);
    /* CTC mode: 16 MHz / 64 / (249 + 1) = 1000 interrupts per second. */
    TCCR0A=_BV(WGM01);TCCR0B=_BV(CS01)|_BV(CS00);OCR0A=249;TIMSK0=_BV(OCIE0A);sei();
    /* Restore valid saved settings; otherwise keep built-in defaults. */
    if(eeprom_read_byte(&saved_magic)==0x4e){uint8_t s=eeprom_read_byte(&saved_speed),w=eeprom_read_byte(&saved_wrap);if(s>=1&&s<=6)speed=s;if(w<=1)life_wrap=w;}
#if MATRIX
    /* MAX7219 boots directly into TesseraGrid Nano, without user input. */
    matrix_init();seed(0);show();running=1;
#else
    DDRB|=_BV(PB5);lcd_init();seed(0);render();
#endif
    /* The boot banner identifies the profile, followed by READY. */
    line_P(MATRIX ? PSTR("Nimble/OS MAX7219") : PSTR("Nimble/OS LCD"));LINE("READY");
    char buf[40];uint8_t n=0,overflow=0;
#if !MATRIX
    uint8_t prev=0,stable=0,pressed=0;uint32_t poll=0,draw=0;
#endif
    /* Cooperative foreground scheduler: serial input, Life, timers, games,
     * and (LCD profile only) debounced buttons and screen refresh. */
    for(;;){
        /* Reject receive and line-buffer overruns instead of executing a
         * truncated command. Backspace edits the current input line. */
        if (rx_lost) {
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
                rx_lost = 0;
                rx_tail = rx_head;
            }
            n = 0;
            overflow = 1;
            LINE("ERROR RX OVERFLOW");
        }
        int16_t ch = getch();
        if (ch >= 0) {
            char c = (char)ch;
            if (c == '\r' || c == '\n') {
                if (overflow) {
                    LINE("ERROR LINE TOO LONG");
                } else if (n) {
                    buf[n] = 0;
                    command(buf);
                }
                n = overflow = 0;
            } else if (!overflow) {
                if (c == 8 || c == 127) {
                    if (n) --n;
                } else if (n < sizeof(buf) - 1) {
                    buf[n++] = c;
                } else {
                    overflow = 1;
                }
            }
        }
        /* Commands may reset last_step or schedule a new game. Sample the
         * clock afterwards so unsigned elapsed time cannot underflow. */
        uint32_t t = now();
        /* Timed Life steps and game state transitions never require sleep. */
        /* Unsigned elapsed-time subtraction also handles tick rollover. */
        if (running && (uint32_t)(t - last_step) >= pgm_read_word(&intervals[speed - 1]))
            step();

        if (react == 1 && (int32_t)(t - react_at) >= 0) {
            react = 2;
            react_time = t;
            LINE("GO");
        }

        if (mem_active && mem_show && (int32_t)(t - mem_next) >= 0) {
            if (mem_show == mem_len) {
                mem_show = 0;
                LINE("REPEAT");
            } else {
                ++mem_show;
                mem_next = t + 600;
            }
        }
#if !MATRIX
        /* LCD only: sample the keypad every 20 ms; redraw every 250 ms. */
        if((uint32_t)(t-poll)>=20){poll=t;uint8_t k=button_read();if(k==prev){if(stable<3)stable++;}else{prev=k;stable=0;}if(stable==2&&k!=pressed){pressed=k;if(k){ui(k);render();}}}
        if((uint32_t)(t-draw)>=250){draw=t;render();}
#endif
    }
}
