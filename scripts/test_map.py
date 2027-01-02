"""Render the embedded maps offline and exercise the real page controls in Chrome."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import shutil

html=Path('main/index.html').read_text()
script="""
<script>
const checkMap20=()=>{
 el('dash').hidden=false;
 el('view-paths').hidden=false;
 latest={loc:true,call:'TEST',lat:49.74,lon:13.37};
 data18={rx:1,tx:0,echo:0,cap:100,now:90,db:[],rows:[
  [1,20,'TEST-1','APRS','WIDE1-1',0,-95,0,0,'',52,17,'']]};
 render18();
 const tile=routeCanvas.getContext('2d');
 function samples(){
  const data=tile.getImageData(0,0,920,490).data;
  let n=0;for(let i=3;i<data.length;i+=4)if(data[i]>0)n++;
  return n
 }
 el('eu20').click();paint20();
 if(samples()<5000||camera20.z>11)throw Error('Europe');
 const z=camera20.z,rect=routeCanvas.getBoundingClientRect();
 routeCanvas.dispatchEvent(new WheelEvent('wheel',{clientX:rect.left+50,clientY:rect.top+50,deltaY:-150,cancelable:true}));
 render18();
 if(!(camera20.z>z))throw Error('zoom');
 el('cz20').click();paint20();
 if(samples()<30000||camera20.z<70)throw Error('CZ');
 el('fit20').click();paint20();
 if(manual20!==null)throw Error('reset');
 el('view-paths').hidden=true;el('view-map').hidden=false;current='map';
 latest={...latest,uptime:120,sym:'/#',stations:[{call:'TEST-2',lat:51,lon:16,sym:'/>'}]};
 const main21=el('map');
 draw(latest);
 const original=stationView.z;
 el('more21').click();
 if(stationView.z!==original*1.5)throw Error('button');
 el('eu21').click();
 if(stationView.z>=15)throw Error('Europe preset');
 el('fit21').click();
 if(targets.length!==2)throw Error('fit stations');
 const r=main21.getBoundingClientRect(),at=(id,x,y)=>({pointerId:id,button:0,clientX:r.left+x*r.width/920,clientY:r.top+y*r.height/530});
 const z0=stationView.z;
 main21.dispatchEvent(new WheelEvent('wheel',{...at(0,200,100),deltaY:-150,cancelable:true}));
 if(stationView.z<=z0)throw Error('station wheel');
 const oldX=stationView.x;
 main21.setPointerCapture=()=>{};
 main21.onpointerdown(at(1,100,150));main21.onpointermove(at(1,170,150));
 if(stationView.x>=oldX)throw Error('station drag');
 const z1=stationView.z;
 main21.onpointerdown(at(2,270,150));main21.onpointermove(at(2,370,150));
 main21.onpointerup(at(1));main21.onpointerup(at(2));
 if(Math.abs(stationView.z-2*z1)>0.001)throw Error('pinch');
 const fixed=stationView.x;
 draw(latest);
 if(fixed!==stationView.x||manual20!==null)throw Error('refresh');
 el('cz21').click();
 if(stationView.z!==original)throw Error('CZ reset');
 let opened=0;
 const t=targets[0],click=at(3,t.u,t.v);
 t.l.click=()=>opened++;
 const delay=window.setTimeout;
 window.setTimeout=fn=>{fn();return 0};
 main21.onclick(click);
 if(opened)throw Error('drag opened link');
 main21.onpointerdown(click);main21.onpointerup(click);main21.onclick(click);
 window.setTimeout=delay;
 if(opened!==1)throw Error('station link');
 main21.dispatchEvent(new KeyboardEvent('keydown',{key:'0'}));
 if(stationMode!=='fit')throw Error('keyboard');
 commands22([['OK5TVR-7','OK5TVR-10','RF','DX','TNC','DX NA',1]],'OK5TVR-10');
 if(!el('cmdTable').textContent.includes('DX NA')||el('cmdTable').rows.length!==2)throw Error('command trace');
 const obj={name:'TEST',lat:49.75,lon:13.5,sym:'/r',auto:true,minutes:30,note:'Test',channels:1};
 fillObjects([obj,obj,obj,obj],-1);
 const editor=el('objectCards').firstElementChild;
 if(el('objectCards').children.length!==4||!editor.elements.rf.checked||editor.elements.is.checked)throw Error('objects');
 editor.elements.note.value='changed';editor.oninput();fillObjects([obj,obj,obj,obj],-1);
 if(editor.elements.note.value!=='changed'||!editor.querySelectorAll('button')[1].disabled)throw Error('object draft');
 for(const id of [20,21]){
  for(const k of ['geo','mh','names','caps','measure'])el(k+id).checked=true;
  el('world'+id).click(); if(id===20)paint20();
  if((id===20?camera20:stationView).z!==2.5)throw Error('world');
  const h=id===20?245:265;
  pick23(id,460,h);pick23(id,485,h);if(id===20)paint20();
  if(!el('result'+id).textContent.includes('1111.95 km · 90°'))throw Error('measure');
  el('home'+id).click();if(id===20)paint20();
  if(Math.abs((id===20?camera20:stationView).x-13.37)>.01)throw Error('QTH');
 }
 document.body.dataset.maptest='pass'
};
checkMap20()
</script>
"""
with TemporaryDirectory() as work:
    folder=Path(work)
    page=folder/'map.html'
    page.write_text(html.replace('</body>',script+'</body>'))
    chrome=shutil.which('google-chrome') or shutil.which('chromium')
    for size in ('1280,920','390,844'):
        cmd=[chrome,'--headless','--disable-gpu','--disable-background-networking',
             '--window-size='+size,'--user-data-dir='+str(folder/'profile'),'--dump-dom',page.as_uri()]
        dom=subprocess.check_output(cmd,timeout=30)
        assert b'data-maptest="pass"' in dom
        print('PASS station and path maps, zoom, fit, drag, pinch, links, keyboard, refresh',size)
