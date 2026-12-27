const {prep,pass,M,shot,save}=require('./drive.js'); const K=[{y:0,band:'K',freq:24150,range:350}];
const st=b=>b.gps.r16(0x2000003c); const recs=b=>{ let n=0; const f=b.gps.spif; return n; };
/* latched: was the alert muted at any time during each second, and which sound started */
const go=async(b,d,src,cb,o)=>pass(b,d,src,cb,o);
const near=r=>r?Math.max(...r.map(x=>x.locks)):'stopped'; const T={
 async unlock(){ const b=await prep('s2'); for(let d=0;d<3;d++)pass(b,d,K); const a=near(pass(b,3,K)); const ev=[]; b.onlog=m=>ev.push(m.k); 
  pass(b,4,K,(b,y)=>{ if(y===-50){ for(let i=0;i<2;i++){ b.press(2); b.run(150); b.press(0); b.run(600); shot(b,'unlock press '+(i+1)); } } }); console.log('unlock: locks before',a,'events',ev.filter(x=>x==='unlock').length,'unlock'); const L=[]; for(let d=5;d<11;d++)L.push(near(pass(b,d,K))); console.log('  days after unlock, locks near:',L.join(' '),'(0 = never relearned)'); return b; },
 async unlearn(){ const b=await prep('s2'); for(let d=0;d<4;d++)pass(b,d,K); const L=[near(pass(b,4,K))]; for(let d=5;d<10;d++)L.push(near(pass(b,d,[]))); console.log('unlearn: with signal',L[0],'then clean passes',L.slice(1).join(' ')); },
 async ka(){ const s=[{y:0,band:'Ka',freq:34700,range:350}]; for(const on of [0,1]){ const b=await prep('s2'); const L=[]; for(let d=0;d<5;d++)L.push(near(pass(b,d,s,b=>b.ui.w8(0x2000054b,on)))); console.log('Ka 34.7, Mute Mem Ka',on?'on':'off (default)','locks near by day',L.join(' ')); } },
 async power(){ const b=await prep('s2'); for(let d=0;d<2;d++)pass(b,d,K); b.power(); b.run(16000); const L=[]; for(let d=2;d<4;d++)L.push(near(pass(b,d,K))); console.log('power cycle between day 2 and 3: locks near',L.join(' ')); b.power(); b.run(16000); console.log('  after another power cycle',near(pass(b,5,K)),b.err); },
 async menu(){ const b=await prep('s2'); for(let d=0;d<4;d++)pass(b,d,K); console.log('menu: stored',st(b),'near',near(pass(b,4,K))); b.pos.v=0; const tap=(p,w=500)=>{ b.press(1<<p); b.run(150); b.press(0); b.run(w); }; tap(4,1500); let hit=0; for(let i=0;i<75&&!hit;i++){ if(b.ui.r8(0x200004fc)===74)hit=1; else tap(3,200); } shot(b,'menu item '+b.ui.r8(0x200004fc)); tap(4,1200); shot(b,'after Menu'); tap(5,1000); shot(b,'then Vol+'); tap(4,4000); shot(b,'then Menu'); b.run(6000); tap(4,2500); b.run(10000); shot(b,'home?'); console.log('  found item',hit,'then near',near(pass(b,5,K)),near(pass(b,6,K)),near(pass(b,7,K)),b.err); },
};
(async()=>{ for(const t of process.argv.slice(2))await T[t](); save('/tmp/suite_'+process.argv[2]+'.png'); })();
