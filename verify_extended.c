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
    expect("settings","SPEED 3");check(strstr(serial,"WRAP 1")!=NULL,"factory defaults");
    expect("pause","PAUSE");
    expect("speed 1","SPEED 1");expect("block","FRAME 0000060600000000");
    expect("run","RUN");send("diag");
    check(strstr(serial,"GENERATION 0\r\n")!=NULL,"no premature generation after run");
    expect("pause","PAUSE");
    static const unsigned periods[]={1000,750,500,250,125,63};
    for(unsigned i=0;i<6;i++){
        char sc[]="speed 1", label[100];sc[6]=(char)('1'+i);
        send(sc);check(strstr(serial,sc[6]=='1'?"SPEED 1":sc[6]=='2'?"SPEED 2":sc[6]=='3'?"SPEED 3":sc[6]=='4'?"SPEED 4":sc[6]=='5'?"SPEED 5":"SPEED 6")!=NULL,sc);
        expect("block","FRAME 0000060600000000");
        expect("run","RUN");run(3000);expect("pause","PAUSE");send("diag");
        char *p=strstr(serial,"GENERATION ");unsigned long n=p?strtoul(p+11,0,10):0;
        unsigned nominal=3190/periods[i];
        snprintf(label,sizeof label,"speed %u (%u ms): %lu generations; nominal %u",i+1,periods[i],n,nominal);
        check(p && n+4>=nominal && n<=nominal+2,label);
    }
    expect("speed 3x\b","SPEED 3");
    expect("speed 2x\177","SPEED 2");
    expect("wrap 1\r","WRAP 1");
    send("help");run(250);check(strstr(serial,"memory start|1..4")!=NULL,"complete flash-resident help text");
    expect("speed 6","SPEED 6");expect("wrap 0","WRAP 0");expect("save","SAVED");
    clear();avr_reset(a);run(350);check(strstr(serial,"READY")!=NULL,"reset boot");
    expect("settings","SPEED 6");check(strstr(serial,"WRAP 0")!=NULL,"EEPROM setting retained");
    if(!is_matrix){
        check(d10_events>100 && !d10_violations && !(a->data[0x24]&4) && !(a->data[0x25]&4),"D10 remains high impedance throughout tests and reset");
        printf("D10 register notifications %u, violations %u\n",d10_events,d10_violations);
    }
    printf("%u checks, %u failures\n",checks,failures);avr_terminate(a);return failures?1:0;
}
