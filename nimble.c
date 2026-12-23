#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <util/atomic.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "max7219.h"

#ifndef MATRIX
#define MATRIX 0
#endif
extern uint8_t life_wrap;
static volatile uint32_t ticks;
static volatile uint8_t rx_head,rx_tail,rx_lost,rx_buffer[64];
ISR(USART_RX_vect){
    uint8_t c=UDR0, next=(rx_head+1)&63;
    if(next==rx_tail)rx_lost=1;else{rx_buffer[rx_head]=c;rx_head=next;}
}
static int16_t getch(void){
    int16_t c=-1;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
        if(rx_head!=rx_tail){c=rx_buffer[rx_tail];rx_tail=(rx_tail+1)&63;}
    }
    return c;
}
ISR(TIMER0_COMPA_vect){ ticks++; }
static uint32_t now(void){ uint32_t t; ATOMIC_BLOCK(ATOMIC_RESTORESTATE){t=ticks;} return t; }
static void tx(char c){while(!(UCSR0A&_BV(UDRE0))){} UDR0=c;}
static void out(const char *s){while(*s)tx(*s++);}
static void line(const char *s){out(s);out("\r\n");}
static void number(uint32_t n){char s[11];ultoa(n,s,10);out(s);}
static void value(const char *label,uint32_t n){out(label);number(n);out("\r\n");}
static uint8_t EEMEM saved_magic, saved_speed, saved_wrap;
static uint8_t speed=3, running=0, board[8];
#if !MATRIX
static uint8_t menu,screen=255,pattern;
#endif
static uint32_t generation,last_step,watch_start,watch_elapsed;
static uint8_t watching,react,mem_active,mem_index,mem_len,sequence[8];
static uint32_t react_at,react_time,random_state=0x2425,mem_next;
static uint8_t mem_show;
static const char *const names[]={"Tessera","Reaction","Memory","Diagnostics","GPIO","Stopwatch","Settings"};
static const uint16_t intervals[]={1000,750,500,250,125,63};
static uint8_t rnd(void){random_state=random_state*1664525UL+1013904223UL;return random_state>>24;}

#if !MATRIX
/* Standard 1602 keypad shield: RS D8, E D9, data D4..D7, buttons A0.
 * The original binary's physical wiring could not be fully recovered. */
static void lcd_nibble(uint8_t n){
    PORTD=(PORTD&0x0f)|((n&0xf)<<4);
    PORTB|=_BV(PB1);_delay_us(2);PORTB&=~_BV(PB1);_delay_us(50);
}
static void lcd_byte(uint8_t value,uint8_t data){
    if(data)PORTB|=_BV(PB0);else PORTB&=~_BV(PB0);
    lcd_nibble(value>>4);lcd_nibble(value);
}
static void lcd_text(const char *a,const char *b){
    lcd_byte(0x80,0);
    for(uint8_t i=0;i<16;i++){lcd_byte(*a?*a++:' ',1);}
    lcd_byte(0xc0,0);
    for(uint8_t i=0;i<16;i++){lcd_byte(*b?*b++:' ',1);}
}
static void lcd_init(void){
    DDRD|=0xf0; DDRB|=_BV(PB0)|_BV(PB1)|_BV(PB2);
    PORTB&=~(_BV(PB0)|_BV(PB1));PORTB|=_BV(PB2);
    _delay_ms(40);lcd_nibble(3);_delay_ms(5);lcd_nibble(3);lcd_nibble(3);lcd_nibble(2);
    lcd_byte(0x28,0);lcd_byte(0x0c,0);lcd_byte(0x06,0);lcd_byte(1,0);_delay_ms(2);
    ADMUX=_BV(REFS0);ADCSRA=_BV(ADEN)|_BV(ADPS2)|_BV(ADPS1)|_BV(ADPS0);
}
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
static void seed(uint8_t p){
    memset(board,0,8);
#if !MATRIX
    pattern=p;
#endif
    generation=0;
    if(p==0){board[1]=2;board[2]=4;board[3]=7;}
    else if(p==1){board[2]=6;board[3]=6;}
    else if(p==2)board[3]=0x1c;
    else if(p==3){for(uint8_t i=0;i<8;i++)board[i]=rnd()&rnd();}
    else if(p==4)board[0]=0x83;
    last_step=now();
}
static void show(void){
#if MATRIX
    matrix_show(board);
#endif
}
static void frame_report(void){
    static const char hex[]="0123456789abcdef";
    out("FRAME ");for(uint8_t i=0;i<8;i++){tx(hex[board[i]>>4]);tx(hex[board[i]&15]);}out("\r\n");
}
static void step(void){life_step(board);generation++;show();last_step=now();}
static void settings(void){value("SPEED ",speed);value("WRAP ",life_wrap);}
static void save(void){eeprom_update_byte(&saved_speed,speed);eeprom_update_byte(&saved_wrap,life_wrap);eeprom_update_byte(&saved_magic,0x4e);line("SAVED");}
static void reaction_start(void){react=1;react_at=now()+1000+(rnd()&0x7f)*10;line("WAIT");}
static void reaction_press(void){
    if(react==1){react=0;line("TOO SOON");}
    else if(react==2){react=0;value("REACTION MS ",now()-react_time);}
    else line("START FIRST");
}
static void memory_start(void){
    mem_active=1;mem_index=0;mem_len=4;mem_show=1;mem_next=now()+600;
    out("SEQUENCE ");for(uint8_t i=0;i<mem_len;i++){sequence[i]=rnd()%4+1;tx('0'+sequence[i]);}out("\r\n");
}
static void memory_key(uint8_t key){
    if(!mem_active){line("START FIRST");return;}
    if(mem_show){line("WAIT");return;}
    if(key!=sequence[mem_index]){mem_active=0;line("OOPS");return;}
    if(++mem_index==mem_len){mem_active=0;line("YOU WIN");}else line("CORRECT");
}
static void stopwatch(uint8_t action){
    uint32_t t=now();
    if(action==1&&!watching){watching=1;watch_start=t;}
    if(action==2&&watching){watch_elapsed+=t-watch_start;watching=0;}
    if(action==3){watch_elapsed=0;watch_start=t;}
    value("STOPWATCH MS ",watch_elapsed+(watching?t-watch_start:0));
}
static void command(char *s){
    if(!strcmp(s,"help"))line("help menu life seed block blinker edge random run pause step frame speed 1..6 wrap 0|1 save settings stopwatch start|stop|reset|status gpio led 0|1 diag reaction start|press memory start|1..4");
    else if(!strcmp(s,"menu")){for(uint8_t i=0;i<7;i++)line(names[i]);}
    else if(!strcmp(s,"life")||!strcmp(s,"seed")){running=0;seed(0);show();frame_report();}
    else if(!strcmp(s,"block")){running=0;seed(1);show();frame_report();}
    else if(!strcmp(s,"blinker")){running=0;seed(2);show();frame_report();}
    else if(!strcmp(s,"edge")){running=0;seed(4);show();frame_report();}
    else if(!strcmp(s,"random")){running=0;seed(3);show();frame_report();}
    else if(!strcmp(s,"run")){running=1;last_step=now();line("RUN");}
    else if(!strcmp(s,"pause")){running=0;line("PAUSE");}
    else if(!strcmp(s,"step")){running=0;step();frame_report();}
    else if(!strcmp(s,"frame"))frame_report();
    else if(!strncmp(s,"speed ",6)&&s[6]>='1'&&s[6]<='6'&&!s[7]){speed=s[6]-'0';settings();}
    else if(!strncmp(s,"wrap ",5)&&(s[5]=='0'||s[5]=='1')&&!s[6]){life_wrap=s[5]-'0';settings();}
    else if(!strcmp(s,"settings"))settings();
    else if(!strcmp(s,"save"))save();
    else if(!strcmp(s,"diag")){value("UPTIME MS ",now());value("GENERATION ",generation);line(MATRIX?"PROFILE MAX7219":"PROFILE LCD");}
    else if(!strcmp(s,"gpio"))value("D2 INPUT ",!!(PIND&_BV(PD2)));
    else if(!strcmp(s,"led 0")||!strcmp(s,"led 1")){
#if MATRIX
        line("D13 RESERVED FOR MAX7219 CLK");
#else
        if(s[4]=='1')PORTB|=_BV(PB5);else PORTB&=~_BV(PB5);line("LED OK");
#endif
    }
    else if(!strcmp(s,"stopwatch start"))stopwatch(1);
    else if(!strcmp(s,"stopwatch stop"))stopwatch(2);
    else if(!strcmp(s,"stopwatch reset"))stopwatch(3);
    else if(!strcmp(s,"stopwatch status"))stopwatch(0);
    else if(!strcmp(s,"reaction start"))reaction_start();
    else if(!strcmp(s,"reaction press"))reaction_press();
    else if(!strcmp(s,"memory start"))memory_start();
    else if(!strncmp(s,"memory ",7)&&s[7]>='1'&&s[7]<='4'&&!s[8])memory_key(s[7]-'0');
    else line("ERROR UNKNOWN COMMAND");
}
#if !MATRIX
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
static void render(void){
    char a[17],b[17];
    if(screen==255){lcd_text("Nimble/OS",names[menu]);return;}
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
            const char *label=row?(running?"RUN ":"PAUSE "):"Tessera ";
            for(uint8_t x=0;x<11;x++)lcd_byte(*label?*label++:' ',1);
        }
    }
    else if(screen==1)lcd_text("Reaction",react==1?"Wait...":react==2?"GO! SELECT NOW":"SELECT to start");
    else if(screen==2){if(mem_active&&mem_show){a[0]='0'+sequence[mem_show-1];a[1]=0;lcd_text("Repeat sequence",a);}else lcd_text("Memory",mem_active?"Enter sequence":"SELECT to start");}
    else if(screen==3){ultoa(now()/1000,b,10);lcd_text("Uptime:",b);}
    else if(screen==4)lcd_text(PIND&_BV(PD2)?"D2 input: 1":"D2 input: 0",PORTB&_BV(PB5)?"D13 LED: ON":"D13 LED: OFF");
    else if(screen==5){ultoa(watch_elapsed+(watching?now()-watch_start:0),b,10);lcd_text("Stopwatch ms",b);}
    else {strcpy(a,"UP speed: ");a[10]='0'+speed;a[11]=0;lcd_text(a,life_wrap?"RIGHT wrap: ON":"RIGHT wrap: OFF");}
}
#endif
int main(void){
    UBRR0H=0;UBRR0L=103;UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);
    DDRD&=~_BV(PD2);PORTD|=_BV(PD2);
    TCCR0A=_BV(WGM01);TCCR0B=_BV(CS01)|_BV(CS00);OCR0A=249;TIMSK0=_BV(OCIE0A);sei();
    if(eeprom_read_byte(&saved_magic)==0x4e){uint8_t s=eeprom_read_byte(&saved_speed),w=eeprom_read_byte(&saved_wrap);if(s>=1&&s<=6)speed=s;if(w<=1)life_wrap=w;}
#if MATRIX
    matrix_init();seed(0);show();running=1;
#else
    DDRB|=_BV(PB5);lcd_init();seed(0);render();
#endif
    line(MATRIX?"Nimble/OS MAX7219":"Nimble/OS LCD");line("READY");
    char buf[40];uint8_t n=0,overflow=0;
#if !MATRIX
    uint8_t prev=0,stable=0,pressed=0;uint32_t poll=0,draw=0;
#endif
    for(;;){
        uint32_t t=now();
        if(rx_lost){ATOMIC_BLOCK(ATOMIC_RESTORESTATE){rx_lost=0;rx_tail=rx_head;}n=0;overflow=1;line("ERROR RX OVERFLOW");}
        int16_t ch=getch();if(ch>=0){char c=(char)ch;if(c=='\r'||c=='\n'){if(overflow)line("ERROR LINE TOO LONG");else if(n){buf[n]=0;command(buf);}n=overflow=0;}
            else if(!overflow){if(c==8||c==127){if(n)n--;}else if(n<sizeof(buf)-1)buf[n++]=c;else overflow=1;}}
        if(running&&(uint32_t)(t-last_step)>=intervals[speed-1])step();
        if(react==1&&(int32_t)(t-react_at)>=0){react=2;react_time=t;line("GO");}
        if(mem_active&&mem_show&&(int32_t)(t-mem_next)>=0){if(mem_show==mem_len){mem_show=0;line("REPEAT");}else{mem_show++;mem_next=t+600;}}
#if !MATRIX
        if((uint32_t)(t-poll)>=20){poll=t;uint8_t k=button_read();if(k==prev){if(stable<3)stable++;}else{prev=k;stable=0;}if(stable==2&&k!=pressed){pressed=k;if(k){ui(k);render();}}}
        if((uint32_t)(t-draw)>=250){draw=t;render();}
#endif
    }
}
