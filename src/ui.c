typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define F(t,a) ((t)((a)|1))
#define stock_cycle F(void(*)(void),0xa6c8)
#define send_freq   F(void(*)(u32,u32),0x532c)
#define stock_block F(int(*)(void),0xa65a)
#define stock_nav   F(u32(*)(u32,u32),0x7c9e)
#define stock_draw  F(u32(*)(void),0x742c)
#define stock_accept F(void(*)(u32,u32),0xc24c)
#define stock_delmute F(void(*)(void),0x9a0a)
#define stock_save  F(void(*)(void),0xb38e)
#define gps_wake    F(void(*)(void),0x91f6)
#define draw_line   F(void(*)(const char*),0xdbc4)
#define draw_done   F(void(*)(void),0xe93c)
#define refresh     F(void(*)(void),0x10784)
#define wait_ms     F(void(*)(u32),0x4f18)
#define mute_reset  F(void(*)(void),0x32e0)
#define beep        F(void(*)(void),0x1d9c)
#define set_append  F(void(*)(u32,void*),0xac68)
#define set_read    F(u32(*)(void*),0xacfc)
#define B(a) (*(volatile u8*)(a))
#define H(a) (*(volatile u16*)(a))
#define W(a) (*(volatile u32*)(a))
#define TMR W(0x20000e80)
#define KSET W(0x20000e84)
#define CTMR W(0x20000e88)
#define LABEL B(0x20000e8c)          /* 0 = stock, 0x80 = learned lockout, else days seen << 4 | days needed */
#define SEQ0 B(0x20000e8d)
#define SEENF H(0x20000e8e)
#define FRAME ((volatile u8*)0x20000249)     /* the GPS chip's once-a-second status message, from its third byte */
#define SLOT ((void*)0x2000013c)     /* settings slot stock R3 firmware sets up but never uses */
#define SUN B(0x20000eda)            /* what the GPS chip last said: 1 up, 2 down, 0 nothing yet */
#define KEY 0x2a500000u              /* marks the word as ours; anything else reads as "all Off" */
#define ITEM 74
#define NK 6
#define K0 75
#define S0 81                        /* Mute Range, Auto Learn */
#define NS 2
enum { OFF, ON, WEAK, MUTE };
__attribute__((section(".text.entry"),used)) const volatile u16 kblocks[2*NK]={0};
__attribute__((used)) const volatile u32 learn_bands=0x17;

/* two bits per block, then bits 12-13 mute range, 14-15 days to learn (3 = off), 16 bright at sunrise, 17 dim at sunset; 0 is the default for each. RAM copy is read back from the settings page whenever it does not carry the key (power-up). */
static u32 kset(void){
  u32 v=KSET;
  if((v&0xfff00000u)!=KEY){ v=set_read(SLOT); if((v&0xfff00000u)!=KEY) v=KEY; KSET=v; }
  return v;
}
static u32 kmode(u32 f){
  u32 v=kset();
  for(u32 i=0;i<NK;i++,v>>=2) if(f>=kblocks[2*i] && f<=kblocks[2*i+1]) return v&3;
  return OFF;
}
static const u8 need[4]={3,5,2,0};           /* days to learn, by setting; 0 = learning off */

#define APART __attribute__((noinline))       /* kept as a function of its own, so build.py can fit it into a gap */

/* Is this frequency locked out here? 1 = learned, 2 = saved by hand */
APART static u32 locked(u32 f){
  u32 r=0, tol=f<30000?15:25;
  for(u32 i=0;i<10;i++){
    u32 hi=FRAME[0x1a+i], d=((hi&31)<<7|(FRAME[0x10+i]&127))*10;
    if(d && d+tol>=f && f+tol>=d){ if(!(hi&32)) return 2; r=1; }
  }
  return r;
}

/* What to show in the corner of an alert. The GPS chip marks each active lockout it learned itself, and reports how many
   days it has heard the current signal; a sequence number tells a fresh count from the last alert's. */
static void label(void){
  u32 band=H(0x20000024), x=FRAME[0xc]>>2&31, seq=x>>3, n=x&7, old=LABEL, now=0, f=H(0x2000002c), tol=f<30000?15:25;
  if(!B(0x20000029)){ SEQ0=(u8)seq; SEENF=0; }
  else if(B(0x200000aa)==1){
    u32 k=locked(f);
    now=k==2?0:k?0x80:old&0x80;         /* the mute outlasts the lockout by a few seconds */
  }
  else {
    u32 s=SEENF; if(s+tol<f || f+tol<s){ SEENF=(u16)f; SEQ0=(u8)seq; }
    else if(seq!=SEQ0 && n && n<6 && (band&0x17u) && !(band&~0x17u)){ u32 k=need[kset()>>14&3]; if(k && n<=k) now=n<<4|k; }
  }
  LABEL=(u8)now;
}
/* The signals heard lately, whichever of them Uniden makes the alert. mute: 0, 1 learned, 2 saved, 16 + K block number */
typedef struct { u16 f; u8 ty,lvl,raw,mute; u16 age; } Sig;
#define SIGS ((volatile Sig*)0x20000eb0)
#define NSIG 3
static u32 apart(u32 a,u32 b){ return a>b?a-b:b-a; }
__attribute__((noinline)) static u32 near(u32 a,u32 b){ return apart(a,b)<=(a<30000?20u:40u); }
#include "screen.c"

/* Auto dim asks for the brightness level at this time of day. With Sunrise or Sunset chosen, the GPS chip's word on the sun
   stands in for the clock; until it has given one, Uniden's own times count (7:30 AM and 8 PM) */
APART __attribute__((used)) u32 dim_hook(u32 h,u32 m){
  if(B(0x200004fe)!=1){ SUN=0; return F(u32(*)(u32,u32),0xd7dc)(h,m); }      /* GPS off: bright, as ever */
  u32 v=kset()>>16&3, s=FRAME[9]>>2&3, day; if(!s || B(0x2000026e)!=1) s=SUN; SUN=(u8)s; day=s==1;       /* no fix: as it last was */
  if(v && s && (v==3 || h<24)){
    if(v!=3 && !(v&(h<12?1:2))){ u32 t=h*60+m; day=h<12?t>=W(0x20000554):t<W(0x20000558); }
    h=day?12:0; m=0;
  }
  return F(u32(*)(u32,u32),0xd7dc)(h,m);
}

/* Uniden reads the Mute button here. While "Drop mute?" is up, the press is an answer and goes no further */
APART __attribute__((used)) u32 mute_hook(void){
  u32 v=W(0x50004210); if(!v || !ASKT) return v;
  if(!DONE){ send_freq(0xa2,0x3080u*10); DONE=1; ASKT=1500; idle_hook(); }
  for(u32 i=0;i<20 && W(0x50004210);i++){ wait_ms(50); F(void(*)(void),0x7354)(); }
  return 0;
}
APART static void asking(u32 dt){
  u32 n=note(), t=ASKT;
  if((n&3)==3 && n!=ASKN){ ASKN=(u16)n; if(!B(0x20000029)){ t=5000; DONE=0; beep(); } }
  ASKT=(u16)(B(0x20000029) || dt>=t?0:t-dt);
}
__attribute__((used)) void cycle(void){
  stock_cycle();
  u32 band=H(0x20000024), dt=H(0x20000624), c=CTMR+dt;
  asking(dt); hit(0);
  if(B(0x20000029)){ if(c>2000) c=2000; }        /* never while an alert may be sending a lock or unlock */
  else if(c>=5000){ c=0; if(B(0x200004fe)==1) send_freq(0xa2,(0x3040u|(kset()>>12&15))*10); }
  CTMR=c; label(); bar_tick();
  if(B(0x200004fe)!=1 || B(0x2000026e)!=1 || !B(0x20000029) || !(band&0x17u) || (band&~0x17u)){ TMR=3000; return; }
  u32 t=TMR+dt;
  if(t>60000) t=60000;
  u32 f=H(0x2000002c), now=0; for(u32 i=0;i<NSIG;i++) if(SIGS[i].age<1200 && near(SIGS[i].f,f)) now=1;       /* an alert outlasts its signal by seconds; where it is really heard counts */
  if(now && t>=(B(0x200000aa)?3200u:4000u)){
    f+=81920u;
    if(B(0x20000514) || !(band&learn_bands) || (!(band&6) && B(0x2000054b)!=1) || (kset()>>14&3)==3) f+=40960u;   /* heard, but do not learn */
    t=B(0x200000aa)?2200:0; TMR=t; send_freq(0xa2,f);          /* a muted signal reports every second, to follow where it is heard */
  }
  TMR=t;
}
APART __attribute__((used)) int block_hook(void){
  if(stock_block()) return 1;
  return (H(0x20000024)&2) && kmode(H(0x2000002c))==MUTE;
}
/* After a lockout ends, Uniden keeps its frequency muted until 5 seconds pass without it, so a signal that never paused stayed
   muted for miles. This leaves its clock running: 5 seconds past the edge, and the sound is back. */
__attribute__((used)) void hold_hook(void){ B(0x200000aa)=1; }
/* why a signal would be muted, by the same rules as the alert itself */
__attribute__((noinline)) static u32 muted(u32 ty,u32 f){
  if(ty==6){
    u32 b=H(0x20000024), g=H(0x2000002c); H(0x20000024)=2; H(0x2000002c)=(u16)f;
    int r=block_hook(); H(0x20000024)=(u16)b; H(0x2000002c)=(u16)g; if(r) return 16+blockof(f);
  }
  return ty<9 && B(0x200004fe)==1 && B(0x2000026e)==1 && (ty<7 || B(0x2000054b)==1) ? locked(f) : 0;
}
/* Every signal that passes Uniden's filters comes through here, and Uniden keeps one. Two changes: all are remembered, so
   a second one can be shown; and a signal that is not muted always wins over one that is, however strong. */
APART __attribute__((used)) void accept_hook(u32 type,u32 level){
  static const u8 slot[9]={0xe,0xc,0xa,0,0x10,0,0x12,0x16,0x14}, kind[9]={7,6,5,0,8,0,10,12,11};
  u32 f=H(0x200004ac+slot[type]), ty=kind[type], now=H(0x20000024), g=H(0x2000002c);
  if(type==1){ u32 m=kmode(f); if(m==ON || (m==WEAK && level<4)) return; }      /* a K block drops it before it becomes an alert */
  u32 m=muted(ty,f), old=0, h=f; if(ty==10) h-=5000;      /* Uniden adds 5000 to MRCD, to tell it from K */
  volatile Sig*s=SIGS;
  for(u32 i=0;i<NSIG;i++){ if(s[i].ty==ty && near(s[i].f,h)){ old=i; break; } if(s[i].age>s[old].age) old=i; }
  s+=old; s->f=(u16)h; s->ty=(u8)ty; s->lvl=(u8)level; s->raw=RAWS[rawix[ty]]; s->mute=(u8)m; s->age=0;
  if(B(0x20000029) && !(now&8)){
    u32 q=B(0x200000aa)==1 || B(0x20000514);
    if(q && !m){ if(apart(f,g)>10){ H(0x20000024)=0; B(0x20000030)=0; } }
    else if(m && !q && !(now==1u<<type && near(f,g))) return;
  }
  stock_accept(type,level);
}
__attribute__((used)) u32 nav_hook(u32 cur,u32 next){
  if(cur==ITEM) return next?S0:69;
  if(cur>=S0){ if(next) return cur==S0+NS-1?stock_nav(69,1):cur+1; return cur==S0?ITEM:cur-1; }
  if(cur==69 && next) return ITEM;
  if(cur>=K0){ if(next) return cur==K0+NK-1?25:cur+1; return cur==K0?24:cur-1; }
  u32 r=stock_nav(cur,next);
  if(next){ if(cur==24 && r==25) return K0; }
  else { if(r==69) return S0+NS-1; if(cur==25 && r==24) return K0+NK-1; }
  return r;
}
APART static void put(char*p,u32 mhz){ u32 r=mhz-24000; p[0]='2'; p[1]='4'; p[2]='.'; p[3]='0'; p[4]='0'; volatile char*q=p; while(r>=100){ r-=100; q[3]++; } while(r>=10){ r-=10; q[4]++; } p[5]='0'+r; p[6]=0; }
APART static void ours(u32 it,u32 v){
    Offer o; if(it==S0){ o.n=3; o.names=12; v=(v>>12&3)+1; show(it,"Mute range",&o,v>2?0:v); }       /* 0 = 400 m, 1 = 600, 2 = 200 */
    else { static const u8 at[4]={1,2,0,3}; o.n=4; o.names=13; show(it,"Auto learn",&o,at[v>>14&3]); }    /* 0 = 3 days, 1 = 5, 2 = 2, 3 = off */
}
APART __attribute__((used)) u32 draw_hook(void){
  u32 it=B(0x200004fc); MENU=1;
  if(it<ITEM) return stock_draw();
  if(it==ITEM){ draw_line("Delete All Auto?"); return 0; }
  if(it>=S0){
    u32 v=kset();
    ours(it,v);
    return 1;
  }
  it-=K0; if(it>=NK) return 0;
  char r[16]; put(r,kblocks[2*it]); r[6]='-'; put(r+7,kblocks[2*it+1]); kscreen(it+4,r,(kset()>>(2*it))&3);
  return 1;
}
/* In the menu's button loop, in place of reading the Menu button: Mute turns the wheel the other way. 0 = act now */
APART __attribute__((used)) u32 back_hook(void){
  if(!W(0x5000424c)){ BACK=0; return 0; }
  if(!W(0x50004210)) return 1;
  u32 it=B(0x200004fc); if(it==54 || (it>=68 && it<=ITEM)) return 1;                 /* Mute never deletes, resets or leaves */
  BACK=1; for(u32 i=0;i<16 && W(0x50004210);i++){ wait_ms(50); F(void(*)(void),0x7354)(); }
  return 0;
}
/* our own settings: one step, either way */
APART static void own(u32 it,u32 back){
  u32 v=kset(), s=it<S0?2*(it-K0):it==S0?12:14, m=v>>s&3;
  if(it<S0) m=back?m-1&3:m+1&3;
  else if(it==S0) m=back?m?m-1:2:m<2?m+1:0;
  else { static const u8 fwd[4]={1,3,0,2}, rev[4]={2,0,3,1}; m=back?rev[m]:fwd[m]; CTMR=4000; }
  if(it==S0) CTMR=4000;
  v=(v&~(3u<<s))|m<<s; KSET=v; set_append(v,SLOT); if(B(0x20000501)) beep();
}
/* runs in place of reading the item number for the settings-menu "change" table */
APART __attribute__((used)) u32 act_hook(void){
  u32 it=B(0x200000ee), back=BACK; BACK=0; MENU=it<68;
  if(it==ITEM) return 69;                     /* shares the exit path of "Delete All Mute?"; del_hook tells them apart */
  if(it==55 || it==57){                       /* these have one choice more than Uniden knows */
    Offer o; u32 k=offer(it,&o,-1); offer(it,&o,(int)(back?k?k-1:o.n-1:k+1<o.n?k+1:0)); B(0x200005f8)=1; if(B(0x20000501)) beep(); return 255;      /* redraw even if Uniden's own text stays the same */
  }
  if(it<ITEM){                                /* Uniden only steps forward, so start two places back */
    Offer o; u32 k; if(back && (k=offer(it,&o,-1),o.n>2) && k<o.n) offer(it,&o,(int)(k<2?k+o.n-2:k-2));
    return it;
  }
  own(it,back);
  return 255;                                 /* the table's own "do nothing, redraw" entry */
}
__attribute__((used)) void del_hook(void){
  if(B(0x200000ee)!=ITEM){ stock_delmute(); return; }
  gps_wake(); send_freq(0xa2,81920u); draw_done(); refresh();
  for(u32 i=0;i<40;i++) wait_ms(50);
  mute_reset();
}
/* factory reset: our blocks go back to Off too */
APART __attribute__((used)) void reset_hook(void){ if(kset()!=KEY){ KSET=KEY; set_append(KEY,SLOT); } stock_save(); }
