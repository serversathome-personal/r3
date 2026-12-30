/* Random drive with none to three signals at once, buttons, dimming and lockouts. node twosoak.js seed */
const {prep}=require('./drive.js');
(async()=>{const b=await prep('s3');let seed=+process.argv[2]||3;const rnd=()=>(seed=seed*16807%2147483647)/2147483647,pick=a=>a[rnd()*a.length|0];
b.ui.w8(0x20000502,0);b.ui.w32(0x20000e84,0x2a500000|(rnd()*4096|0));let dual=0,n=0;
const sig=()=>{const band=pick(['K','K','K','Ka','Ka','X','MRCD','Ka POP']);return {band,freq:{K:()=>24050+(rnd()*200|0),Ka:()=>33400+(rnd()*2600|0),X:()=>10500+(rnd()*50|0),MRCD:()=>24125,'Ka POP':()=>33800}[band](),level:1+(rnd()*5|0)};};
for(let s=0;s<700&&!b.err;s++){const k=rnd()*4|0;b.sig=k?{...sig(),also:[sig(),sig()].slice(0,k-1)}:null;b.pos.v=20;b.pos.lat+=.0002*(rnd()-.4);if(rnd()<.06)b.ui.w8(0x200000a8,1+(rnd()*5|0));
 if(rnd()<.25){b.press(1<<pick([0,1,3,4,5]));b.run(80+rnd()*300|0);b.press(0);}for(let i=0;i<10;i++){b.run(80);n++;if(b.ui.r32(0x20000e94)>>>28===7)dual++;}}
console.log('seed',process.argv[2],'two rows shown',dual,'of',n,'err',b.err,'restarts',b.restarts||0,'stack',b.ui.e.g_spmin().toString(16),'ui watchdog gap',b.ui.e.g_wdgap()/10,'oob',b.ui.e.g_oob());})();
