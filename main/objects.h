#pragma once
#include "tx.h"
typedef struct {
    double lat,lon;
    char name[10],sym[3],note[44];
    unsigned minutes,channels,automatic;
} Object22;
static bool printable22(const char *s,size_t cap){
    for(size_t i=0;i<cap;i++){
        if(!s[i])return true;
        if(s[i]<32||s[i]>126)return false;
    }
    return false;
}
static bool valid22(Object22 *o){
    return printable22(o->name,sizeof o->name)&&o->name[0]&&o->name[0]!=' '&&
        o->name[strlen(o->name)-1]!=' '&&printable22(o->note,sizeof o->note)&&
        printable22(o->sym,sizeof o->sym)&&aprs_symbol(o->sym)&&
        fabs(o->lat)<=90&&fabs(o->lon)<=180&&o->minutes>=10&&o->minutes<=1440&&
        o->channels>=1&&o->channels<=3&&o->automatic<=1;
}
static void packet22(char out[100],const Object22 *o,bool kill){
    char pos[80];
    beacon_info(pos,sizeof pos,o->lat,o->lon,o->sym,o->note);
    // Static local information objects use the APRS null timestamp.
    snprintf(out,100,";%-9.9s%c111111z%.62s",o->name,kill?'_':'*',pos+1);
}
