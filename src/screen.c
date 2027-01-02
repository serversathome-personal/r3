/* The new display. Uniden's own screen logic still runs, but its pixel writes are switched off (see the patcher); these
   functions paint the result. Every pixel of a screen is written once, already blended, so nothing flickers.
   Included by ui.c. */
#include "font.h"
#define CMD B(0x60000000)
#define DAT B(0x60004000)
#define TOP W(0x20000e90)            /* what each half of the screen shows now, so an unchanged screen costs nothing */
#define BOT W(0x20000e94)
#define CX  H(0x20000e98)            /* the painter: next free column, and the rows it is filling */
#define Y0  B(0x20000e9a)
#define Y1  B(0x20000e9b)
#define LEV H(0x20000e9c)            /* strength bar, in 1/16 pixel */
#define STEP H(0x20000e9e)           /* ms since it last moved */
#define RAWS ((volatile u8*)0x20000ea0)     /* last raw strength by signal type, 8 bytes */
#define FAR H(0x20000ea8)            /* distance at which the current camera came up */
#define SWEEP H(0x20000eaa)
#define LEV2 H(0x20000ec8)           /* the second signal's bar */
#define EDGE ((volatile u8*)0x20000eca)      /* two rows: left and right end of each bar */
#define udiv F(u32(*)(u32,u32),0x137d0)
#define stock_line F(u32(*)(void),0x10784)
#define stock_quant F(u32(*)(u32,u32),0x6d12)
#define stock_alert F(void(*)(u32,u32,u32),0x114ac)
#define stock_idle F(void(*)(void),0x10bea)
#define hour12 F(u32(*)(u32),0xcf18)
#define INFO 0x20000610              /* Uniden's description of the alert on screen: type, then values */
#define FONTS ((const u8*)0x14268)   /* where Uniden's fonts and pictures were */
#define NONE 0xffffffffu
#define WHITE 0xffffff
#define SOFT 0x969eae
#define TRACK 0x222226
#define DIM 0x69
enum { RED=0xff3b30, AMBER=0xffb014, GREEN=0x30d158 };
static const u32 accents[8]={0x5096ff,0xffb014,0x30d158,0xff69b4,0x969eae,0xff4b41,0xffffff,0xbe6eff};
static u32 accent(void){ return accents[B(0x2000051b)&7]; }
static u32 px(u32 c){ return (c>>8&0xf800)|(c>>5&0x7e0)|(c>>3&0x1f); }
/* 8 shades from bg to fg */
static void shades(u16*L,u32 fg,u32 bg){
  for(u32 i=0;i<8;i++){ u32 c=0; for(int s=16;s>=0;s-=8){ u32 f=fg>>s&255,b=bg>>s&255; c=c<<8|((b*(7-i)+f*i)*293+1024)>>11; } L[i]=(u16)px(c); }
}
static void at(u32 x,u32 y){ CMD=0x15; DAT=x; CMD=0x75; DAT=y; CMD=0x5c; }
static void box(u32 x,u32 y,u32 w,u32 h,u32 c){ u32 v=px(c); if(w>160) return; for(u32 e=y+h;y<e;y++){ at(x,y); for(u32 i=w;i;i--){ DAT=v>>8; DAT=v; } } }
static const u8*glyph(u32 g){ return FONTS+GLYPHS+6*g; }
static u32 half(const u8*p){ return p[0]|p[1]<<8; }
#define GW(g) ((g)[2]&31u)
#define GX(g) ((int)((g)[2]>>5)-2)
static u32 shade(const u8*d,u32 n){ n*=3; return half(d+(n>>3))>>(n&7)&7; }
/* one glyph cell: columns x to x+w, rows Y0 to Y1, picture from row top; skip = columns already painted */
static void cell(int x,int top,const u8*g,const u16*L,int skip){
  const u8*d=FONTS+half(g); u32 w=GW(g),h=g[3],n=0; int y0=Y0,y1=Y1;
  for(int y=y0;y<y1;y++){
    u32 r=(u32)(y-top); at((u32)(x+skip),(u32)y); n=r*w+(u32)skip;
    for(u32 i=(u32)skip,e=x+(int)w>160?(u32)(160-x):w;i<e;i++,n++){ u32 v=0; if(r<h) v=shade(d,n); v=L[v]; DAT=v>>8; DAT=v; }
  }
}
static void rows(u32 a,u32 b){ Y0=(u8)a; Y1=(u8)b; CX=0; }
static void upto(int x){ int c=CX; if(x>c){ box((u32)c,Y0,(u32)(x-c),(u32)(Y1-Y0),0); CX=(u16)x; } }
static const u8*look(u32 font,u32 ch){ const u8*m=FONTS+16*font; u32 g=half(m); ch-=32; if(ch>95 || !(m[4+(ch>>3)]>>(ch&7)&1)) return 0; while(ch--) g+=m[4+(ch>>3)]>>(ch&7)&1; return glyph(g); }
static u32 wide(u32 font,const char*s){ u32 w=0; for(;*s;s++){ const u8*g=look(font,(u8)*s); w+=g?g[5]:FONTS[16*font+2]; } return w; }     /* in 1/8 pixel */
static int width(u32 font,const char*s){ return (int)((wide(font,s)+4)>>3); }
static int text8(int x8,int base,u32 font,const char*s,u32 col){
  u16 L[8]; shades(L,col,0);
  for(;*s;s++){
    const u8*g=look(font,(u8)*s); if(!g){ x8+=FONTS[16*font+2]; continue; }
    int x=((x8+4)>>3)+GX(g), skip=CX-x; if(x>=160) break; if(skip<0){ upto(x); skip=0; }
    int w=(int)GW(g); if(skip<w){ cell(x,base-(signed char)g[4],g,L,skip); CX=(u16)(x+w); }
    x8+=g[5];
  }
  return (x8+4)>>3;
}
static int say(int x,int base,u32 font,const char*s,u32 col){ return text8(8*x,base,font,s,col); }
static void right(int x,int base,u32 font,const char*s,u32 col){ text8(8*x-(int)wide(font,s),base,font,s,col); }
static void middle(int base,u32 font,const char*s,u32 col){ int x=640-(int)wide(font,s)/2; text8(x<0?0:x,base,font,s,col); }
static void shape(int x,int y,u32 g,const u16*L){ const u8*p=glyph(g); u32 a=Y0,b=Y1; Y0=(u8)y; Y1=(u8)(y+p[3]); cell(x,y,p,L,0); Y0=(u8)a; Y1=(u8)b; }
/* round-ended bar, w wide, filled to n */
APART static void bar(u32 x0,u32 w,u32 y,u32 h,u32 n,u32 col){
  u16 L[8]; u32 c=h==9?CAP9L:CAP7L, r=(h+1)/2, x=x0; if(n>=w) n=w; else if(n>w-r) n=w-r; if(n && n<2*r) n=2*r;      /* never narrower than its two ends */
  if(n){ shades(L,col,0); shape((int)x,(int)y,c,L); x+=r; box(x,y,n-2*r,h,col); x=x0+n-r; if(n<w) shades(L,col,TRACK); shape((int)x,(int)y,c+1,L); x+=r; }
  else { shades(L,TRACK,0); shape((int)x,(int)y,c,L); x+=r; }
  if(n<w){ u32 e=x0+w-r; if(e>x) box(x,y,e-x,h,TRACK); shades(L,TRACK,0); shape((int)e,(int)y,c+1,L); }
}
/* on/off switch at the right edge */
static void toggle(u32 on){
  u32 c=on?GREEN:0x464852; u16 L[8]; shades(L,c,0); shape(126,8,CAP16L,L); box(134,8,12,16,c); shape(146,8,CAP16R,L);
  const u8*g=glyph(KNOB),*d=FONTS+half(g); u32 kx=on?140:128; shades(L,WHITE,c);
  for(u32 n=0,y=10;y<22;y++) for(u32 x=0;x<12;x++,n++){ u32 v=shade(d,n); if(v){ v=L[v]; at(kx+x,y); DAT=v>>8; DAT=v; } }
}
static void end(void){ upto(160); }
static char*cat(char*p,const char*s){ while((*p=*s)){ p++; s++; } return p; }
static char*num(char*p,u32 v){ char b[8]; u32 n=0; do { u32 q=udiv(v,10); b[n++]=(char)('0'+(v-10*q)); v=q; } while(v && n<8); while(n) *p++=b[--n]; *p=0; return p; }
static char*pad(char*p,u32 v,u32 d){ char b[8]; char*e=num(b,v); for(u32 n=(u32)(e-b);n<d;n++) *p++='0'; return cat(p,b); }
static int same(const char*a,const char*b){ while(*a && *a==*b){ a++; b++; } return *a==*b; }

__attribute__((used)) void clear_hook(void){ W(W(0x20000158))=0; if(TOP==0 && BOT==0) return; box(0,0,160,32,0); TOP=0; BOT=0; }
__attribute__((used)) void boot_clear(void){ for(u32 a=0x20000e90;a<0x20000ed0;a+=4) W(a)=NONE; W(0x20000ed0)=0; W(0x20000ed4)=0; W(0x20000ed8)=0; W(0x20000edc)=0xffff0000u; for(u32 i=0;i<8;i++) RAWS[i]=0; LABEL=0; SEENF=0; clear_hook(); }
/* the self-test screens (held buttons at power-on) and the moving dot of the dark display keep Uniden's look */
APART __attribute__((used)) void raw_bg(u32 x0,u32 x1,u32 y0,u32 y1){ u32 v=W(W(0x20000158)); for(u32 y=y0;y<=y1;y++){ at(x0,y); for(u32 x=x0;x<=x1;x++){ DAT=v>>8; DAT=v; } } TOP=NONE; }
__attribute__((used)) void raw_fg(u32 x0,u32 x1,u32 y0,u32 y1){ u32 a=W(0x20000158),b=W(a); W(a)=W(a+4); raw_bg(x0,x1,y0,y1); W(a)=b; }
__attribute__((used)) void dot_hook(u32 x,u32 y){ box(x,y,2,2,accent()); TOP=NONE; }
__attribute__((used)) void logo_hook(void){ F(void(*)(void),0xd8be)(); TOP=NONE; }

/* What the GPS chip has to add, spread over spare bits of its lockout list: 1 past usual, 2 too early, 3 drop mute? | amount << 2 | sequence << 7 */
#define ASKT H(0x20000ed4)           /* ms left to answer "Drop mute?" */
#define ASKN H(0x20000ed6)           /* the last question, so that each is asked once */
#define HIT H(0x20000ed8)            /* laser: how fast you were going when it hit. 0x100 | speed, or 0x200 without GPS */
#define DONE B(0x20000ed3)           /* it was answered with Mute */
APART static u32 note(void){ u32 v=0; for(u32 i=0;i<10;i++) v|=(FRAME[0x1a+i]>>6&1u)<<i; return B(0x2000026e)==1?v:0; }
/* two small lines at the right edge */
APART static void lines(const char*a,u32 ca,const char*b,u32 cb,int from){
  upto(from); int x=CX; Y1=11; right(157,8,TINY,a,ca); end(); CX=(u16)x; Y0=11; Y1=20; right(157,19,TINY,b,cb); end();
}
APART static void ask(void){
  if(F(u32(*)(void),0x10a7e)()==1) F(void(*)(u32),0xd932)(B(0x20000550));       /* a dark screen lights up as it does for an alert */
  u32 t=9u<<28|DONE; if(TOP!=t){
    clear_hook(); TOP=t; BOT=0; rows(0,20); if(DONE) middle(17,MSG,"Mute dropped",WHITE); else { int x=say(3,16,VAL,"Drop mute?",WHITE); lines("silent 5x",WHITE,"press Mute",SOFT,x+2); return; } end();
  }
  if(!DONE) bar(3,154,21,9,udiv(ASKT,33),accent());        /* time left to answer */
}
/* ---- radar, laser and camera alerts ---- */
static const u32 cols[13]={0,0,0,0,0x408cff,0x30d158,0xffb014,0xff3b30,0xff69b4,0,0x32d7f0,0xaf7dff,0xaf7dff};
static const char names[13][5]={"","","","","","X","K","Ka","POP","","MRCD","RT3","RT4"};
static const u8 rawix[13]={0,0,0,0,0,1,2,3,4,0,5,6,7};
static const char cams[3][12]={"Marked spot","Speed cam","Red light"};
static const u32 camcol[3]={0x78aaff,AMBER,RED};
__attribute__((used)) u32 quant_hook(u32 raw,u32 type){
  RAWS[type<4?type:type==12?4:type==25?5:type==27?6:7]=(u8)raw; return stock_quant(raw,type);
}
/* target length of the strength bar: Uniden's 1 to 5 level, with the raw reading placing it within that step */
static u32 reach(u32 type,u32 level,u32 raw){
  static const u8 tab[8]={0xea,0xea,0xea,0xea,0xea,0xf2,0xfa,0xf6};
  u32 k=rawix[type]; const u8*t=(const u8*)(0x14000+(k==2&&!B(0x20000154)&&B(0x20000525)==1?0xee:tab[k]));
  if(level>5) level=5; if(!level) level=1;
  u32 lo=level==1?0:t[level-2], hi=level==5?t[3]+40u:t[level-1], f=16;
  if(raw && raw<hi && hi>lo) f=raw<=lo?0:udiv(16*(raw-lo),hi-lo);
  return 8+(level-1)*29+(29*f>>4);              /* 8 to 153 */
}
APART static char*dist(char*p,u32 d,u32 ft){ d=10*udiv(d+5,10); if(d<10) d=10; if(d>3000) d=3000; return cat(num(p,d),ft?" ft":" m"); }
static u32 blockof(u32 f){
  for(u32 i=0;i<NK;i++) if(f>=kblocks[2*i] && f<=kblocks[2*i+1] && kmode(f)==MUTE) return i+4;
  return f>=24190&&f<=24208?1:f>=24162&&f<=24174?2:f>=24119&&f<=24128?3:0;
}
static void camera(u32 kind,u32 d,u32 ft){
  if(kind>2) kind=0; u32 id=2u<<28|kind<<20, t=id|d|ft<<16; if((TOP^t)&~0x1ffffu) FAR=(u16)(d<300?300:d);
  if(d>FAR) FAR=(u16)d;
  if(TOP==t) return;
  char s[12]; dist(s,d,ft); rows(0,21); say(3,17,VAL,cams[kind],camcol[kind]); right(157,17,VAL,s,WHITE); end();
  u32 n=154-udiv(140*d,FAR); if(TOP>>28!=2){ box(0,21,160,11,0); } bar(3,154,21,9,n,camcol[kind]); TOP=t; BOT=0;
}
/* moves a bar a quarter of the way to where it should be */
static u32 glide(volatile u16*lev,u32 px){
  u32 want=16*px, now=*lev; if(now==0xffff) now=want; else { int e=(int)(want-now); now=(u32)((int)now+(e>=0?(e+3)/4:-((3-e)/4))); }
  *lev=(u16)now; return now>>4;
}
#define GRAY (DIM*0x10101u+7)
static u32 quiet(u32 lab){ return lab && (lab<3 || (lab>15 && lab<32)); }
APART static void mhz(char*s,u32 ty,u32 f){ if(ty>10) cat(s,"Gatso"); else { u32 k=udiv(f,1000); char*p=num(s,k); *p++='.'; pad(p,f-1000*k,3); } }
/* text for the corner: 1 Auto, 2 Saved, 3 Q-Ride, 16 + K block, 32 + days seen */
APART static void corner(char*s,u32 lab){
  *s=0; if(lab>=0x20){ s[0]=(char)('0'+(LABEL>>4)); s[1]='/'; s[2]=(char)('0'+(LABEL&15)); s[3]=0; }
  else if(lab>16){ cat(s,"K blk0"); s[5]=(char)('0'+lab-16); }
  else if(lab) cat(s,lab==1?"Auto":lab==2?"Saved":lab==3?"Q-Ride":"Muted");
}
/* one of two rows: name, frequency, bar, corner. The bar itself is drawn by pair() */
static void row(u32 i,u32 ty,u32 f,u32 lab,u32 fresh){
  char s[12]; u32 y=16*i, c=quiet(lab)?GRAY:cols[ty]; rows(y,y+16); int b=(int)y+14, x=say(3,b,VAL,names[ty],c)+5; if(x<26) x=26;
  mhz(s,ty,f); say(x,b,VAL,s,quiet(lab)?GRAY:WHITE); x+=58; upto(x); corner(s,lab); int e=*s?122:157;
  if(fresh || EDGE[2*i]!=x || EDGE[2*i+1]!=e){ EDGE[2*i]=(u8)x; EDGE[2*i+1]=(u8)e; box((u32)x,y,(u32)(e-x),16,0); BOT=7u<<28; }
  CX=(u16)e; right(157,b,TINY,s[0]=='K'?s+2:s,quiet(lab)?0x585e6a:0x768092); end();
}
/* Two signals at once. An unmuted one goes on top; otherwise the order depends only on band and frequency, so rows never swap */
static void pair(u32 ty,u32 f,u32 lab,u32 px,const volatile Sig*o){
  u32 oy=o->ty, of=o->f, ol=o->mute, first=quiet(lab)!=quiet(ol)?!quiet(lab):(ty<<16|f)>(oy<<16|of);
  u32 t=((ty<<20|lab<<12)^f)*0x9e3779b1u^((oy<<20|ol<<12)^of)^first<<31, fresh=BOT>>28!=7;
  if(fresh){ LEV=0xffff; TOP=NONE; } if(TOP!=t || fresh) LEV2=TOP==NONE?0xffff:LEV2;
  if(TOP!=t){ row(!first,ty,f,lab,fresh); row(first,oy,of,ol,fresh); TOP=t; }
  u32 n=glide(&LEV,px), m=glide(&LEV2,reach(oy,o->lvl,o->raw)); t=7u<<28|n<<8|m;
  if(BOT!=t){ BOT=t; for(u32 i=0;i<2;i++){ u32 p=i==!first, x=EDGE[2*i], w=EDGE[2*i+1]-x; bar(x,w,16*i+4,7,udiv((p?n:m)*w,154),quiet(p?lab:ol)?GRAY:cols[p?ty:oy]); } }
}
APART static void odd(u32 kind,u32 n,u32 q,int from){
  u32 ft=B(0x2000051c)==1; char s[12];
      u32 m=n*30; char*p=s; if(!ft) dist(s,m,0); else if(m<300) cat(num(p,udiv(m*328+5000,10000)*100)," ft"); else { m=udiv(m+80,161); p=num(p,udiv(m,10)); *p++='.'; cat(num(p,m-10*udiv(m,10))," mi"); }
  (void)q; lines(kind==1?"past usual":"too early",SOFT,s,AMBER,from);
}
/* the speed at the first moment of a laser alert, kept until that alert is over */
APART static u32 hit(u32 on){
  u32 h=HIT; if(!on && !(H(0x20000024)&8)) h=0; else if(!h) h=B(0x2000026e)==1?0x100u|B(0x20000272):0x200;
  HIT=(u16)h; return h;
}
static void alert(void){
  u32 ty=B(INFO), a=W(INFO+4), f=W(INFO+8), st=B(0x2000017a), poi=B(0x20000277), pd=H(0x2000027a), ft=B(0x2000051c)==1; char s[12];
  if(ty==2){ camera(a&255,H(INFO+6),B(INFO+8)==1); return; }
  if(ty==3){
    u32 v=B(0x20000272), t=3u<<28|v|ft<<8; if(TOP==t) return;
    rows(0,20); middle(16,MSG,"Over speed",RED); end(); rows(20,32); cat(num(s,v),ft?" mph":" km/h"); middle(29,TINY,s,SOFT); end(); TOP=t; BOT=0; return;
  }
  if(ty==4){
    if(TOP>>28==4) return;                    /* painted once, so the speed stays what it was at the hit */
    u32 h=hit(1); rows(0,32); if(h&0x100){ const char*unit=ft?"mph":"km/h"; say(3,26,LASER,"Laser",cols[4]); num(s,h&255); int x=157-width(SMALL,unit); right(x-3,26,BIG,s,WHITE); say(x,26,SMALL,unit,SOFT); } else middle(26,LASER,"Laser",cols[4]);
    end(); TOP=4u<<28; BOT=0; return;
  }
  if(ty>12 || !names[ty][0]) return;
  /* the corner: why it is muted, a camera ahead, or how many days it has been seen */
  u32 mute=st==3||st==4, lab=0;
  if(st==3) lab=LABEL==0x80?1:2; else if(st==4) lab=16+blockof(f); else if(poi<3) lab=4; else if(LABEL && LABEL<0x80 && B(0x20000029)) lab=LABEL+0x20u; else if(st==2) lab=3;
  /* what we heard ourselves: the reading behind this alert, and the best other signal */
  u32 live=B(0x20000029), lvl=live?B(0x20000030):a, raw=live?RAWS[rawix[ty]]:0; const volatile Sig*o=0;
  for(u32 i=0;live && i<NSIG;i++){
    const volatile Sig*z=SIGS+i; if(z->age>=2500) continue;
    if(near(z->f,f)){ if(z->ty==ty) raw=z->raw; }
    else if(!o || (!z->mute && o->mute) || (!z->mute==!o->mute && z->lvl>o->lvl)) o=z;
  }
  u32 px=reach(ty,lvl,raw); if(o){ pair(ty,f,lab==4?0:lab,px,o); return; }
  u32 nt=note(), nk=nt&3; if(nk==3 || lab==4 || !live) nk=0; nt=nt>>2&31;
  u32 t=5u<<28|ty<<24|lab<<16; t^=f; if(nk) t^=(nk<<5|nt)*0x20100u; if(lab==4) t^=pd*0x10001u+poi*0x4000000u;
  if(BOT>>28!=5){ if(BOT>>28!=7) LEV=0xffff; TOP=NONE; }   /* a new alert: the bar starts at full length for its strength, no climb */
  u32 c=mute?GRAY:cols[ty];
  if(TOP!=t){
    TOP=t; u32 q=mute?0x585e6a:0x768092; rows(0,20);
    int x=say(3,17,BAND,names[ty],c)+6; if(x<34) x=34;
    mhz(s,ty,f); int fx=say(x,17,FREQ,s,mute?GRAY:WHITE); corner(s,lab);
    if(nk){                                   /* a known door, but not where it is usually heard */
      odd(nk,nt,q,fx); goto bar_part;
    }
    if(lab>=0x20){ x=157-width(SMALL,s)-3-width(TINY,"seen"); if(x>fx) say(x,17,TINY,"seen",q); }
    else if(lab==4){ dist(s,pd,ft); q=camcol[poi]; }
    if(157-width(SMALL,s)>=fx) right(157,17,SMALL,s,q); end();
  }
  bar_part:
  if(BOT>>28!=5){ box(0,20,160,1,0); box(0,30,160,2,0); box(0,21,3,9,0); box(157,21,3,9,0); }
  u32 n=glide(&LEV,px); t=5u<<28|mute<<12|ty<<8|n; if(BOT!=t){ BOT=t; bar(3,154,21,9,n,c); }
}
/* Uniden repaints an alert about twice a second; ours keeps itself current every 25 ms, so the bar moves smoothly */
static void bar_tick(void){
  u32 d=H(0x20000624), dt=STEP+d, b=BOT>>28; for(u32 i=0;i<NSIG;i++){ u32 g=SIGS[i].age+d; SIGS[i].age=(u16)(g>60000?60000:g); }
  if(dt<25){ STEP=(u16)dt; return; } STEP=0;
  if((b==5 || b==7) && B(0x2000018d)==2 && B(0x20000029)) alert();
}
__attribute__((used)) void alert_hook(u32 a,u32 b,u32 c){ stock_alert(a,b,c); alert(); }

/* ---- driving, with the display on ---- */
static const char way[8][3]={"N","NE","E","SE","S","SW","W","NW"};
static void arrow(int cx,u32 dir){
  box((u32)cx-12,0,25,3,0); box((u32)cx-12,28,25,1,0);          /* its cell is 29 rows high, the arrow 25 */
  const u8*g=glyph(ARROW0+(dir&1)),*d=FONTS+half(g); u32 q=dir>>1; u16 L[8]; shades(L,SOFT,0);
  for(u32 y=0;y<25;y++){ at((u32)cx-12,y+3); for(u32 x=0;x<25;x++){ u32 u=q==0?x:q==1?y:q==2?24-x:24-y, v=q==0?y:q==1?24-x:q==2?24-y:x, k=L[shade(d,v*25+u)]; DAT=k>>8; DAT=k; } }
}
static char*tenths(char*p,u32 v){ u32 w=udiv(v,10); p=num(p,w); *p++='.'; return num(p,v-10*w); }
static void idle(void){
  u32 left=B(0x20000178), side=B(0x2000052d), fix=B(0x2000026e)==1, v=0, h=B(0x20000271)&7, sec=B(0x2000026f), min=B(0x20000270); char s[12],r[10]; s[0]=0; { u32 k=kset()>>18&3; if(k) side=k+2; } const char*unit="";
  u32 pace=0; if(side==1){ u32 w=SWEEP+H(0x20000624); if(w>=3200) w=0; SWEEP=(u16)w; pace=udiv(w,20); }
  if(left>1){
    if(left==4) v=B(0x20000014); else if(left==5) v=h; else if(left<4) v=H(0x20000274)|(u32)B(0x20000276)<<16; else v=B(0x20000272)|(left==8?h<<16:0);
  }
  int rv=side==3?3+width(SMALL,"V"):0; u32 volts=B(0x20000014); if(side==3) v^=volts<<8;
  u32 mode=B(0x20000525)!=1?0:B(0x20000154)?1:2, t=(left<<24|side<<20|fix<<19|(B(0x2000051b)&7)<<16|mode<<14)^v*0x10003u^(side?0:min*0x101u+sec*0x4001u)^0x60000000u;
  if(BOT>>28!=6) TOP=NONE;
  if(TOP!=t){
    TOP=t; u32 c=accent(); int x; rows(0,29); r[0]=0; u32 pm=0;
    if(side==0){ if(sec>=24) cat(r,"-:--"); else { pm=sec>=12; char*p=num(r,hour12(sec)); *p++=':'; pad(p,min,2); } }
    else if(side==2) cat(r,mode==0?"Advanced":mode==1?"Highway":"City");
    else if(side==3) tenths(r,volts);
    if(left==4){ tenths(s,volts); unit="V"; }
    else if(left>1){
      if(left<4){ unit=left==2?"ft":"m"; char*p=s; if(B(0x20000276)==1) *p++='-'; v&=0xffff; if(v>=1000){ u32 k=udiv(v,1000); p=num(p,k); *p++=','; pad(p,v-1000*k,3); } else num(p,v); }
      else if(left==5) cat(s,way[h]);
      else { num(s,v&255); unit=left==7||(left==8&&B(0x2000051c)!=1)?"km/h":"mph"; }
      if(!fix) cat(s,left<4?"---":"--");
    }
    if(!s[0]){                                  /* Display: Off, so the time or mode has the screen to itself */
      if(side==0){ x=80-(width(BIG,r)+4+width(SMALL,"PM"))/2; x=say(x,26,BIG,r,c); if(sec<24) say(x+4,26,SMALL,pm?"PM":"AM",SOFT); }
      else if(r[0]) middle(23,MSG,r,c);
    }
    else {
      u32 uw=unit[0]?(u32)(4+width(SMALL,unit)):0, both=left==8; if(both && !r[0]){ cat(r,fix?way[h]:"--"); both=0; }
      int w=width(BIG,s)+(int)uw; if(left==5&&fix) w+=33; x=r[0]?both?3:8:80-w/2; x=say(x,26,BIG,s,c); if(uw) x=say(x+4,26,SMALL,unit,SOFT);
      if(left==5&&fix){ upto(x+8); arrow(x+20,h); CX=(u16)(x+33); }
      if(both && fix){ int e=side==2?152-width(SMALL,r):155-rv-width(FREQ,r); say((x+e-width(VAL,way[h]))/2,26,VAL,way[h],SOFT); }
      if(r[0]) right(side==2?153:155-rv,26,side==2?SMALL:FREQ,r,SOFT); if(rv) say(158-rv,26,SMALL,"V",SOFT);
    }
    end();
  }
  /* Scan: a small light gliding along the bottom edge shows the detector is working */
  t=6u<<28|(side==1)<<16|pace;
  if(BOT!=t){ BOT=t; box(0,29,160,1,0); u16 L[8]; shades(L,accent(),0);
    for(u32 y=30;y<32;y++){ at(0,y); for(u32 i=0;i<160;i++){ int z=(int)i-(int)pace; if(z<0) z=-z; u32 q=side==1&&z<16?L[7-(z>>1)]:0; DAT=q>>8; DAT=q; } } }
}
APART __attribute__((used)) void left_hook(u32 what){ B(0x20000168)=(u8)what; B(0x2000016a)=1; F(void(*)(void),0xd8a0)(); }
__attribute__((used)) void idle_hook(void){ if(ASKT){ ask(); B(0x2000018d)=0; return; } stock_idle(); if(B(0x2000018d)==1) idle(); }

/* ---- messages and menu ---- */
static void setting(const char*name,const char*sub,const char*val,int sw){
  TOP=NONE; BOT=0; u32 vf=VAL; int vw=sw>=0?28:val?width(vf,val):0, room=145-vw;
  if(sub){ rows(0,18); say(6,15,VAL,name,sw>=0?WHITE:SOFT); if(sw>=0) upto(126); else if(val) right(154,15,VAL,val,accent()); end(); rows(18,32); say(6,28,TINY,sub,SOFT); end(); }
  else { rows(0,32); u32 f=VAL; if(width(f,name)>room) f=SMALL; say(6,22,f,name,sw>=0?WHITE:SOFT); if(sw<0 && val) right(154,22,VAL,val,accent()); end(); }
  if(sw>=0) toggle((u32)sw);
}
static void message(const char*s,const char*sub,u32 col,u32 dot){
  TOP=NONE; BOT=0; u32 f=width(MSG,s)>(dot?142:156)?VAL:MSG; int b=sub?17:23; if(f==VAL && width(f,s)>156) f=SMALL;
  rows(0,sub?21:32); if(dot){ int x=80-width(f,s)/2-6; u16 L[8]; shades(L,dot,0); upto(x); Y0=0; cell(x,12,glyph(DOT),L,0); CX=(u16)(x+8); say(x+12,b,f,s,col); } else middle(b,f,s,col);
  end(); if(sub){ rows(21,32); middle(29,TINY,sub,SOFT); end(); }
}
/* ---- settings with several choices: a wheel, seen from the side ----
   The setting's name on top; its choices in a row underneath, the current one large in the middle and the next ones beside
   it. Every value is read from (and for a turn backward, written to) the byte where Uniden keeps it. */
#define MENU B(0x20000ed0)           /* the next line of text is a setting */
#define WIX  B(0x20000ed1)           /* the choice in the middle */
#define BACK B(0x20000ed2)           /* the Mute button turned the wheel */
#define KMH  (B(0x2000051c)!=1)
enum { NUMBER=64, SPEED, SIGNED, COLOR, PERCENT };       /* below 64: which list of names */
/* setting, its byte in 0x200005xx, number of choices, value of the first, step, names */
typedef struct { u8 it,var,n; signed char base,step; u8 names; } Wheel;
static const Wheel wheels[]={
  {1,0x37,8,7,-1,PERCENT},{2,0x38,8,7,-1,PERCENT},{3,0x39,8,7,-1,PERCENT},{6,0x66,5,0,1,3},{8,0x36,9,9,5,SPEED},{25,0x19,2,1,-1,5},{37,0x27,2,0,1,7},{38,0x4b,2,0,1,8},{40,0x1b,8,0,1,COLOR},{42,0x2e,5,5,-1,9},{43,0x1c,2,1,-1,10},
  {44,0x44,12,1,1,NUMBER},{45,0x45,12,1,1,NUMBER},{46,0x49,12,1,1,NUMBER},{47,0x68,12,1,1,NUMBER},{48,0x46,12,1,1,NUMBER},{49,0x47,5,1,1,NUMBER},{50,0x48,12,1,1,NUMBER},{52,0x26,6,0,1,NUMBER},{53,0x50,3,4,-1,11},{56,0x4e,3,4,-1,11},
  {58,0x4f,5,4,-1,11},{60,0x31,19,0,5,SPEED},{62,0x1f,12,9,5,SPEED},{63,0x20,25,-12,1,SIGNED} };
/* lists of names; the first of each is the title, where Uniden's text does not give one */
static const char lists[]="Mode\0City\0Advanced\0Highway\n" "Right side\0Mode\0Time\0Scan\0Voltage\0None\n" "\0Off\0On\0Weak\0Mute\n" "\0Auto\0001000 ft\0002000 ft\0002500 ft\0003000 ft\n"
  "\0Auto\000300 m\000600 m\000760 m\000900 m\n" "K width\0Wide\0Narrow\n" "Ka width\0Narrow\0Wide\0Segments\n" "Priority\0Ka\0Signal\n" "\0X K\0X K Ka\n"
  "\0Speed\0Spd+Comp\0Compass\0Voltage\0Altitude\n" "\0mph\0km/h\n" "\0Bright\0Dim\0Dimmer\0Dark\0Off\n" "\000200 m\000400 m\000600 m\n" "\0002 days\0003 days\0005 days\0Off\n" "\0Blue\0Amber\0Green\0Pink\0Gray\0Red\0White\0Purple\n" "Right side\0Mode\0Scan\0Voltage\0None\n" "Priority\0Ka first\0MRCD first\0Signal\n";
APART static char*nth(char*p,u32 list,u32 k){
  const char*q=lists; while(list) if(*q++=='\n') list--; while(k) if(!*q++) k--; while(*q && *q!='\n') *p++=*q++; *p=0; return p;
}
/* What a setting offers: number of choices (0: not a wheel), which list, and the current one. to>=0 first changes it. */
typedef struct { u32 n,names,base; } Offer;
APART static u32 offer(u32 it,Offer*o,int to){
  if(it==0){                                      /* two bytes make three modes */
    o->n=3; o->names=0; if(to>=0){ B(0x20000525)=to!=1; B(0x20000154)=to==2; } return B(0x20000525)!=1?1:B(0x20000154)?2:0;
  }
  if(it==41){                                     /* no clock without GPS */
    u32 g=B(0x200004fd)==1; o->n=g?5:4; o->names=g?1:15;
    if(to>=0){                                    /* Voltage and None are ours: Uniden is left on Mode */
      if(!g && to) to++; u32 was=kset(), now=(was&~(3u<<18))|(to>2?(u32)to-2:0)<<18; if(now!=was){ KSET=now; set_append(now,SLOT); }
      if(to>2) to=0; B(0x20000529)=!to; B(0x2000052c)=to!=1;
    }
    u32 k=kset()>>18&3; k=k?k+2:B(0x20000529)?0:B(0x2000052c)?2:1; return g||!k?k:k-1;
  }
  if(it==37 && B(0x2000052b)){                    /* with MRCD on, a third choice: which of the two goes first */
    o->n=3; o->names=16; if(to>=0){ B(0x20000527)=to==2; B(0x20000528)=!to; } return B(0x20000527)?2:!B(0x20000528);
  }
  if(it==26){ o->n=3; o->names=6; if(to>=0){ B(0x2000051a)=!to; B(0x2000052a)=to==2; } return B(0x2000052a)?2:!B(0x2000051a); }
  if(it>=22 && it<=24){                           /* K blk1 to 3: three bytes, the one that is 0 counts */
    volatile u8*a=(volatile u8*)0x2000050b+3*(it-22); o->n=4; o->names=2; if(to>=0) for(int i=0;i<3;i++) a[i]=to!=i+1; return !a[0]?1:!a[1]?2:!a[2]?3:0;
  }
  const Wheel*w=wheels; while(w->it!=it) if(++w==wheels+sizeof wheels/sizeof*w){ o->n=0; return 0; }
  volatile signed char*v=(volatile signed char*)(0x20000500+w->var); int b=w->base,st=w->step,x; o->n=w->n; o->names=w->names;
  if(w->names==SPEED){
    if(KMH){ o->n=udiv(((u32)(b+w->n-1)*40+25),50); if(b) b=7; o->n-=(u32)b-1; st=10; }
    o->base=(u32)b; if(to>=0) *v=(signed char)(to?(to+b)*st:0); x=*(volatile u8*)v; return x?udiv((u32)x,(u32)st)-(u32)b:0;
  }
  if(it==6 && KMH) o->names=4;
  if(to>=0){ x=b+st*to; if(it==42 && x>3) x^=1; *v=(signed char)x; }
  x=*v; if(it==42 && x>3) x^=1; return (u32)((x-b)*st);
}
APART static void choice(char*s,const Offer*o,u32 k){
  u32 t=o->names;
  if(t<NUMBER){ nth(s,t,k+1); return; }
  if(t==COLOR){ nth(s,14,k+1); return; }
  if(t==PERCENT) cat(num(s,100-10*k),"%");
  else if(t==NUMBER) num(s,k+o->base);
  else if(t==SPEED){ if(!k) cat(s,"Off"); else cat(num(s,(k+o->base)*(KMH?10:5)),KMH?" km/h":" mph"); }
  else { *s++=k<12?'-':'+'; num(s,k<12?12-k:k-12); }
}
APART static u32 mix(u32 a,u32 b,u32 f){ u32 c=0; for(int i=16;i>=0;i-=8) c=c<<8|((a>>i&255)*(256-f)+(b>>i&255)*f)>>8; return c; }
/* the row of choices, with the wheel off/256 of a notch away from choice k */
APART static void spin(const Offer*o,int k,int off){
  int n=(int)o->n, p=256*k+off, i0=p>>8, f=p&255, x=0, X[8], W[8]; char s[12];
  /* widths first: a choice grows as it nears the middle */
  for(int i=0;i<8;i++){
    int j=i0-3+i, d=256*j-p, a=d<0?-d:d, m=j; if(m<0) m+=n; if(m>=n) m-=n; if(m<0||m>=n) m=0; W[i]=0; X[i]=x; if(n==2 && j!=m) continue;
    choice(s,o,(u32)m); W[i]=(int)wide(SMALL,s); if(a<256) W[i]+=((int)wide(VAL,s)-W[i])*(256-a)>>8; X[i]=x+W[i]/2; x+=W[i]+104;
  }
  x=640-((X[3]*(256-f)+X[4]*f)>>8);
  rows(14,32);
  for(int i=0;i<8;i++){
    int j=i0-3+i, d=256*j-p, a=d<0?-d:d, m=j; if(!W[i]) continue; if(m<0) m+=n; if(m>=n) m-=n;
    choice(s,o,(u32)m); u32 font=a<128?VAL:SMALL, c=o->names==COLOR?accents[m]:accent();
    c=a<256?mix(c,0x787e8e,(u32)a):mix(0x787e8e,0x34363e,a>512?256:(u32)a-256); if(o->names==COLOR && a>=256) c=mix(accents[m],0,150);
    int l=x+X[i]-(int)wide(font,s)/2; if(l<1280 && l+(int)wide(font,s)>0) text8(l,28,font,s,c);
  }
  end();
}
/* any button: Power, Menu, either volume button, Mute. Also cuts Uniden's spoken prompt short, which used to ignore Mute */
__attribute__((used)) u32 pressed(void){ return W(0x50004224) || !W(0x5000424c) || !W(0x50004248) || !W(0x500042d8) || W(0x50004210); }
APART static void show(u32 it,const char*title,const Offer*o,u32 k){
  u32 t=8u<<28|it; int n=(int)o->n, d=TOP==t?(int)k-WIX:0;
  if(TOP!=t){ rows(0,14); middle(11,SMALL,title,SOFT); end(); TOP=t; BOT=0; }
  if(n>2){ if(d>n/2) d-=n; else if(d<-(n-1)/2) d+=n; }          /* the short way round; with an even number, forward */
  static const u8 ease[4]={184,112,56,18}; WIX=(u8)k;
  if(d && d>=-1 && d<=1) for(u32 i=0;i<4 && !pressed();i++){ spin(o,(int)k,d>0?-(int)ease[i]:ease[i]); F(void(*)(void),0x7354)(); }      /* a frame takes about 18 ms */
  if(BOT!=(8u<<28|k)){ spin(o,(int)k,0); if(o->names!=COLOR) BOT=8u<<28|k; }
}
APART static int wheel(char*title,char*colon){
  u32 it=B(0x200004fc); Offer o; o.base=1; u32 k=offer(it,&o,-1); if(!o.n || k>=o.n) return 0; if(it==52) o.base=0;
  char s[16]; if(o.names==PERCENT){ cat(cat(s,it==1?"X":it==2?"K":"Ka")," sensitivity"); title=s; }
  if(o.names<NUMBER){ nth(s,o.names,0); if(*s) title=s; else if(it==42) title="Left side"; else if(it==DAY) title="Day brightness"; else if(it==NIGHT) title="Night brightness"; } if(title!=s && it!=42 && it!=DAY && it!=NIGHT && colon) *colon=0; show(it,title,&o,k); return 1;
}
/* Uniden's text, in its own character codes, becomes one of: name + switch, name + value, question, message */
static void line(void){
  u32 menu=MENU; MENU=0;
  volatile u8*q=(volatile u8*)0x200005cc; u32 n=W(0x200005f4); char s[88]; char*p=s; if(n>17) n=17;
  static const char spec[10][5]={"km/h","mph","ft","","ti","me","le","vel"," AM"," PM"};       /* Uniden's ready-made syllables and units */
  for(u32 i=0;i<n;i++){
    u32 c=q[i]; if(!c || (c>=0x41 && c<0x5e && p!=s && p[-1]>='0' && p[-1]<='9')){ if(p!=s && p[-1]!=' ') *p++=' '; }
    if(c>=0x5b){ if(c<0x65) p=cat(p,spec[c-0x5b]); } else if(c) *p++=(char)(c==0x1c?':':c+32);
  }
  while(p!=s && p[-1]==' ') p--; *p=0; if(p==s){ if(TOP|BOT){ box(0,0,160,32,0); TOP=0; BOT=0; } return; }
  /* sentence case: "Auto Mute" to "Auto mute"; names such as GPS, Ka and X stay, and so does everything after a colon */
  char*c=0; for(char*t=s;*t;t++){ if(*t==':'){ c=t; break; } if(t>s && t[-1]==' ' && t[0]>='A' && t[0]<='Z' && t[1]>='a' && t[1]<='z' && (t[2]>='a' || (*t=='O' && !t[2]))) *t=(char)(*t+32); }
  if(menu){ char*e=c; while(e && e>s && e[-1]==' ') e--; char*q2=s[0]=='G'&&s[1]=='M'?"GMT offset":s[0]=='L'&&s[5]=='S'?"Speed limit":s; if(wheel(q2,q2==s?e:0)) return; }
  if(p[-1]=='?'){ message(s,"Press Menu to confirm",WHITE,0); return; }
  if(c){ char*v=c+1; while(*v==' ') v++; while(c>s && c[-1]==' ') c--; *c=0; setting(s[0]=='L'&&s[5]=='S'?"Speed limit":s,0,v,-1); return; }
  if(s[0]=='G' && s[1]=='M'){ s[3]=0; p=s+4; for(char*t=p;*t && *t!='h';t++) if(*t!=' ') *p++=*t; *p=0; setting(s,0,s+4,-1); return; }
  if(same(s,"Mute on")||same(s,"Mute off")){ message(p[-1]=='n'?"Muted":"Sound on",0,WHITE,0); return; }
  if(p-s>4 && s[0]!='P' && ((p[-3]==' '&&p[-2]=='o'&&p[-1]=='n')||(p[-4]==' '&&p[-3]=='o'&&p[-2]=='f'&&p[-1]=='f'))){ u32 on=p[-1]=='n'; p[on?-3:-4]=0; setting(s,0,0,(int)on); return; }
  if(same(s,"GPS connected")){ message(s,0,WHITE,GREEN); return; }
  if(same(s,"GPS not connected")){ message("No GPS",0,WHITE,RED); return; }
  u32 k=same(s,"Low battery")?AMBER:s[0]=='S'&&s[1]=='y'&&s[2]=='s'?RED:same(s,"Self test")||same(s,"Highway")||same(s,"City")||same(s,"Advanced")?SOFT:WHITE;
  message(s,0,k,0);
}
__attribute__((used)) void line_hook(void){ B(0x2000015f)=0; line(); }
APART __attribute__((used)) void volume_hook(void){
  u32 v=B(0x2000005c); char s[4]; if(v>9) v=9; TOP=NONE; BOT=0; num(s,v); rows(0,20); say(3,17,VAL,"Volume",SOFT); right(157,17,MSG,s,accent()); end();
  box(0,20,160,2,0); box(0,22,3,7,0); box(157,22,3,7,0); box(0,29,160,3,0); bar(3,154,22,7,v>5?154:v*26,accent());
}
/* K blk1 to 9: name, range underneath, setting */
static void kscreen(u32 n,const char*range,u32 m){
  char s[24]; char*p=cat(s,"K blk0  "); s[5]=(char)('0'+n); cat(p,range); Offer o; o.n=4; o.names=2; show(200+n,s,&o,m&3);
}
__attribute__((used)) void kblk_hook(u32 n,u32 m){ static const char r[3][14]={"24.194-24.204","24.166-24.170","24.123-24.124"}; kscreen(n,r[n-1<3?n-1:0],m); }
APART __attribute__((used)) void kaseg_hook(u32 n,u32 on){
  static const u16 e[11]={399,705,903,1191,1587,1803,2163,2379,2613,2829,3001}; char s[8],r[16]; if(--n>9) n=0;
  num(cat(s,"Ka "),n+1); char*p=r; for(u32 i=0;i<2;i++){ u32 v=33000u+e[n+i],k=udiv(v,1000); p=num(p,k); *p++='.'; p=pad(p,v-1000*k,3); if(!i) *p++='-'; } *p=0;
  setting(s,r,0,on==1);
}
