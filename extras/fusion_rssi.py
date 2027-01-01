"""Opt-in local change for armel/uv-k1-k5v3-firmware-custom v7.0.0.
Run on a clean checkout. Keeps the original upstream Apache-2.0 notices.
"""
import argparse
from pathlib import Path
import hashlib

def patch(path):
    raw = path.read_bytes().replace(b'\r\n', b'\n')
    if hashlib.sha256(raw.rstrip()).hexdigest() != 'fe0797a4183200365ecfe213c1be861fb9de29056246c32318c52002997edca4':
        raise SystemExit('Expected unmodified Fusion v7.0.0 kisstnc_app.c')
    src = raw.decode()
    def change(a,b):
        nonlocal src
        if src.count(a)!=1:
            raise SystemExit('Wrong source: '+a)
        src=src.replace(a,b)
    # FRAME_MAX includes two FCS bytes which accept() has already removed.
    change('g.rssi=A->rssi_dbm();','''g.rssi=A->rssi_dbm();
            f->buf[f->len]=(g.rssi<0 && g.rssi>=-160)?(uint8_t)-g.rssi:0;''')
    change('kissSend(const uint8_t *f,uint16_t n)','kissSend(const uint8_t *f,uint16_t n,uint8_t mag)')
    change('kissSend(f->buf,f->len);','kissSend(f->buf,f->len,f->buf[f->len]);')
    change('kissSend(f,TESTF_LEN);','kissSend(f,TESTF_LEN,0);')
    change('out[k++]=FEND; out[k++]=K_DATA;',"""out[k++]=FEND;
    if(mag){
        out[k++]=6; out[k++]='R'; out[k++]=mag;
        out[k++]=n&127u; out[k++]=n>>7;
    }else out[k++]=K_DATA;""")
    change('else if(cmd==K_P) g.persist=v;', '''else if(cmd==K_P) g.persist=v;
            else if(g.kLen==3 && g.tx[0]==6 && v=='R' && g.tx[2]=='?'){
                uint8_t pong[]={FEND,6,'R','!',FEND};
                g.A->serial_write(APP_SERIAL_USB,pong,sizeof pong);
            }''')
    path.write_text('/* Modified by OK5TVR: per-frame RSSI over USB, protocol v0.17. */\n'+src,encoding='utf-8')

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('checkout',type=Path)
    patch(args.parse_args().checkout/'App/apps/kisstnc/kisstnc_app.c')
