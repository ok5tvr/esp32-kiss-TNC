#include "main/journal.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    Page15 p={.seq=1,.session=1,.origin=1705000000,.count=2,.uptime=86400,
              .samples={{.at=100,.src="OLD",.kind='D'},{.at=101,.src="EDGE",.kind='D'}}};
    assert(sector15(481)==0 && sector15(480)==479*4096);
    assert(!flush_due(0,4000,4000)&&!flush_due(126,44,44));
    assert(flush_due(126,45,45)&&flush_due(1,3600,3600));
    seal_page(&p);assert(valid_page(&p));
    fwrite(&p,1,sizeof p,stdout);
    p.samples[0].at++;assert(!valid_page(&p));
    memset(&p,255,sizeof p);assert(blank_page(&p)&&!valid_page(&p));
}
