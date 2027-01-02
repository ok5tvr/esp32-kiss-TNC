#include "main/gps18.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    Fix18 f={0};
    char s[]="$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A";
    char copy[sizeof s];strcpy(copy,s);
    assert(rmc18(s,1,&f)&&fabs(f.lat-48.1173)<.00001&&fresh18(f,6));
    assert(!rmc18(copy,6,&f)&&!fresh18(f,7));
    assert(!smart18(f,80,40)&&smart18(f,5,40));
    f.course=359;assert(!smart18(f,1,40));
    f.speed=0;assert(!smart18(f,1,1799)&&smart18(f,1,1800));
    char bad[]="$GPRMC,123519,V,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*7D";
    assert(rmc18(bad,7,&f)&&!f.stamp);
    puts("PASS GPS and turn detection");
}
