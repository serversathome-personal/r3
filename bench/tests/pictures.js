/* Takes the pictures for the README from the running firmware: docs/pics/*.png and settings-wheel.gif. Needs Python with Pillow and numpy.
   node bench/tests/pictures.js */
const {prep,M}=require('./drive.js'); const fs=require('fs'), {execFileSync}=require('child_process'); const P=0x20000000, out=__dirname+'/../../docs/pics/', S={}, G=[];
const px=b=>Buffer.from(new Uint8Array(b.ui.fb.buffer.slice(b.ui.fb.byteOffset,b.ui.fb.byteOffset+10240))).toString('base64'), snap=(b,n)=>{ S[n]=px(b); };
const tap=(b,p,w=300)=>{ b.press(1<<p); b.run(130); b.press(0); b.run(w); }, item=b=>b.ui.r8(P+0x4fc), go=(b,i)=>{ for(let k=0;k<110&&item(b)!==i;k++) tap(b,5,200); b.run(500); }, mask=(b,v,m)=>b.ui.w32(P+0xe84,0x2a500000|v);
(async()=>{ let b; const still=async()=>{ b=await prep('s3'); b.pos.v=0; }, sig=(n,s,w=3000)=>{ b.sig=s; b.run(w); snap(b,n); b.sig=null; b.run(9000); };
 await still(); b.ui.w8(P+0x54a,1); sig('ka',{band:'Ka',freq:34700,level:4}); sig('k',{band:'K',freq:24199,level:3}); sig('mrcd',{band:'MRCD',freq:24125,level:4});
 mask(b,0xfff); sig('kblock',{band:'K',freq:24210,level:3}); sig('two',{band:'Ka',freq:34700,level:4,also:[{band:'K',freq:24210,level:3}]}); mask(b,0); sig('two-loud',{band:'K',freq:24150,level:3,also:[{band:'K',freq:24199,level:4}]});
 b.pos.v=28.2; b.sig={band:'K',freq:24150,level:4}; b.run(5000); for(let i=0;i<9000;i++){ b.ui.w16(P+0x24,8); b.tick(); } snap(b,'laser');
 await still(); for(let d=0;d<4;d++){ b.clock=Date.UTC(2026,2,1+d,18); b.pos.lat=40; b.sig=null; b.run(9000); b.sig={band:'K',freq:24150,level:4}; b.run(9000); if(d===0) snap(b,'seen'); if(d===3) snap(b,'auto'); }
 await still(); b.sig={band:'K',freq:24100,level:3}; b.run(3000); for(let i=0;i<2;i++) tap(b,1,600); b.run(6000); snap(b,'saved');
 /* driving */
 b=await prep('s3'); b.pos.v=28; b.pos.hdg=45; b.ui.e.s_adcv(0xb40); b.run(6000); for(const [n,side,l] of [['drive-speed',2,4],['drive-time',0,5],['drive-compass',2,3],['drive-voltage',0,2],['drive-altitude',2,1],['drive-scan',1,4]]){ b.ui.w8(P+0x52d,side); b.ui.w8(P+0x530,l); b.run(2600); snap(b,n); }
 for(let i=0;i<6000;i++){ b.ui.w8(P+0x277,1); b.ui.w16(P+0x27a,800); b.tick(); } snap(b,'camera'); b.run(9000); tap(b,5,200); snap(b,'volume');
 /* the wheel */
 await still(); tap(b,4,1500); const roll=(i,keys,n)=>{ go(b,i); if(n) snap(b,n); G.push([800,px(b)]); for(const c of keys){ b.press(c==='f'?16:2); b.run(130); b.press(0); for(let t=0;t<900;t+=20){ b.run(20); G.push([20,px(b)]); } } };
 for(const [i,n] of [[12,'set-switch'],[42,'set-display'],[8,'set-qride'],[74,'set-delete']]){ go(b,i); snap(b,n); } roll(6,'fffb','set-cam'); roll(40,'fffbb','set-color'); roll(78,'ffbb','set-kblk'); roll(48,'fffbb','set-tone'); b.press(16); b.run(1500); b.press(0); b.run(3000); tap(b,4,1500); go(b,0); while(b.ui.r8(P+0x525)===1) tap(b,4,2600); go(b,2); tap(b,4,2600); snap(b,'set-sens');
 /* habits: six days past a door, then the signal keeps going, then it starts too soon */
 const drive=(d,f,see)=>{ b.clock=Date.UTC(2026,2,2+d,18); b.pos.v=20; b.pos.lat=40-1500/M; b.sig=null; b.run(6000); for(let y=-1500;y<900;y+=10){ b.pos.lat=40+y/M; b.sig=y>-1450&&y<-1300?{band:'K',freq:24060+d%4*25,level:3}:f(y); b.run(500); if(see) see(y); } b.sig=null; };
 b=await prep('s3'); const door=y=>Math.abs(y)<150?{band:'K',freq:24124,level:4}:null; for(let d=0;d<8;d++) drive(d,door); drive(8,y=>y>-150&&y<800?{band:'K',freq:24124,level:4}:null,y=>{ if(y===420) snap(b,'odd-past'); }); drive(9,y=>y>-390&&y<150?{band:'K',freq:24124,level:3}:null,y=>{ if(y===-340) snap(b,'odd-early'); });
 b=await prep('s3'); drive(0,door,y=>{ if(y===0) for(let i=0;i<2;i++) tap(b,1,600); }); for(let d=1;d<5;d++) drive(d,()=>null); let done=0; drive(5,()=>null,()=>{ if(!done&&b.ui.r16(P+0xed4)){ done=1; b.run(600); snap(b,'ask'); tap(b,1,500); snap(b,'dropped'); } });
 fs.mkdirSync(out,{recursive:true}); fs.writeFileSync('/tmp/pics.json',JSON.stringify({S,G,out}));
 execFileSync('python3',['-c',`
import json,base64,numpy as np
from PIL import Image
D=json.load(open('/tmp/pics.json'))
def im(b): p=np.frombuffer(base64.b64decode(b),'<u2').reshape(32,160); return Image.fromarray(np.stack([(p>>11)*255//31,(p>>5&63)*255//63,(p&31)*255//31],-1).astype('u1'))
def frame(b): o=Image.new('RGB',(680,168),(24,26,30)); o.paste(im(b).resize((640,128),Image.LANCZOS),(20,20)); return o
for n,b in D['S'].items(): frame(b).quantize(64).save(D['out']+n+'.png',optimize=True)
F=[];T=[];last=None
for ms,b in D['G']:
    if b==last: T[-1]+=ms
    else: F.append(frame(b)); T.append(ms); last=b
F=[f.quantize(48) for f in F]; F[0].save(D['out']+'settings-wheel.gif',save_all=True,append_images=F[1:],duration=T,loop=0,optimize=True)
`]); console.log(Object.keys(S).length,'pictures',b.err); })();
