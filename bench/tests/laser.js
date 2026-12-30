/* Laser: the screen keeps the speed at the first moment of the hit. Pulses go in where the laser sensor's timer leaves them, so
   Uniden's own laser check decides. node bench/tests/laser.js */
const {prep,shot,save}=require('./drive.js'); const P=0x20000000; let bad=0;
const ok=(c,...a)=>{ if(!c) bad++; console.log(c?'ok  ':'FAIL',...a); };
(async()=>{ const b=await prep('s3'), u=b.ui, tab=[[9500, 10500], [7600, 8400], [7307, 8077], [5937, 6563], [5135, 5675], [4750, 5250], [3992, 4412], [2500, 2764], [1584, 1750], [1397, 1545], [297, 329], [237, 263], [76, 84]];                /* Uniden's pulse gaps, one per kind of gun */
 const pulse=(ms,gun=0,each)=>{ const us=(tab[gun][0]+tab[gun][1])>>1; for(let t=0;t<ms;t+=20){ for(let i=0;i<9;i++){ u.w32(P+0x570+4*i,Math.round(us/0.452)); u.w32(P+0x594+4*i,2); } u.w8(P+0x56d,9);     /* nine gaps, nine short pulses, in timer ticks */ b.run(20); if(each) each(t); } };
 const on=()=>u.r32(P+0xe90)>>>28===4, held=()=>u.r16(P+0xed8), sp=()=>u.r8(P+0x272), fb=()=>Buffer.from(new Uint8Array(u.fb.buffer.slice(u.fb.byteOffset,u.fb.byteOffset+10240))).toString('base64');
 const hit=(name,v0,v1,o={})=>{ b.pos.v=v0; b.sig=o.sig||null; b.run(5000); let at=null,first=null,changed=0,seen=0; const was=sp(); pulse(o.ms||4000,o.gun,t=>{ if(on()){ if(at===null){ at=t; first=fb(); b.pos.v=v1; } else if(fb()!==first) changed++; seen++; } });
  const h=held(); shot(b,name+' '+(h&255)); const end=sp(); ok(at!==null&&changed===0&&(o.nogps?h===0x200:h===(0x100|was)),name,`shown after ${at} ms, speed before ${was}, on screen ${h>>8===1?h&255:'none'}, speed at the end ${end}, repaints ${changed}`);
  b.sig=null; let t=0; for(;t<15000&&(on()||held());t+=50) b.run(50); ok(t<15000&&held()===0,'   over and forgotten after',t,'ms'); b.run(3000); };
 hit('braking',38,18); hit('again, slower',20,20); hit('three figures',60,40); hit('standing',0,0); hit('K at the same time',30,12,{sig:{band:'K',freq:24150,level:4}});
 for(let g=0;g<13;g++) if(tab[g][0]) hit('gun '+g,25,15,{gun:g,ms:1500});
 u.w8(P+0x51c,2); b.run(3000); hit('km/h',60,40); u.w8(P+0x51c,1); b.run(3000);
 b.pos.on=false; b.run(20000); hit('no GPS',30,30,{nogps:1});
 ok(!b.err&&!(b.restarts||0),'no faults or restarts',b.err,b.restarts||0,'stack',u.e.g_spmin().toString(16)); save('/tmp/laser.png'); process.exit(bad?1:0); })();
