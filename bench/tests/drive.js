const {open,shot,save}=require('./lib.js'); const M=111306.578;
const prep=async k=>{ const b=await open(k); b.ipt={ui:900,gps:900}; b.pos.lat=40-1200/M; b.pos.v=0; b.run(16000); return b; };
/* one pass, south to north. src: [{y,band,freq,range}] */
const pass=(b,day,src,cb,o={})=>{ const v=o.v||25,span=o.span||1100; b.clock=Date.UTC(2026,2,2+day,o.hour||18,0,0); let y=-span; b.pos.v=v; b.pos.lat=40+y/M; b.sig=null; b.run(4000); let maxm=0,sound=0; const rows=[];
 while(y<span){ y+=v; b.pos.lat=40+y/M; const s=src.map(s=>({s,d:Math.abs(y-s.y)})).filter(x=>x.d<x.s.range).sort((p,q)=>p.d-q.d)[0]; b.sig=s?{band:s.s.band,freq:s.s.freq,level:Math.min(5,Math.max(1,Math.ceil(5*(1-s.d/s.s.range))))}:null; if(cb)cb(b,y); if(!b.run(1000)){ console.log('STOP',b.err,b.upd); return null; }
  rows.push({y,sig:!!s,muted:b.ui.r8(0x200000aa),active:b.ui.r8(0x20000029),locks:b.locks().length}); } b.sig=null; return rows; };
const sum=r=>{ if(!r)return 'stopped'; const s=r.filter(x=>x.sig),m=s.filter(x=>x.muted); return `signal ${s.length}s, muted ${m.length}s, locks near ${Math.max(...r.map(x=>x.locks))} from ${(r.find(x=>x.locks)||{}).y} to ${(r.filter(x=>x.locks).pop()||{}).y}`; };
module.exports={prep,pass,sum,M,shot,save};
if(require.main===module)(async()=>{ for(const k of process.argv.slice(2)){ const b=await prep(k); const ev=[]; b.onlog=m=>ev.push(m.k+(m.mhz?' '+m.mhz:'')); console.log('==',k,b.err);
 for(let d=0;d<6;d++){ ev.length=0; const r=pass(b,d,[{y:0,band:'K',freq:24150,range:350}],(b,y)=>{ if(y===0)shot(b,k+' day '+(d+1)+' at the source'); }); console.log('day',d+1,sum(r),'| sent',JSON.stringify(ev.reduce((a,x)=>(a[x]=(a[x]||0)+1,a),{})),'stored',b.gps.r16(0x2000003c)); if(!r)break; }
 console.log('wdg ms',b.ui.e.g_wdgap()/10,b.gps.e.g_wdgap()/10,'stack',b.ui.e.g_spmin().toString(16),b.gps.e.g_spmin().toString(16),'spi',b.gps.e.g_spiviol(),b.gps.e.g_spicross(),'restarts',b.restarts||0); } save('/tmp/drive.png'); })();
