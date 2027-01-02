const assert=require('node:assert/strict');
const html=require('fs').readFileSync('main/index.html','utf8');
const js=html.split('<script>').pop().split('</script>')[0];
new Function(js);
const controls={},canvas=new Proxy({},{get:()=>()=>{}});
function element(){return {value:'',children:[],getContext:()=>canvas,append(x){this.children.push(x)},replaceChildren(){this.children=[]},style:{}}}
const document={getElementById(id){assert(html.includes('id="'+id+'"'),id);return controls[id]??=element()},createElement:element};
const latest={loc:true,call:'OK5TVR',lat:49.8,lon:13.4},border=[[13,50],[14,50]],L=a=>a,ago=String;
eval(js.slice(js.indexOf('const el=id=>'),js.indexOf('function showPage(k)'))+`
el('age18').value='3600';
data18={rx:2,tx:1,echo:1,cap:100,now:90,db:[['OK1DIG',50,14,'R']],rows:[[1,20,'OK1ABC','APRS','OK1DIG*,WIDE2-1',1,-95,23,25,'OK2DIG',50.2,15,'OK1DIG,OK5TVR*'],[2,5,'OK2ABC','APRS','WIDE1-1',0,0,0,0,'',49,15,'']]};
render18();
assert.equal(el('list18').children.length,2);
assert(el('missing18').textContent.includes('OK2DIG'));
assert(!el('missing18').textContent.includes('WIDE2'));
el('graph18').value='1';render18();
el('via18').value='OK1';render18();
assert.equal(filtered18.length,1);
el('via18').value='WIDE';render18();
assert.equal(filtered18.length,0);
`);
console.log('PASS paths, echo, topology, used addresses and filters');
assert(html.includes('data-page="tracker"')&&html.includes('id="view-tracker"'));
const el=document.getElementById,T=s=>s;
let cards;
function cards17(id,rows){cards=rows}
el('trackForm').elements={gps:{value:3},minutes:{value:30},gbaud:{value:9600}};
eval(js.slice(js.indexOf('const trackFields='),js.indexOf('function render(d)'))+`
const d={gps:3,uart18:true,fix18:false,tx:false,usb:1,minutes:30};
renderTracker(d);
assert(el('trackSave').disabled&&!el('trackInterval').hidden);
assert.equal(cards[1][1],'—');
Object.assign(d,{fix18:true,lat18:49.75,lon18:13.38,km18:42,course18:210,tx:true});
trackFields.gps.value=2;
renderTracker(d);
assert(!el('trackSave').disabled&&el('trackInterval').hidden);
assert.equal(cards[1][1],'49.75000, 13.38000');
assert.equal(cards[2][1],'42.0 km/h');
assert.equal(cards[5][1],'—');
Object.assign(d,{sat18:11,alt18:327.5,gpath:3});
renderTracker(d);
assert.equal(cards[5][1],11);
assert.equal(cards[6][1],'327.5 m');
assert.equal(cards[7][1],'WIDE1-1,WIDE2-1');
`);
console.log('PASS tracker tab, stale position, GPS fix, TX lock and mode controls');
