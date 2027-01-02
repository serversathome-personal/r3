/* The right side of the driving screen (Voltage, None), the lockout count, and nothing left over around the compass arrow.
   node bench/tests/right.js */
const {prep,shot,save}=require('./drive.js'); const P=0x20000000; let bad=0;
const ok=(c,...a)=>{ if(!c) bad++; console.log(c?'ok  ':'FAIL',...a); };
(async()=>{ const b=await prep('s3'), u=b.ui, it=()=>u.r8(P+0x4fc), our=()=>u.r32(P+0xe84)>>>18&3, side=()=>u.r8(P+0x52d);
 const tap=(p,w=400)=>{ b.press(1<<p); b.run(130); b.press(0); b.run(w); }, leave=()=>{ b.press(16); b.run(1500); b.press(0); b.run(5000); }, go=i=>{ for(let k=0;k<110&&it()!==i;k++) tap(5,220); return it()===i; };
 const px=(x,y)=>new Uint16Array(u.fb.buffer,u.fb.byteOffset,5120)[y*160+x], lit=(x0,y0,x1,y1)=>{ let n=0; for(let y=y0;y<y1;y++) for(let x=x0;x<x1;x++) if(px(x,y)) n++; return n; };
 const pick=(i,f,key=4)=>{ tap(4,1500); ok(go(i),'item',i,'reached'); for(let k=0;k<9&&!f();k++) tap(key,600); b.run(2600); };
 b.pos.v=20; b.pos.hdg=45; u.e.s_adcv(0xb40); b.run(6000); const volts=u.r8(P+0x14);
 pick(42,()=>u.r8(P+0x52e)===3); leave();                                    /* compass on the left */
 pick(41,()=>our()===1); shot(b,'choosing Voltage'); leave(); shot(b,'compass, voltage '+volts); ok(our()===1,'Voltage chosen with Menu');
 u.e.s_adcv(0xa00); b.run(4000); ok(u.r8(P+0x14)!==volts,'follows the battery:',volts,'then',u.r8(P+0x14)); shot(b,'battery lower'); u.e.s_adcv(0xb40);
 for(const hdg of [0,45,90,135,180,225,270,315]){ b.pos.hdg=hdg; b.run(4000); b.sig={band:'Ka',freq:34700,level:5}; b.run(2500); b.sig=null; b.run(14000); const t=lit(30,0,100,3), l=lit(0,28,160,29); ok(t===0&&l===0,'after an alert, heading',hdg,'nothing above or below the arrow',t,l); } shot(b,'after an alert');
 b.power(); b.run(16000); ok(our()===1,'kept after the power was off'); b.pos.hdg=45; b.run(4000);
 pick(41,()=>our()===2); shot(b,'choosing None'); leave(); shot(b,'None'); ok(lit(110,0,160,32)===0&&lit(0,29,160,32)===0,'None: nothing on the right, no light below');
 pick(41,()=>!our()); leave(); ok(!our()&&side()===2,'then Mode again',side()); shot(b,'Mode');
 pick(41,()=>our()===2,1); leave(); ok(our()===2,'None with Mute from Mode'); pick(41,()=>!our()&&!u.r8(P+0x529)&&u.r8(P+0x52c),1); b.run(300); leave(); ok(!our(),'back out with Mute',our(),side());
 pick(41,()=>!our()&&!u.r8(P+0x529)&&!u.r8(P+0x52c)); leave(); ok(side()===1||side()===0,'Uniden choices still work',side()); shot(b,'Uniden choice');
 for(const l of [5,4,2,1]){ u.w8(P+0x52e,l); u.w32(P+0xe84,(u.r32(P+0xe84)&~0xc0000|1<<18)>>>0); b.run(300); pick(42,()=>u.r8(P+0x52e)===l); leave(); shot(b,'left '+l+' + Voltage'); }
 /* the count */
 for(const n of [0,1,2,143,255,256,480,500]){ b.gps.w16(P+0x3c,n); b.run(11000); ok(u.r16(P+0xede)===n,'count',n,'shown as',u.r16(P+0xede)); if(n===143){ tap(4,1500); go(83); b.run(1500); shot(b,'Lockouts'); tap(4,800); ok(it()===83,'Menu does nothing there'); leave(); } } b.gps.w16(P+0x3c,0);
 b.pos.on=false; b.run(20000); tap(4,1500); ok(go(83),'reached without a fix'); shot(b,'no fix'); leave(); b.pos.on=true; b.run(12000);
 tap(4,1500); go(1); tap(4,500); go(0); leave(); b.power(); b.pos.on=false; b.run(16000); ok(u.r16(P+0xede)===0xffff,'unknown after power-on without a fix'); tap(4,1500); go(83); b.run(1500); shot(b,'unknown'); leave();
 ok(!b.err&&!(b.restarts||0),'no faults or restarts',b.err,b.restarts||0,'stack',u.e.g_spmin().toString(16),b.gps.e.g_spmin().toString(16)); save('/tmp/right.png'); process.exit(bad?1:0); })();
