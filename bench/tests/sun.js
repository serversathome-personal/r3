/* Brightness on Auto: whole days at several places with the clock setting deliberately wrong.
   node bench/tests/sun.js */
const {prep,shot,save}=require('./drive.js'); const P=0x20000000; let bad=0;
const ok=(c,...a)=>{ if(!c) bad++; console.log(c?'ok  ':'FAIL',...a); };
/* sunrise and sunset in UTC, minutes, from the PyEphem astronomy library */
const DAYS=[['Virginia, January',38.6,-77.3,[2027,0,15],[744,1333]],['Virginia, June',38.6,-77.3,[2027,5,21],[583,1479]],['Sydney, June',-33.9,151.2,[2027,5,21],[1259,1855]],['London, March',51.5,-0.1,[2028,2,1],[403,1063]]];
(async()=>{ const b=await prep('s3'), u=b.ui, it=()=>u.r8(P+0x4fc), lev=()=>u.r8(P+0x15d), sun=()=>u.r8(P+0xeda);
 const tap=(p,w=400)=>{ b.press(1<<p); b.run(130); b.press(0); b.run(w); }, go=i=>{ for(let k=0;k<100&&it()!==i;k++) tap(5,220); return it()===i; }, leave=()=>{ b.press(16); b.run(1500); b.press(0); b.run(4000); };
 const open=()=>{ tap(4,1500); }, pick=(i,f)=>{ go(i); for(let k=0;k<8&&!f();k++) tap(4,500); b.run(2600); };
 const at=(y,m,d,min,w=3500)=>{ b.clock=Date.UTC(y,m,d,0,min); b.run(w); };
 const lit=()=>{ let n=0; const f=new Uint16Array(u.fb.buffer,u.fb.byteOffset,5120); for(const v of f) if(v) n++; return n; };
 b.pos.v=20; ok(u.r8(P+0xa8)===5,'brightness is on Auto, as shipped');
 open(); const path=[]; for(let k=0;k<110&&!(path.length>5&&it()===path[0]);k++){ path.push(it()); tap(5,220); } const rev=[]; for(let k=0;k<110&&!(rev.length>5&&it()===rev[0]);k++){ rev.push(it()); tap(3,220); }
 ok([54,55,57].every(x=>!path.includes(x)&&!rev.includes(x)) && path.join().includes('53,56,58,59') && rev.join().includes('59,58,56,53'),'the time pages are gone, the two levels stay, both ways round',path.length,rev.length);
 pick(56,()=>u.r8(P+0x54e)===4); shot(b,'Day'); pick(58,()=>u.r8(P+0x54f)===1); shot(b,'Night'); leave();
 for(const [n,la,lo,[y,m,d],[up,down]] of DAYS){ b.pos.lat=la; b.pos.lon=lo; let wrong=[],c=0; for(const e of [up,down]) for(const o of [-360,-60,-6,6,60,360]){ const t=e+o, day=(t-up+2880)%1440<(down-up+1440)%1440; at(y,m,d,t); c++; if(lev()!==(day?4:1)) wrong.push(o+' from '+(e===up?'sunrise':'sunset')+': '+lev()); } ok(!wrong.length,n,c,'times, 6 minutes to 6 hours either side',wrong.join('; ')); }
 b.pos.lat=38.6; b.pos.lon=-77.3; const day=()=>at(2027,0,15,1020,6000), night=()=>at(2027,0,16,120,6000);
 day(); shot(b,'day'); ok(lit()>300,'lit by day'); night(); shot(b,'night'); ok(lit()<20,'black at night, lit dots:',lit());
 b.sig={band:'Ka',freq:34700,level:4}; b.run(2500); shot(b,'night, Ka'); ok(lit()>1000,'an alert lights it up'); b.sig=null; b.run(14000); ok(lit()<20,'and it goes black again');
 b.pos.on=false; b.run(20000); ok(lev()===1&&lit()<20,'a tunnel at night changes nothing'); b.pos.on=true; b.run(8000); day(); b.pos.on=false; b.run(20000); ok(lev()===4,'nor by day'); b.pos.on=true; b.run(8000);
 night(); b.power(); b.run(16000); ok(lev()===1,'the same after the power was off',lev()); ok(sun()===2,'sun known again');
 tap(4,1500); go(4); tap(4,2600); leave(); b.run(70000); ok(u.r8(P+0x4fe)!==1&&lit()>300,'GPS turned off at night: lit, as with Uniden'); tap(4,1500); go(4); tap(4,2600); leave(); b.run(12000); ok(u.r8(P+0x4fe)===1&&lit()<20,'GPS back on: black');
 b.power(); b.pos.on=false; b.run(16000); ok(lit()>300&&!b.err,'no fix yet: lit, as with Uniden'); b.pos.on=true; b.run(8000); ok(lit()<20,'then black');
 ok(!b.err&&!(b.restarts||0),'no faults or restarts',b.err,b.restarts||0,'stack',u.e.g_spmin().toString(16),b.gps.e.g_spmin().toString(16)); save('/tmp/sun.png'); process.exit(bad?1:0); })();
