/* Every reading the bars can be given, for one and for two signals, every band: does the screen code always come back?
   Runs the drawing over the full range of strengths, because one very short bar once made it run away. */
const {open}=require('./lib.js'); const P=0x20000000;
(async()=>{ let bad=0, n=0, most=0; for(const [A,B] of [['K',null],['Ka',null],['X',null],['K','Ka'],['K','K'],['Ka','Ka'],['Ka','K']]) for(const mph of [1]){
 const F={K:24150,Ka:34700,X:10525}, G={K:24199,Ka:35500}; const b=await open(process.argv[2]||'s3'); b.ipt={ui:900,gps:900}; b.pos.v=0; b.run(12000); b.ui.w8(P+0x4fc+0xb,1);
 for(const l of [1,2,3,5]){ b.sig={band:A,freq:F[A],level:l}; if(B) b.sig.also=[{band:B,freq:G[B],level:l}]; b.run(2500);
  for(let raw=0;raw<256;raw+=raw<24?1:9){ for(let r=0;r<3;r++){ for(let i=0;i<8;i++) b.ui.w8(P+0xea0+i,raw); for(let k=0;k<3;k++){ b.ui.w8(P+0xeb0+8*k+4,raw); } b.run(26); } const a=b.ui.e.g_npx(), t=b.ui.r32(P+0x3c); b.run(60); const px=b.ui.e.g_npx()-a; n++; most=Math.max(most,px); if(px>40000){ bad++; console.log('RUNAWAY',A,B,'level',l,'raw',raw,px); b.power&&b.run(1); break; } } b.sig=null; b.run(6500); }
 if(b.err||b.restarts){ bad++; console.log('fault',b.err,b.restarts); } }
 console.log(n,'readings,',bad,'bad; most pixels in 60 ms',most); process.exit(bad?1:0); })();
