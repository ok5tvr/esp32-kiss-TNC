#include "main/rgb.h"
#include <assert.h>
int main(void){
    for(unsigned i=1;i<=100;i++){
        unsigned b=rgb_grb(RGB_DIGI,i);
        assert(b>0&&b<=255);
        assert(rgb_grb(RGB_TX,i)==b*256);
        assert(rgb_grb(RGB_RX,i)==b*65536);
        assert(rgb_grb(RGB_RX|RGB_TX|RGB_DIGI,i)==b);
    }
    assert(rgb_grb(RGB_TX,100)==0xff00);
    assert(rgb_grb(RGB_DIGI,8)==20);
}
