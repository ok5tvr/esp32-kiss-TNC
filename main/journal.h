#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Wire format v1, little endian. No packet bodies, messages or credentials.
enum { ST_BASE=0x620000, ST_BLOCK=4096, ST_SLOTS=480, ST_N=126, ST_MAGIC=0x31535451 };
typedef struct {
    uint32_t at,key;
    char src[10];
    uint8_t aux[10]; // relay name, or signed microdegrees followed by symbol
    uint8_t kind,reserved[3]; // direct, via, upgraded, duplicate, TX
} Sample15;
typedef struct {
    uint32_t magic,seq,session,origin,count,uptime,site,lost,crc,pad[7];
    Sample15 samples[ST_N];
} Page15;
_Static_assert(sizeof(Sample15)==32&&sizeof(Page15)==4096,"journal layout");
static inline uint32_t journal_crc(const void *p,size_t n){
    uint32_t crc=~0u;
    const uint8_t *b=p;
    while(n--){
        crc^=*b++;
        for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);
    }
    return ~crc;
}
static inline void seal_page(Page15 *p){
    p->magic=ST_MAGIC;p->crc=0;p->crc=journal_crc(p,sizeof *p);
}
static inline bool valid_page(Page15 *p){
    if(p->magic!=ST_MAGIC||p->count>ST_N||!p->seq)return false;
    uint32_t stored=p->crc;p->crc=0;
    uint32_t computed=journal_crc(p,sizeof *p);p->crc=stored;
    return computed==stored;
}
static inline size_t sector15(unsigned seq){return (seq-1)%ST_SLOTS*ST_BLOCK;}
static inline bool blank_page(const Page15 *p){
    const uint8_t *b=(const uint8_t*)p;
    for(size_t i=0;i<sizeof *p;i++)if(b[i]!=255)return false;
    return true;
}
static inline bool flush_due(unsigned count,unsigned age,unsigned since){
    return count&&since>=45&&(count>=ST_N||age>=3600);
}
