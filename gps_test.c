#include "main/gps18.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    Gga18 g={0};
    char good[]="$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    char repeat[sizeof good];strcpy(repeat,good);
    assert(gga18(good,1,&g)&&g.sats==8&&g.altitude==545.4);
    assert(!gga18(repeat,6,&g)&&recent_gga18(g,6)&&!recent_gga18(g,7));
    char neg[120]="$GNGGA,123520,4807.038,N,01131.000,E,2,12,0.9,-15.5,M,46.9,M,,";
    unsigned crc=0;
    for(char *p=neg+1;*p;p++)crc^=*p;
    sprintf(neg+strlen(neg),"*%02X",crc);
    assert(gga18(neg,8,&g)&&g.sats==12&&g.altitude==-15.5);
    char badgga[]="$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*48";
    assert(!gga18(badgga,10,&g));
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
