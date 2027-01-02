#include "main/objects.h"
#include "main/tx.h"
#include "main/motion.h"
#include <assert.h>
int main(void){
    Tx t;
    Object22 obj={.name="TEST",.sym="/r",.lat=49.75,.lon=13.5,.note="Test",.minutes=30,.channels=1};
    char line22[100];assert(valid22(&obj));packet22(line22,&obj,false);
    assert(!strcmp(line22,";TEST     *111111z4945.00N/01330.00ErTest"));
    assert(originate(&t,"OK5TVR-10",line22));packet22(line22,&obj,true);assert(line22[10]==95);
    obj.lon=181;assert(!valid22(&obj));
    unsigned key;
    for(unsigned path=0;path<4;path++){
        assert(originate_path(&t,"OK5TVR-9","!test",path));
        unsigned i=16;
        assert((t.data[15]&1)==!path);
        if(path&1){
            assert(ax_equal(t.data+i,"WIDE1-1")&&t.data[i+6]==(path==3?98:99));i+=7;
        }
        if(path&2){
            assert(ax_equal(t.data+i,"WIDE2-1")&&t.data[i+6]==99);i+=7;
        }
        assert(t.data[i]==3&&t.data[i+1]==240&&!memcmp(t.data+i+2,"!test",5));
    }
    assert(!originate_path(&t,"OK5TVR-9","!test",4));
    assert(originate(&t,"OK5TVR-10",":OK1ABC   :Test"));
    assert(t.data[0]==192&&t.data[1]==0&&t.data[t.len-1]==192);
    assert(!originate(&t,"INVALID","x"));
    assert(!originate(&t,"OK5TVR","a\rb"));
    assert(originate(&t,"OK5TVR","\xc0\xdb"));
    assert(!memcmp(t.data+18,"\xdb\xdc\xdb\xdd",4));
    uint8_t p[25]={0};
    put_addr(p+1,"APRS",128);put_addr(p+8,"OK1ABC",0);
    put_addr(p+15,"WIDE1-1",1);p[22]=3;p[23]=240;p[24]='>';
    Frame f;
    assert(convert(&f,p,sizeof p,"OK5TVR"));
    assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=false,.last_two=true},&key));
    assert(digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=false},&key));
    assert(t.data[22]==225);
    put_addr(p+15,"WIDE2-1",1);
    assert(digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=false,.last_two=true},&key));
    p[21]|=128;assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=true},&key));
    put_addr(p+15,"WIDE2-2",1);assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=true},&key));
    double a,b;char s[32];
    char icon[3];
    Motion motion;
    // APRS101 chapter 10, 112 degrees 07.74 W, 20 knots, 251 degrees.
    assert(report_fix("T4SQPP","\x60(_fn\"Oj/\"4T}\r\n",&a,&b,icon,&motion));
    assert(fabs(a-(44+31./60))<1e-6&&fabs(b+112.129)<1e-6&&!strcmp(icon,"/j"));
    assert(motion.mice&&fabs(motion.kmh-37.04)<1e-6&&motion.course==251&&motion.metres==61);
    assert(report_fix("T4SQZZ","'(_fn\"Oj/>\"4T}",&a,&b,icon,&motion));
    assert(motion.ambiguous&&motion.metres==61&&fabs(b+112.125)<1e-6);
    assert(!report_fix("T4SQZZ","'(_fn\r\n",&a,&b,icon,&motion));
    assert(!report_fix("BAD!XX","'(_fn\"Oj/",&a,&b,icon,&motion));
    assert(report_fix("APRS","!4945.00N/01322.80E>090/010/A=001000",&a,&b,icon,&motion));
    assert(motion.course==90&&fabs(motion.kmh-18.52)<1e-6&&fabs(motion.metres-304.8)<1e-6);
    assert(report_fix("APRS","!4945.00N/01322.80E>000/000",&a,&b,icon,&motion));
    assert(isnan(motion.course)&&motion.kmh==0&&isnan(motion.metres));
    assert(report_fix("APRS","!4945.00N/01322.80E_312/023",&a,&b,icon,&motion));
    assert(isnan(motion.course)&&isnan(motion.kmh));
    assert(report_fix("APRS","!/!!!!!!!!>!!1",&a,&b,icon,&motion));
    assert(fabs(motion.metres-0.3048)<1e-6&&isnan(motion.kmh));
    assert(report_fix("APRS","!/!!!!!!!!>7\"!",&a,&b,icon,&motion));
    assert(motion.course==88&&fabs(motion.kmh-0.14816)<1e-6);
    // Same conversion as from_rf(), including destination SSID and qAO.
    uint8_t raw[64]={0};
    put_addr(raw+1,"T4SQPP-2",128);put_addr(raw+8,"OK1ABC-9",1);
    raw[15]=3;raw[16]=240;
    const char payload[]="\x60(_fn\"Oj/\"4T}";
    memcpy(raw+17,payload,sizeof payload-1);
    Frame rx;
    assert(convert(&rx,raw,17+sizeof payload-1,"OK5TVR"));
    assert(report_fix(strchr(rx.line,'>')+1,strchr(rx.line,':')+1,&a,&b,icon,&motion));
    assert(motion.course==251&&motion.metres==61&&fabs(b+112.129)<1e-6);
    // East longitude, south latitude, 0 m and no motion extension.
    assert(report_fix("APRS","!4945.00S101322.80E#/A=000000",&a,&b,icon,&motion));
    assert(a<0&&b>0&&motion.metres==0&&isnan(motion.kmh));
    puts("PASS: Mic-E AX.25, movement, altitude, compressed, weather");
    assert(station_fix("!4945.00N101322.80E#",&a,&b,icon)&&!strcmp(icon,"1#"));
    assert(station_fix("@031230z4945.00NR01322.80E&",&a,&b,icon)&&!strcmp(icon,"R&"));
    assert(station_fix("!b!!!!!!!!#   ",&a,&b,icon)&&!strcmp(icon,"1#")&&a==90&&b==-180);
    assert(!station_fix(">status",&a,&b,icon)&&!strcmp(icon,"1#"));
    assert(!station_fix("!bad",&a,&b,icon));
    char sym[]="1#",info[100];
    for(const char *p="/\\0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";*p;p++){
        sym[0]=*p;
        assert(aprs_symbol(sym));
        beacon_info(info,sizeof info,49.75,13.38,sym,"Test");
        char expected[]="!4945.00N101322.80E#Test";
        expected[9]=*p;
        assert(!strcmp(info,expected)&&originate(&t,"OK5TVR-10",info));
        assert(t.len==19+strlen(expected)&&!memcmp(t.data+18,expected,strlen(expected)));
    }
    char lower[]="az";
    assert(aprs_symbol(lower)&&!strcmp(lower,"Az"));
    assert(!aprs_symbol("?#")&&!aprs_symbol("1")&&!aprs_symbol("A ")&&!aprs_symbol("11#"));
    assert(position("!4930.00N101315.00E2",&a,&b)&&b==13.25);
    assert(position("!4930.00N/01315.00E#",&a,&b)&&a==49.5&&b==13.25);
    assert(!position("!4960.00N/01315.00E#",&a,&b));
    coord(s,-13.25,true);assert(!strcmp(s,"01315.00W"));
    assert(verified("# logresp OK5TVR verified","OK5TVR"));
    puts("PASS: KISS TX, WIDE1-1, WIDE2-1, position");
}
