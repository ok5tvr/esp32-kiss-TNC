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
        print('PASS offline route canvas, Europe, CZ, wheel and fit',size)
