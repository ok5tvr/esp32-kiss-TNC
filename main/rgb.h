#pragma once
enum { RGB_RX=1, RGB_TX=2, RGB_DIGI=4, RGB_TEST=8 };
static inline unsigned rgb_grb(unsigned event,unsigned percent){
    unsigned level=(percent*255+50)/100;
    return event&RGB_DIGI?level:event&RGB_TX?level<<8:level<<16;
}
