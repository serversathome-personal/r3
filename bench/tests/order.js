/* The menu in its own order: for many combinations of settings, every page Uniden's firmware shows is there exactly once, ours are
   where they belong, and stepping back is the exact reverse.   node bench/tests/order.js */
const {open}=require('./lib.js'); const P=0x20000000; let bad=0;
const WANT=[0,1,2,3,11,12,25,13,26,27,28,29,30,31,32,33,34,35,36,14,15,18,16,17,19,20,21,22,23,24,75,76,77,78,79,80,37,39,9,10,44,45,48,49,46,47,50,51,52,60,61,38,81,82,83,40,42,41,43,53,56,58,59,4,5,6,7,8,62,63,64,65,66,67,74,69,70,68,71,72,73];
const walk=(b,key)=>{ const u=b.ui, s=[]; for(let k=0;k<110;k++){ const v=u.r8(P+0x4fc); if(s.includes(v)) return [s,v]; s.push(v); b.press(1<<key); b.run(120); b.press(0); b.run(230); } return [s,-1]; };
(async()=>{ const A={}; for(const f of ['stock','s3']){ const b=await open(f); b.ipt={ui:900,gps:900}; b.pos.v=0; b.run(16000); A[f]=b; }
 const flags={mode:[0x525,0,1],gps:[0x4fd,0,1],cam:[0x4ff,0,1],seg:[0x52a,0,1],mrcd:[0x52b,0,1],gatso:[0x567,0,1],bright:[0xa8,1,5]}, names=Object.keys(flags), n=names.length;
 const combos=[0,127,1,2,4,8,16,32,64,126,125,123,119,111,95,63,0b1010101,0b0101010];
 for(const c of combos){ const r={}; for(const f in A){ const b=A[f], u=b.ui; names.forEach((k,i)=>u.w8(P+flags[k][0],flags[k][1+(c>>i&1)])); b.press(16); b.run(130); b.press(0); b.run(1300); const [s,e]=walk(b,5), [t,e2]=walk(b,3); r[f]=s; if(s[0]!==0||e!==0||e2!==0){ bad++; console.log('FAIL',f,c,'does not come round',s[0],e,e2); } if(t.slice(1).reverse().join()!==s.slice(1).join()){ bad++; console.log('FAIL',f,c,'back is not the reverse'); }
   b.press(16); b.run(1500); b.press(0); b.run(5000); if(b.err){ bad++; console.log('FAIL',b.err); } }
  const gps=c>>1&1, want=new Set([...r.stock.filter(i=>![54,55,57].includes(i)),75,76,77,78,79,80,...(gps?[74,81,82,83]:[])]), got=r.s3, miss=[...want].filter(i=>!got.includes(i)), extra=got.filter(i=>!want.has(i)&&!(c>>6&1&&(i===56||i===58))), ord=WANT.filter(i=>got.includes(i)).join()===got.join();
  if(miss.length||extra.length||!ord) bad++; console.log(miss.length||extra.length||!ord?'FAIL':'ok  ',names.filter((_,i)=>c>>i&1).join('+')||'none','pages',got.length,'missing',miss.join(),'extra',extra.join(),ord?'':'ORDER '+got.join()); }
 console.log('bad',bad); process.exit(bad?1:0); })();
