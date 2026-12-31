#pragma once
#include <stdbool.h>
#include <string.h>

// APRS101 ch. 14: a padded 9-byte addressee, not an AX.25 callsign.
enum { BULLETIN_CAP=16 };
typedef struct {
    char sender[10],id[10],text[68],via[9];
    unsigned at,serial;
} Bulletin;
typedef struct {Bulletin rows[BULLETIN_CAP];unsigned count,serial;} Board;

static inline bool bulletin_store(Board *board,const char *sender,const char *info,
                                  const char *via,unsigned now_s){
    if(strncmp(info,":BLN",4)||strlen(info)<11||info[10]!=':')return false;
    bool digit=info[4]>='0'&&info[4]<='9';
    if(!digit&&(info[4]<'A'||info[4]>'Z'))return false;
    size_t end=10;
    while(end>5&&info[end-1]==' ')end--;
    if(!digit&&end!=5)return false;
    for(size_t i=5;i<end;i++)
        if(info[i]<' '||info[i]>'~'||info[i]==':')return false;
    Bulletin b={.at=now_s};
    if(strlen(sender)>=sizeof b.sender||strlen(via)>=sizeof b.via)return false;
    strcpy(b.sender,sender);strcpy(b.via,via);
    memcpy(b.id,info+1,end-1);
    size_t len=strcspn(info+11,"\r\n");
    if(len>=sizeof b.text)len=sizeof b.text-1;
    for(size_t i=0;i<len;i++){
        unsigned char c=info[11+i];
        b.text[i]=(c>=32&&c<=126)?c:'?';
    }
    unsigned slot=0;
    for(;slot<board->count;slot++){
        const Bulletin *old=board->rows+slot;
        if(!strcmp(old->id,b.id)&&!strcmp(old->sender,b.sender)){
            if(!strcmp(old->text,b.text))b.serial=old->serial;
            break;
        }
    }
    if(!b.serial)b.serial=++board->serial;
    if(slot==board->count){
        if(slot==BULLETIN_CAP)slot--;
        else board->count++;
    }
    memmove(board->rows+1,board->rows,slot*sizeof b);
    board->rows[0]=b;
    return true;
}
