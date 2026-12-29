typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define F(t,a) ((t)((a)|1))
#define stock_label F(void(*)(u32),0x108b6)
#define bitmap      F(void(*)(u32,u32,u32,u32,const u8*),0xd1e6)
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
#define clear_box   F(void(*)(u32,u32,u32,u32),0xd0f8)
#define text        F(void(*)(u32,u32,const char*),0xd53c)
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
#define KEY 0x2a500000u              /* marks the word as ours; anything else reads as "all Off" */
#define FONT B(W(0x20000158)+0xe)
#define ITEM 74
#define NK 6
#define K0 75
#define S0 81                        /* Mute Range, Auto Learn */
#define NS 2
enum { OFF, ON, WEAK, MUTE };
__attribute__((section(".text.entry"),used)) const volatile u16 kblocks[2*NK]={0};
__attribute__((used)) const volatile u32 learn_bands=0x17;

/* two bits per block, then bits 12-13 mute range, 14-15 days to learn (3 = off); 0 is the default for each. RAM copy is read back from the settings page whenever it does not carry the key (power-up). */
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
/* Small labels in the style of Uniden's "Mute Mem": 48 x 8, one bit per pixel, first 44 columns shown */
static const u8 auto_mem[48]={0,0,0,0,0,0,112,4,0,27,0,0,138,47,56,31,57,160,138,36,68,21,69,80,250,36,68,21,125,80,138,100,68,17,65,80,137,163,56,17,61,80,0,0,0,0,0,0};
static const u8 seen_of[48]={0,0,0,0,0,0,120,0,0,0,2,0,129,199,60,0,4,0,114,40,162,0,8,0,11,239,162,0,16,0,10,8,34,0,32,0,241,231,162,0,64,0,0,0,0,0,0,0};       /* "Seen  / " */
static const u8 digit[5][6]={{2,6,2,2,2,7},{6,9,1,2,4,15},{14,1,6,1,1,14},{2,6,10,15,2,2},{15,8,14,1,1,14}};       /* 1 to 5, 4 pixels wide */
static const u8 need[4]={3,5,2,0};           /* days to learn, by setting; 0 = learning off */

/* What to show in the "Mute Mem" corner. The GPS chip marks each active lockout it learned itself, and reports how many
   days it has heard the current signal; a sequence number tells a fresh count from the last alert's. */
static void label(void){
  u32 x=FRAME[0xc]>>2&31, seq=x>>3, n=x&7, old=LABEL, now=0, f=H(0x2000002c), tol=f<30000?15:25;
  if(!B(0x20000029)){ SEQ0=(u8)seq; SEENF=0; }
  else if(B(0x200000aa)==1){
    int learned=0, hand=0;
    for(u32 i=0;i<10;i++){
      u32 hi=FRAME[0x1a+i], d=((hi&31)<<7|(FRAME[0x10+i]&127))*10;
      if(d && d+tol>=f && f+tol>=d){ if(hi&32) learned=1; else hand=1; }
    }
    now=hand?0:learned?0x80:old&0x80;         /* the mute outlasts the lockout by a few seconds */
  }
  else {
    u32 s=SEENF; if(s+tol<f || f+tol<s){ SEENF=(u16)f; SEQ0=(u8)seq; }
    else if(seq!=SEQ0 && n && n<6){ u32 k=need[kset()>>14&3]; if(k && n<=k) now=n<<4|k; }
  }
  if(now!=old){ LABEL=(u8)now; B(0x2000017b)=0xff; }      /* makes stock redraw the corner */
}
__attribute__((used)) void label_hook(u32 st){
  u32 c=LABEL; u8 b[48]; const u8*p=auto_mem;
  if(!B(0x20000029) || !(st==3?c==0x80:st==1 && c && c<0x80)){ stock_label(st); return; }
  stock_label(1);                             /* clears the corner */
  if(st==1){
    u32 a=(c>>4)-1, k=(c&15)-1; if(a>4 || k>4) return;
    for(u32 i=0;i<48;i++) ((volatile u8*)b)[i]=seen_of[i];
    for(u32 y=0;y<6;y++){ b[6*y+9]|=digit[a][y]; b[6*y+11]|=digit[k][y]<<4; }
    p=b;
  }
  W(W(0x20000158)+4)=0x7e0; bitmap(0x6e,0x17,0x2c,8,p); W(W(0x20000158)+4)=0xffff;
}

__attribute__((used)) void cycle(void){
  stock_cycle();
  u32 band=H(0x20000024), dt=H(0x20000624), c=CTMR+dt;
  if(B(0x20000029)){ if(c>2000) c=2000; }        /* never while an alert may be sending a lock or unlock */
  else if(c>=5000){ c=0; if(B(0x200004fe)==1) send_freq(0xa2,(0x3040u|(kset()>>12&15))*10); }
  CTMR=c; label();
  if(B(0x200004fe)!=1 || B(0x2000026e)!=1 || !B(0x20000029) || !(band&0x17u) || (band&~0x17u)){ TMR=3000; return; }
  u32 t=TMR+dt;
  if(t>=(B(0x200000aa)?3200u:4000u)){
    u32 f=H(0x2000002c)+81920u;
    if(B(0x20000514) || !(band&learn_bands) || (!(band&6) && B(0x2000054b)!=1) || (kset()>>14&3)==3) f+=40960u;   /* heard, but do not learn */
    t=0; TMR=0; send_freq(0xa2,f);
  }
  TMR=t;
}
/* On and Weak: a K hit is dropped before it becomes an alert */
__attribute__((used)) void accept_hook(u32 type,u32 level){
  u32 m=kmode(H(0x200004b8));
  if(m==ON || (m==WEAK && level<4)) return;
  stock_accept(type,level);
}
__attribute__((used)) int block_hook(void){
  if(stock_block()) return 1;
  return (H(0x20000024)&2) && kmode(H(0x2000002c))==MUTE;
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
static void put(char*p,u32 mhz){ u32 r=mhz-24000; p[0]='2'; p[1]='4'; p[2]='.'; p[3]='0'; p[4]='0'; volatile char*q=p; while(r>=100){ r-=100; q[3]++; } while(r>=10){ r-=10; q[4]++; } p[5]='0'+r; p[6]=0; }
__attribute__((used)) u32 draw_hook(void){
  u32 it=B(0x200004fc);
  if(it<ITEM) return stock_draw();
  if(it==ITEM){ draw_line("Delete All Auto?"); return 0; }
  if(it>=S0){
    u32 v=kset();
    if(it==S0){ v=v>>12&3; draw_line(v==1?"Mute Range:600m":v==2?"Mute Range:200m":"Mute Range:400m"); }
    else { v=v>>14&3; draw_line(v==1?"Auto Learn:5days":v==2?"Auto Learn:2days":v==3?"Auto Learn: Off":"Auto Learn:3days"); }
    return 0;
  }
  it-=K0; if(it>=NK) return 0;
  u32 m=(kset()>>(2*it))&3, n=it+4, x=m==MUTE?6:m==WEAK?4:14;
  char s[8]; s[0]='K'; s[1]=' '; s[2]='b'; s[3]='l'; s[4]='k'; s[5]='0'+n; s[6]=0;
  clear_box(3,0x9d,3,0x1c);
  FONT=0; text(x,3,s);
  FONT=2; put(s,kblocks[2*it]); text(x+0x33,3,s); put(s+1,kblocks[2*it+1]); s[0]='-'; text(x+0x30,0x11,s);
  FONT=0; text(x+0x64,3,m==OFF?":Off":m==ON?":On":m==WEAK?":Weak":":Mute");
  return 1;
}
/* runs in place of reading the item number for the settings-menu "change" table */
__attribute__((used)) u32 act_hook(void){
  u32 it=B(0x200000ee);
  if(it==ITEM) return 69;                     /* shares the exit path of "Delete All Mute?"; del_hook tells them apart */
  if(it<ITEM) return it;
  if(it<K0+NK){
    u32 s=2*(it-K0), v=kset(), m=(v>>s)+1&3;
    v=(v&~(3u<<s))|m<<s; KSET=v; set_append(v,SLOT);
    if(B(0x20000501)) beep();
  }
  else if(it<S0+NS){
    u32 v=kset(), s=it==S0?12:14, m=(v>>s&3)+1; if(it==S0?m>2:m>3) m=0;
    v=(v&~(3u<<s))|m<<s;
    KSET=v; set_append(v,SLOT); CTMR=4000;
    if(B(0x20000501)) beep();
  }
  return 255;                                 /* the table's own "do nothing, redraw" entry */
}
__attribute__((used)) void del_hook(void){
  if(B(0x200000ee)!=ITEM){ stock_delmute(); return; }
  gps_wake(); send_freq(0xa2,81920u); draw_done(); refresh();
  for(u32 i=0;i<40;i++) wait_ms(50);
  mute_reset();
}
/* factory reset: our blocks go back to Off too */
__attribute__((used)) void reset_hook(void){ if(kset()!=KEY){ KSET=KEY; set_append(KEY,SLOT); } stock_save(); }
