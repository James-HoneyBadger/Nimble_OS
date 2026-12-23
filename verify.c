#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/sim_io.h>
#include <simavr/avr_ioport.h>
#include <simavr/avr_uart.h>
#include <simavr/avr_adc.h>

static avr_t *a;
static avr_irq_t *uart_in,*adc_in;
static unsigned adc_mv=5000, checks,failures;
static char serial[8192];static size_t used;
static unsigned cs=1,clk,din,bits,words,malformed;static uint16_t shift;
static uint8_t matrix[16];
static unsigned pin_b,pin_d,lcd_half,lcd_first,lcd_mode,lcd_addr,lcd_cgram;
/* Observe direction/PORTB write notifications. Bit 2 is D10. */
static unsigned d10_events,d10_violations;
static void d10_monitor(struct avr_irq_t *irq,uint32_t v,void *p){
    (void)irq;(void)p;d10_events++;
    if(v & 4u)d10_violations++;
}

static char lcd[128];static unsigned cgram_writes;
static void uart_out(struct avr_irq_t *i,uint32_t v,void *p){(void)i;(void)p;if(used+1<sizeof serial){serial[used++]=(char)(v&255);serial[used]=0;}}
static void adc_trigger(struct avr_irq_t *i,uint32_t v,void *p){(void)i;(void)v;(void)p;avr_raise_irq(adc_in,adc_mv);}
static void data_pin(struct avr_irq_t *i,uint32_t v,void *p){(void)i;(void)p;din=v&1u;}
static void clock_pin(struct avr_irq_t *i,uint32_t v,void *p){(void)i;(void)p;unsigned n=v&1;if(n&&!clk&&!cs){shift=(shift<<1)|din;bits++;}clk=n;}
static void select_pin(struct avr_irq_t *i,uint32_t v,void *p){(void)i;(void)p;unsigned n=v&1;if(n&&!cs){if(bits==16){words++;if((shift>>8)<16)matrix[shift>>8]=shift&255;}else if(bits)malformed++;shift=bits=0;}cs=n;}
static void port_d(struct avr_irq_t *i,uint32_t v,void *p){(void)i;unsigned bit=(unsigned)(uintptr_t)p;if(v&1)pin_d|=1u<<bit;else pin_d&=~(1u<<bit);}
static void lcd_data(unsigned b,unsigned rs){
    if(rs){if(lcd_cgram)cgram_writes++;if(!lcd_cgram&&lcd_addr<128)lcd[lcd_addr]=(char)b;lcd_addr=(lcd_addr+1)&127;}
    else if(b&128){lcd_addr=b&127;lcd_cgram=0;}
    else if(b&64){lcd_addr=b&63;lcd_cgram=1;}
    else if(b==1){memset(lcd,' ',128);lcd_addr=0;lcd_cgram=0;}
}
static void port_b(struct avr_irq_t *i,uint32_t v,void *p){(void)i;unsigned bit=(unsigned)(uintptr_t)p,old=pin_b;if(v&1)pin_b|=1u<<bit;else pin_b&=~(1u<<bit);
    if(bit==1&&(old&2)&&!(pin_b&2)){unsigned n=(pin_d>>4)&15;if(!lcd_mode){if(n==2){lcd_mode=1;lcd_half=0;}return;}
        if(!lcd_half){lcd_first=n;lcd_half=1;}else{lcd_data((lcd_first<<4)|n,pin_b&1);lcd_half=0;}}
}
static void run(unsigned ms){uint64_t limit=a->cycle+(uint64_t)ms*16000;while(a->cycle<limit){if(avr_run(a)==cpu_Crashed){fprintf(stderr,"AVR crashed\n");exit(2);}}}
static void clear(void){used=0;serial[0]=0;}
static void send(const char *s){clear();for(;*s;s++){avr_raise_irq(uart_in,(unsigned char)*s);run(3);}avr_raise_irq(uart_in,'\n');run(180);}
static void check(int ok,const char *what){checks++;if(!ok){failures++;fprintf(stderr,"FAIL %s [serial=%s]\n",what,serial);}else printf("PASS %s\n",what);}
static void expect(const char *s,const char *token){send(s);check(strstr(serial,token)!=NULL,s);}
static void btn(unsigned mv){adc_mv=mv;run(110);adc_mv=5000;run(110);}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    int is_matrix=!strcmp(argv[2],"matrix");
    elf_firmware_t f={0};if(elf_read_firmware(argv[1],&f)<0)return 2;
    a=avr_make_mcu_by_name("atmega328p");if(!a||avr_init(a)<0)return 2;
    a->frequency=16000000;a->vcc=a->avcc=a->aref=5000;avr_load_firmware(a,&f);
    uart_in=avr_io_getirq(a,AVR_IOCTL_UART_GETIRQ('0'),UART_IRQ_INPUT);
    avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_UART_GETIRQ('0'),UART_IRQ_OUTPUT),uart_out,0);
    if(is_matrix){
        avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),2),select_pin,0);
        avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),3),data_pin,0);
        avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),5),clock_pin,0);
    }else{
        avr_irq_t *dir=avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),IOPORT_IRQ_DIRECTION_ALL);
        avr_irq_t *port=avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),IOPORT_IRQ_REG_PORT);
        if(!dir||!port)return 2;
        avr_irq_register_notify(dir,d10_monitor,0);
        avr_irq_register_notify(port,d10_monitor,0);
        adc_in=avr_io_getirq(a,AVR_IOCTL_ADC_GETIRQ,ADC_IRQ_ADC0);
        avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_ADC_GETIRQ,ADC_IRQ_OUT_TRIGGER),adc_trigger,0);
        for(unsigned i=4;i<8;i++)avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('D'),i),port_d,(void*)(uintptr_t)i);
        for(unsigned i=0;i<2;i++)avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('B'),i),port_b,(void*)(uintptr_t)i);
    }
    run(350);check(strstr(serial,"READY")!=NULL,"boot");
    if(!is_matrix){
        check(d10_events && !d10_violations && !(a->data[0x24]&4) && !(a->data[0x25]&4),"D10 high impedance at startup (DDRB/PORTB)");
        if(getenv("D10_ONLY")){
            printf("D10 events %u violations %u\n",d10_events,d10_violations);
            avr_terminate(a);return failures?1:0;
        }
    }
    if(is_matrix)check(words>=22&&!malformed&&matrix[0x0f]==0&&matrix[0x0c]==1&&matrix[0x09]==0&&matrix[0x0b]==7&&matrix[0x0a]==1,"MAX7219 init and startup frame");
    else {check(!memcmp(lcd,"Nimble/OS",9)&&!memcmp(lcd+64,"Tessera",7),"LCD boot menu through GPIO");btn(1600);check(!memcmp(lcd+64,"Reaction",8),"LCD DOWN key selects Reaction");btn(3300);check(!memcmp(lcd,"Reaction",8),"LCD SELECT opens Reaction");btn(2200);btn(650);btn(3300);check(cgram_writes>=64&&!memcmp(lcd+5,"Tessera",7),"LCD Tessera full custom glyph graphics");btn(2200);}
    expect("menu","Settings");expect("diag",is_matrix?"PROFILE MAX7219":"PROFILE LCD");expect("gpio","D2 INPUT");
    expect("led 1",is_matrix?"RESERVED":"LED OK");expect("led 0",is_matrix?"RESERVED":"LED OK");
    expect("pause","PAUSE");expect("block","FRAME 0000060600000000");expect("step","FRAME 0000060600000000");
    if(is_matrix)check(matrix[3]==6&&matrix[4]==6&&!malformed,"stable block actual matrix registers");
    expect("blinker","FRAME 0000001c00000000");expect("step","FRAME 0000080808000000");expect("step","FRAME 0000001c00000000");
    expect("life","FRAME 0002040700000000");
    for(int j=0;j<3;j++)send("step");
    expect("step","FRAME 000004080e000000");
    expect("wrap 1","WRAP 1");expect("edge","FRAME 8300000000000000");expect("step","FRAME 0101000000000001");
    expect("wrap 0","WRAP 0");expect("edge","FRAME 8300000000000000");expect("step","FRAME 0000000000000000");
    expect("speed 6","SPEED 6");expect("speed 7","ERROR UNKNOWN COMMAND");expect("save","SAVED");
    expect("stopwatch reset","STOPWATCH MS 0");expect("stopwatch start","STOPWATCH MS");run(250);expect("stopwatch stop","STOPWATCH MS");
    expect("reaction start","WAIT");expect("reaction press","TOO SOON");expect("reaction start","WAIT");clear();run(2500);check(strstr(serial,"GO")!=NULL,"reaction delayed cue");expect("reaction press","REACTION MS");
    send("memory start");char *seq=strstr(serial,"SEQUENCE ");char keys[5]={0};if(seq)memcpy(keys,seq+9,4);check(keys[0]>='1'&&keys[0]<='4',"memory sequence");run(2700);for(int j=0;j<4;j++){char cmd[]="memory 1";cmd[7]=keys[j];send(cmd);}check(strstr(serial,"YOU WIN")!=NULL,"memory correct sequence");
    send("memory start");seq=strstr(serial,"SEQUENCE ");char wrong[]="memory 1";if(seq&&seq[9]=='1')wrong[7]='2';run(2700);expect(wrong,"OOPS");
    expect("unknown","ERROR UNKNOWN COMMAND");expect("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx","ERROR LINE TOO LONG");expect("diag","UPTIME MS");
    expect("random","FRAME ");expect("run","RUN");run(30000);expect("pause","PAUSE");
    send("diag");char *g=strstr(serial,"GENERATION ");check(g&&strtoul(g+11,0,10)>=450,"30 simulated seconds endurance at fastest Life speed");
    if(is_matrix)check(!malformed&&words>3500,"endurance MAX7219 transfers");
    expect("frame","FRAME ");
    clear();avr_reset(a);run(350);check(strstr(serial,"READY")!=NULL,"reset boot");expect("settings","SPEED 6");check(strstr(serial,"WRAP 0")!=NULL,"EEPROM setting retained");
    if(!is_matrix){
        check(d10_events>100 && !d10_violations && !(a->data[0x24]&4) && !(a->data[0x25]&4),"D10 remains high impedance throughout tests and reset");
        printf("D10 register notifications %u, violations %u\n",d10_events,d10_violations);
    }
    printf("%u checks, %u failures\n",checks,failures);avr_terminate(a);return failures?1:0;
}
