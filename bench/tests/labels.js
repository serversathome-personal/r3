/* The corner of the alert screen: Seen 1/3, Seen 2/3, Auto Mem, Mute Mem. Prints the label code and saves labels.png */
const {prep}=require('./drive.js'); const {shot,save}=require('./lib.js');
(async()=>{ const b=await prep('s3'), lab=()=>b.ui.r8(0x20000e8c).toString(16), K={band:'K',freq:24150,level:5};
 const want=['13','23','80','80'];
 for(let d=0;d<4;d++){ b.clock=Date.UTC(2026,2,1+d,18); b.pos.lat=40; b.pos.v=0; b.sig=null; b.run(9000); b.sig=K; b.run(9000); console.log(lab()===want[d]?'ok  ':'FAIL','day',d+1,'label',lab()); shot(b,'day '+(d+1)); }
 b.sig=null; b.run(12000); b.sig={band:'K',freq:24100,level:3}; b.run(3000); for(let i=0;i<2;i++){ b.press(2); b.run(150); b.press(0); b.run(600); } b.run(6000); let on=0; for(let i=0;i<100;i++){ b.run(10); on+=b.ui.r8(0x200000aa)===1; }      /* Uniden's flag blinks off for a moment now and then, in stock too */
 console.log(lab()==='0'&&on>50?'ok  ':'FAIL','saved by hand: stock label'); shot(b,'by hand'); save('labels.png'); })();
