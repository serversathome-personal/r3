/* Every page of the menu with everything turned on, each in our own style: a wheel for choices, a switch for on/off, a question, or one
   of the three pages that only tell something. Uniden's plain "name : value" fails.   node bench/tests/pages.js [off] */
const {prep,shot,save}=require('./drive.js'); const P=0x20000000; let bad=0; const INFO=[83,71,72,73], ASK=[68,69,70,74];
(async()=>{ for(const on of [process.argv[2]==='off'?0:1]){ const b=await prep('s3'), u=b.ui, it=()=>u.r8(P+0x4fc), tap=(p,w=300)=>{ b.press(1<<p); b.run(130); b.press(0); b.run(w); }, px=(x,y)=>new Uint16Array(u.fb.buffer,u.fb.byteOffset,5120)[y*160+x];
 for(const [a,v] of [[0x525,0],[0x4fd,1],[0x4ff,1],[0x52a,1],[0x52b,1],[0x567,1],[0xa8,5]]) u.w8(P+a,v);
 tap(4,1500); const seen=[], kind={}; for(let k=0;k<110&&!seen.includes(it());k++){ const i=it(); seen.push(i); b.run(900);
  /* a switch: a pill 28 wide at the right, lit across its top edge; with "on", flip those that are off */
  const pill=()=>{ let n=0; for(let x=134;x<148;x++) if(px(x,9)) n++; return n===14&&!px(158,12); }, green=()=>{ const c=px(132,15); return (c>>5&63)>40 && (c>>11)<20; }, wheel=()=>u.r32(P+0xe90)>>>28===8;
  let t=INFO.includes(i)?'info':ASK.includes(i)?'question':wheel()?'wheel':pill()?'switch':'PLAIN'; (kind[t]=kind[t]||[]).push(i); if(t==='PLAIN') bad++; shot(b,i+' '+t);
  if(t==='switch'&&![4,5,16,17].includes(i)&&green()!==!!on){ tap(4,2600); if(green()!==!!on){ bad++; console.log('FAIL switch',i,'did not turn',on?'on':'off'); } shot(b,i+(on?' on':' off')); }
  tap(5,260); }
 console.log(on?'on ':'off','pages',seen.length,JSON.stringify(kind),b.err||''); if(seen.length!==81||b.err) bad++; save('/tmp/pages_'+on+'.png'); }
 console.log('bad',bad); process.exit(bad?1:0); })();
