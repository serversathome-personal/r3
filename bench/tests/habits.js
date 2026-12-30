/* Habits of known spots. dead: a hand-saved lockout goes silent, the detector asks, Mute drops it. odd: a learned door is heard where it never was.
   node bench/tests/habits.js [dead] [odd] [dark] */
const {prep,M}=require('./drive.js'); const {shot,save}=require('./lib.js'); const want=process.argv.slice(2), on=k=>!want.length||want.includes(k);
const P=0x20000000, note=b=>{ let v=0; for(let i=0;i<10;i++) v|=(b.ui.r8(P+0x249+0x1a+i)>>6&1)<<i; return v; };
/* one drive south to north at v m/s. sig(y): the signal at y, or null. A different signal far before the spot shows the detector hears */
const drive=(b,day,sig,see,o={})=>{ const v=o.v||20, span=1500; b.clock=Date.UTC(2026,2,2+day,18); b.pos.v=v; b.pos.lat=40-span/M; b.sig=null; b.run(6000); const seen=[];
 for(let y=-span;y<(o.to||900);y+=v/2){ b.pos.lat=40+y/M; b.sig=y>-1450&&y<-1300?(o.deaf?null:{band:'K',freq:24060+day%4*25,level:3}):sig(y); b.run(500); if(see) see(y,seen); } b.sig=null; return seen; };
const near=r=>y=>Math.abs(y)<r?{band:'K',freq:24124,level:Math.max(2,Math.ceil(5*(1-Math.abs(y)/(r+1))))}:null, press=(b,p)=>{ b.press(1<<p); b.run(140); b.press(0); };
const save2=async(b,k)=>{ drive(b,0,near(300),y=>{ if(y===0) for(let i=0;i<2;i++){ press(b,1); b.run(600); } },{to:500}); b.run(3000); return b.gps.r16(P+0x3c); };
(async()=>{ let bad=0; const ok=(c,t)=>{ console.log(c?'ok  ':'FAIL',t); if(!c) bad++; };
 if(on('dead')) for(const dark of on('dark')&&want.includes('dark')?[1]:[0]){
  const b=await prep('s3'); const n=await save2(b); ok(n===1,'saved by hand: '+n+' stored'); if(dark){ b.ui.w8(P+0xa8,1); b.run(3000); }
  for(let d=1;d<3;d++) drive(b,d,near(300)); let asked=[];
  const quietPass=(d,o)=>{ let a=0; drive(b,d,()=>null,y=>{ if((b.ui.r16(P+0xed4))>0&&!a){ a=1; asked.push([d,y]); b.run(400); shot(b,'asked, day '+d+' y '+y+' bl'+b.ui.r8(P+0x15c)); if(o) o(); } }); };
  for(let d=3;d<7;d++) quietPass(d); ok(!asked.length,'four silent passes: no question yet'); quietPass(7,()=>{}); ok(asked.length===1,'fifth: asked once '+JSON.stringify(asked)); b.run(6000); shot(b,'left alone, later bl'+b.ui.r8(P+0x15c));
  ok(b.gps.r16(P+0x3c)===1,'ignored: still stored'); quietPass(8); ok(asked.length===1,'not asked again '+JSON.stringify(asked)+' st '+b.gps.r8(P+0xc20+20).toString(2)); drive(b,9,near(300)); for(let d=10;d<14;d++) quietPass(d); ok(asked.length===1,'heard again: count starts over '+JSON.stringify(asked));
  quietPass(14,()=>{ b.run(1000); shot(b,'before the answer'); press(b,1); b.run(500); shot(b,'after Mute'); }); ok(asked.length===2,'asked after five more '+JSON.stringify(asked)); b.run(3000); shot(b,'after that bl'+b.ui.r8(P+0x15c)); ok(b.gps.r16(P+0x3c)===0,'Mute: lockout gone, '+b.gps.r16(P+0x3c)+' stored'); ok(!b.ui.r8(P+0x514)&&b.btn===0,'Mute did nothing else');
  let loud=0; drive(b,15,near(300),()=>{ if(b.ui.r8(P+0x29)&&b.sig&&b.sig.freq===24124&&!b.ui.r8(P+0xaa)) loud++; }); ok(loud>20,'the spot alerts with sound again: '+loud); console.log('faults',b.err,'restarts',b.restarts||0,'stack',b.ui.e.g_spmin().toString(16),b.gps.e.g_spmin().toString(16),'gps watchdog gap',b.gps.e.g_wdgap()/10); save('/tmp/dead'+dark+'.png'); }
 if(on('odd')){ const b=await prep('s3'); const st=()=>[...b.gps.ram.subarray(0xc20,0xc20+24)].join();
  for(let d=0;d<8;d++) drive(b,d,near(150)); console.log('learned',b.gps.r16(P+0x3c),'habit',st());
  const look=(d,sig,name)=>{ const o={}; let pics=0; drive(b,d,sig,y=>{ const n=note(b); if((n&3)&&(n&3)<3&&b.ui.r8(P+0x29)){ const k=(n&3)+(b.ui.r8(P+0xaa)?'m':'loud'); (o[k]=o[k]||[]).push(y+':'+(n>>2&31)*30); if(pics++%12===3) shot(b,name+' y '+y); } }); console.log(name,JSON.stringify(o)); return o; };
  ok(!Object.keys(look(8,near(150),'as usual')).length,'as usual: no note'); const p=look(9,y=>y>-150&&y<800?{band:'K',freq:24124,level:4}:null,'keeps going'); ok(p['1m']||p['1loud'],'keeps going: past usual'); ok(!p['2m']&&!p['2loud'],'and never "too early"'); const far=(p['1m']||[]).map(x=>parseInt(x)).filter(y=>y>640); ok(!far.length&&(p['1loud']||[]).some(x=>parseInt(x)>700),'sound is back once the mute circle is behind');
  const e=look(10,y=>y>-390&&y<150?{band:'K',freq:24124,level:3}:null,'starts early'); ok(e['2m'],'starts early: too early'); console.log('habit',st()); ok(!Object.keys(look(12,near(150),'as usual again')).length,'as usual again: no note'); console.log('faults',b.err,'restarts',b.restarts||0,'gps watchdog gap',b.gps.e.g_wdgap()/10); save('/tmp/odd.png'); }
 process.exit(bad?1:0); })();
