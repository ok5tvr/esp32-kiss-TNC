#include "main/bulletins.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    Board b={0};
    assert(!bulletin_store(&b,"OK1ABC",":OK5TVR-10:Hello","RF",0));
    assert(!bulletin_store(&b,"OK1ABC",":BLN","RF",0));
    assert(!bulletin_store(&b,"OK1ABC",":BLNAWX   :Bad","RF",0));
    assert(!bulletin_store(&b,"OK1ABC",":BLN-1    :Hi","RF",0));
    assert(bulletin_store(&b,"OK1ABC",":BLN0     :Test\r\n","RF",1));
    assert(!strcmp(b.rows[0].text,"Test")&&!strcmp(b.rows[0].id,"BLN0"));
    assert(bulletin_store(&b,"OK1ABC",":BLN0     :Test","APRS-IS",2));
    assert(b.count==1&&b.rows[0].at==2&&b.serial==1);
    assert(bulletin_store(&b,"OK1ABC",":BLN0     :Change","RF",3));
    assert(b.count==1&&b.serial==2&&!strcmp(b.rows[0].text,"Change"));
    assert(bulletin_store(&b,"OK1ABC",":BLN9PLZEN:Group","RF",4));
    assert(bulletin_store(&b,"OK1ABC",":BLNZ     :Notice","APRS-IS",5));
    assert(bulletin_store(&b,"OK2XYZ",":BLNZ     :Notice","RF",6));
    assert(b.count==4);
    for(unsigned i=0;i<25;i++){
        char name[10];sprintf(name,"OK%uABC",i);
        assert(bulletin_store(&b,name,":BLN4WX   :Weather","RF",i+7));
    }
    assert(b.count==16&&!strcmp(b.rows[15].sender,"OK9ABC"));
    puts("PASS: bulletin types, messages, updates, repeats and eviction");
}
