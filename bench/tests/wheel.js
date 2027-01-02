/* Settings wheel: every choice of every setting, forward (Menu) and backward (Mute), against Uniden's own text for the same value.
   node bench/tests/wheel.js [kmh|nogps] */
const {prep}=require('./drive.js'); const kmh=process.argv[2]==='kmh', nogps=process.argv[2]==='nogps';
const range=(a,z,s,f)=>{ const r=[]; for(let i=a;i<=z;i+=s) r.push(f(i)); return r; }, sp=v=>v+(kmh?'km/h':'mph'), nums=n=>range(1,n,1,String), clock=(n,s)=>range(0,n-1,1,i=>`${5+(i>>2)}:${String(15*(i&3)).padStart(2,'0')}${s}`);
const L=kmh?[80,140,160,10]:[50,85,100,5];
const pct=range(0,7,1,i=>100-10*i+'%'); const want={ 0:['City','Advanced','Highway'], 1:pct, 2:pct, 3:pct, 6:kmh?['Auto','300m','600m','760m','900m']:['Auto','1000ft','2000ft','2500ft','3000ft'], 8:['Off',...range(L[0],L[1],L[3],sp)], 25:['Wide','Narrow'], 26:['Narrow','Wide','Segmentation'], 37:['Ka/MRCD','MRCD/Ka','Signal'], 38:['X&K','XKKa'],
 40:['Blue','Amber','Green','Pink','Gray','Red','White','Purple'], 41:nogps?['Mode','Scan','Voltage','None']:['Mode','Time','Scan','Voltage','None'], 42:['Speed','Spd+Comp','Compass','Voltage','Altitude'], 43:['mph','km/h'], 44:nums(12), 45:nums(12), 46:nums(12), 47:nums(12), 48:nums(12), 49:nums(5), 50:nums(12), 52:range(0,5,1,String), 53:['Bright','Dim','Dimmer'],
 56:['Bright','Dim','Dimmer'], 58:['Bright','Dim','Dimmer','Dark','Off'], 60:['Off',...range(kmh?10:5,kmh?140:90,L[3],sp)], 62:['Off',...range(L[0],L[2],L[3],sp)], 63:range(-12,12,1,v=>(v<0?'-':'+')+Math.abs(v)) };
const own=[22,23,24,75,76,77,78,79,80,81,82];
const text=b=>{ const n=Math.min(17,b.ui.r32(0x200005f4)); return [...b.ui.ram.subarray(0x5cc,0x5cc+n)].map(c=>c<0x5b?String.fromCharCode(c+32):({0x5b:'km/h',0x5c:'mph',0x5d:'ft',0x5e:'',0x5f:'ti',0x60:'me',0x61:'le',0x62:'vel',0x63:'AM',0x64:'PM'})[c]||'').join('').replace(/ /g,''); };
(async()=>{ const b=await prep('s3'); b.pos.v=0; for(const a of [0x52b,0x567]) b.ui.w8(0x20000000+a,1);      /* MRCD and Gatso on, so that their pages show */
 const it=()=>b.ui.r8(0x200004fc), wix=()=>b.ui.r8(0x20000ed1), tap=(p,w)=>{ b.press(1<<p); b.run(130); b.press(0); b.run(w); };
 const go=w=>{ for(let k=0;k<100;k++){ if(it()===w){ b.run(500); return true; } tap(5,220); } return false; }; let bad=0,n=0;
 const check=(i,o)=>{ const list=want[i]; if(!list) return; n++; const t=text(b), l=list[wix()]; if(i===41&&(l==='Voltage'||l==='None')) return;        /* ours, not in Uniden's text */ if(!l || !(t.endsWith(l+'Hour')||t.endsWith(l)||t.startsWith(l+'Priority')||t===l+'Display') || (i>=44&&i<=52&&!t.endsWith(':'+l))){ bad++; console.log('WRONG',i,o,'Uniden says',t,'wheel says',l); } };
 tap(4,1500); if(kmh){ go(43); tap(4,2600); } if(nogps){ go(4); tap(4,2600); }
 const items=[...Object.keys(want).map(Number).filter(i=>(i<1||i>3)&&(i<54||i>58)),...own], one=i=>{ const s0=b.ui.ram.slice(0x4fc,0x570), k0=b.ui.r32(0x20000e84), a=wix(), len=want[i]?want[i].length:i===81?3:4, seen=[a]; check(i,'start');
  for(let k=0;k<len;k++){ tap(4,2600); check(i,'forward'); seen.push(wix()); } const fwd=seen.join(); const good=range(0,len,1,k=>(a+k)%len).join(); if(fwd!==good){ bad++; console.log('ORDER',i,fwd,'expected',good); }
  const back=[wix()]; for(let k=0;k<len;k++){ tap(1,2600); check(i,'backward'); back.push(wix()); } const g2=range(0,len,1,k=>(a+(len-k))%len).join(); if(back.join()!==g2){ bad++; console.log('BACK',i,back.join(),'expected',g2); }
  const s1=b.ui.ram.slice(0x4fc,0x570), d=[]; for(let k=0;k<s0.length;k++) if(s0[k]!==s1[k] && ![0x55c,0x55e].slice(0,i===26?1:2).includes(0x4fc+k)) d.push((0x4fc+k).toString(16)+':'+s0[k]+'>'+s1[k]); if(d.length||k0!==b.ui.r32(0x20000e84)&&k0){ console.log('note: after a full turn both ways,',i,'left',d.join(' ')||'our word changed'); } };
 for(const i of items){ if(!go(i)){ console.log('not in this menu:',i); continue; } one(i); }
 if(!kmh && !nogps){ go(0); while(b.ui.r8(0x20000525)===1) tap(4,2600); for(const i of [1,2,3]) if(go(i)) one(i); else { bad++; console.log('not reached',i); } }
 if(!nogps) for(const i of [56,58]) if(go(i)) one(i); else { bad++; console.log('not reached',i); }
 for(const i of [54,55,57]) if(go(i)){ bad++; console.log('should be gone',i); }
 console.log(n,'values compared,',bad,'wrong; faults',b.err,'restarts',b.restarts); process.exit(bad?1:0); })();
