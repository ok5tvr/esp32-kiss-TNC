#include "main/telemetry.h"
#include <assert.h>
#include <string.h>
int main(void){
    char s[96];
    unsigned v[]={0,7,256,142,58};
    bool b[]={true,true,false,true,false,false,true,false};
    tele_data(s,1001,v,b);
    assert(!strcmp(s,"T#001,000,007,255,142,058,11010010"));
    tele_definition(s,"OK5TVR",0);
    assert(!strncmp(s,":OK5TVR   :PARM.",16));
    for(unsigned i=0;i<4;i++){
        tele_definition(s,"OK5TVR-10",i);
        assert(strlen(s)<=78&&s[10]==':');
    }
    puts("PASS telemetry");
}
