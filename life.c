#include "max7219.h"
uint8_t life_wrap=1;
void life_step(uint8_t rows[8]) {
    uint8_t next[8]={0};
    for (uint8_t y=0;y<8;y++)
        for (uint8_t x=0;x<8;x++) {
            uint8_t n=0;
            for (int8_t dy=-1;dy<=1;dy++)
                for (int8_t dx=-1;dx<=1;dx++)
                    if(dx||dy) {
                        int8_t xx=x+dx, yy=y+dy;
                        if(!life_wrap && (xx<0||xx>7||yy<0||yy>7)) continue;
                        n += (rows[(yy+8)&7] >> ((xx+8)&7)) & 1u;
                    }
            uint8_t alive=(rows[y]>>x)&1u;
            if (n==3 || (alive && n==2)) next[y]|=(uint8_t)(1u<<x);
        }
    for (uint8_t y=0;y<8;y++) rows[y]=next[y];
}
