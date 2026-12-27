/* jx_street_trash_godmode 1.6, VODKA 1.0.2.1 / VISE x64.
   ArcadeGameSurvivor has a managed health component separate from ped HP.
   Reacquire after garbage collection. Never retain just a health pointer. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
typedef uintptr_t Addr;
typedef uint32_t U32;
#define SURVIVOR 0xc8a2cac4u
#define ARENA 0xd00000u
#define ROOT_CLASS 0xc5360
#define PLAYER_CLASS 0xcef08
#define HEALTH_CLASS 0xd0448
static HANDLE game;
static int god_enabled=1;
static Addr root,player,program,lo,hi;
static unsigned char *copy;
static int get(Addr p,void *dst,size_t n){
 SIZE_T count=0;
 return p && ReadProcessMemory(game,(void*)p,dst,n,&count) && count==n;
}
static Addr ptr(const unsigned char *p){Addr x;memcpy(&x,p,8);return x;}
static U32 word(const unsigned char *p){U32 x;memcpy(&x,p,4);return x;}
static int inside(Addr x){return x>=lo && x<=hi-0x80 && !(x&7);}
static int descriptor(Addr off,Addr tag){
 unsigned char t[0x58];
 return get(program+off,t,sizeof t) && ptr(t+16)==tag && ptr(t+0x50)==program;
}
static int build_matches(void){
 U32 id=0;
 return get(program+16,&id,4) && id==SURVIVOR &&
 descriptor(ROOT_CLASS,0x84be93cb0f358d93ULL) &&
 descriptor(PLAYER_CLASS,0xb758940ba8bbb827ULL) &&
 descriptor(HEALTH_CLASS,0xbf9d9ff248177e6aULL);
}
static float earned_hp,boosted_hp;
static int refill(void){
 unsigned char r[0x78],p[0x68],h[0x54];
 if(!root || !get(root,r,sizeof r) || word(r+16)!=SURVIVOR ||
    ptr(r)!=program+ROOT_CLASS || !get(player,p,sizeof p) ||
    ptr(p)!=program+PLAYER_CLASS) return 0;
 Addr hp=ptr(p+0x40), manager=ptr(p+16), link=0, round=ptr(p+96);
 if(!inside(manager)||!get(manager+40,&link,8)||link!=player||
    !inside(round)||!get(round+8,&link,8)||link!=ptr(r+8)||!inside(link))return 0;
 if(!inside(hp) || !get(hp,h,sizeof h) ||
    ptr(h)!=program+HEALTH_CLASS || !inside(ptr(h+16)) || word(h+0x34)!=0x42c80000) return 0;
 float max,now;
 memcpy(&max,h+0x4c,4);memcpy(&now,h+0x50,4);
 if(!(max>=1 && max<=30000 && now>=0 && now<=max)) return 0;
 if(now==0 || (!god_enabled && !boosted_hp))return 1;
 // An additive upgrade increases the already boosted maximum. A reset
 // or an absolute replacement supplies a fresh unmodified maximum.
 float base=max;
 if(boosted_hp && max>=boosted_hp)base=earned_hp+(max-boosted_hp);
 if(base>10000)return 0;
 float target=god_enabled?3*base:base;
 float pair[2]={target,god_enabled?target:(now>target?target:now)};
 if(max!=target || now!=pair[1]){
    unsigned char check[0x54];
    Addr owner=0;
    if(!build_matches() || !get(player+0x40,&owner,8) || owner!=hp ||
       !get(hp,check,sizeof check) || memcmp(h,check,sizeof h)) return 0;
    SIZE_T n=0;
    if(max!=target){
       if(!WriteProcessMemory(game,(void*)(hp+0x4c),pair,sizeof pair,&n) || n!=sizeof pair)return 0;
#ifdef LIVE
       printf("HP cap %.1f -> %.1f (earned %.1f)\n",max,target,base);fflush(stdout);
#endif
    }else if(!WriteProcessMemory(game,(void*)(hp+0x50),pair+1,4,&n) || n!=4)return 0;
    earned_hp=base;boosted_hp=god_enabled?target:0;
    return god_enabled?2:1;
 }
 if(!god_enabled)boosted_hp=0;
 return 1;
}
/* The survivor session owns a separate elapsed-time component.
   Check its class signature, parent and both survivor callbacks. */
static Addr session;
static Addr follow(Addr a, size_t off){
 Addr x=0;
 if(!inside(a)||!get(a+off,&x,8)||!inside(x))return 0;
 return x;
}
static Addr stopwatch(Addr round,Addr timer){
 Addr events=follow(session,24);
 if(!events||follow(session,8)!=round)return 0;
 Addr list=follow(events,8), component=follow(list,48);
 Addr owner=follow(follow(player,0x90),8);
 if(!component||!owner||follow(component,8)!=owner)return 0;
 Addr type=0,tag=0;
 if(!get(component,&type,8)||!get(type+16,&tag,8)||tag!=0x90c9eb514c990a47ULL)return 0;
 for(unsigned i=0;i<2;i++){
    Addr cb=follow(component,32+8*i);
    unsigned char data[40];
    if(!cb||!get(cb,data,sizeof data)||ptr(data+32)!=program||
       word(data+24)!=(i?0x3ebc3:0x3ebcf))return 0;
 }
 Addr sw=follow(component,24),timer_type=0;
 unsigned char state[24];
 if(!sw||!get(timer,&timer_type,8)||!get(sw,state,24)||ptr(state)!=timer_type||
    word(state+8)!=1||word(state+20)!=0)return 0;
 return sw;
}

static int locate(void){
 MEMORY_BASIC_INFORMATION m;
 root=0;
 for(Addr a=0;VirtualQueryEx(game,(void*)a,&m,sizeof m);){
    Addr start=(Addr)m.BaseAddress;
    a=start+m.RegionSize;
    if(a<=start) break;
    if(m.State!=MEM_COMMIT || m.Type!=MEM_PRIVATE || m.Protect!=PAGE_READWRITE ||
       m.RegionSize!=ARENA || !get(start,copy,ARENA)) continue;
    lo=start;hi=a;
    for(size_t i=0;i<=ARENA-0x78;i+=8){
       if(word(copy+i+16)!=SURVIVOR || !inside(ptr(copy+i+8))) continue;
       program=ptr(copy+i)-ROOT_CLASS;
       if(program<0x10000 || program>0x7fffffffffffULL || (program&0xfff) || !build_matches()) continue;
       for(size_t j=0;j<=ARENA-0x68;j+=8){
          if(ptr(copy+j)==program+PLAYER_CLASS && inside(ptr(copy+j+0x40))){
             root=start+i;player=start+j;
             session=0;
             for(size_t k=0;k<=ARENA-32;k+=8){
                if(ptr(copy+k)==program+0xa8db0 && ptr(copy+k+8)==ptr(copy+j+96)){
                   session=start+k;break;
                }
             }
             int result=refill();
             if(result) return result;
             root=0;
          }
       }
    }
 }
 return 0;
}
/* Only the 18-minute round countdown. The game clock is read-only.
   Offset the round timer's start by the elapsed game time while held. */
#define ROUND_CLASS 0xb7088
#define ROUND_MS 1080000u
static Addr clock_addr;
static U32 frozen_ms, last_start, original_start, last_watch;
static int holding, announced, freeze_requested=1;
static void notice(const char *msg,U32 left){
#ifdef LIVE
 printf("%s %u ms\n",msg,left);fflush(stdout);
#endif
}
/* A compact Win95-style, click-through HUD. All dimensions below are
   logical pixels at 1080p. Only redraw when state or size changes. */
static HWND hud;
static int rate_available=1,rapid=1,rapid_pressed,god_pressed, time_pressed, last_ui=-1, timer_error;
static const char winclass[]="JX_StreetTrash_Trainer_16";
static int scale100=100;
static int px(int n){return (n*scale100+50)/100;}
static void box(HDC dc,int x,int y,int w,int h,COLORREF color){
 RECT r={px(x),px(y),px(x+w),px(y+h)};
 SetDCBrushColor(dc,color);
 FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
#define SILVER RGB(204,204,204)
#define INK RGB(14,14,20)
#define WHITE RGB(255,255,255)
#define SHADOW RGB(117,117,117)
static void bevel(HDC dc,int x,int y,int w,int h,int down,COLORREF face){
 box(dc,x,y,w,h,down?WHITE:INK);
 box(dc,x,y,w-1,h-1,down?SHADOW:WHITE);
 box(dc,x+1,y+1,w-2,h-2,down?SILVER:SHADOW);
 box(dc,x+1,y+1,w-3,h-3,down?INK:SILVER);
 box(dc,x+2,y+2,w-4,h-4,face);
}
static void label(HDC dc,int x,int y,int w,int h,const char *s,int size,int bold,int mono,int center,COLORREF color){
 HFONT f=CreateFontA(-px(size),0,0,0,bold?700:400,0,0,0,ANSI_CHARSET,
  OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,mono?"Consolas":"Tahoma");
 HGDIOBJ old=SelectObject(dc,f);
 RECT r={px(x),px(y),px(x+w),px(y+h)};
 SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
 DrawTextA(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|(center?DT_CENTER:DT_LEFT));
 SelectObject(dc,old);DeleteObject(f);
}
#define W 280
#define H 143
static void paint(HDC d){
 bevel(d,0,0,W,H,0,SILVER);
 for(int x=0;x<W-8;x++)box(d,4+x,4,1,22,RGB(0,12+x*80/272,120+x*75/272));
 box(d,8,7,16,16,INK);
 for(int y=0;y<12;y++)box(d,10+(y<6?6-y/2:5-(y-6)/2),9+y,y<6?5:4-(y-6)/2,1,RGB(255,221,28));
 box(d,13,14,7,2,RGB(255,221,28));
 label(d,29,4,199,22,"JX   STREET TRASH  +3",14,1,0,0,WHITE);
 for(int i=0;i<4;i++) for(int y=0;y<12;y++)box(d,246+i*7-y/3,9+y,4,1,i==3?WHITE:RGB(79+i*44,166+i*26,254));
 for(int i=0;i<3;i++){
   int y=31+26*i;
   bevel(d,12,y+3,16,16,1,WHITE);
   if(i==2?(rapid && rate_available):i?freeze_requested:god_enabled){
     for(int j=0;j<4;j++)box(d,15+j,y+10+j,1,3,INK);
     for(int j=0;j<6;j++)box(d,18+j,y+13-j,1,3,INK);
   }
   label(d,36,y,168,22,i==2?(rapid && !rate_available?"Fire rate x4 (wait)":"Fire rate x4"):i?"Freeze time (<1 min)":"God mode (3x HP)",14,1,0,0,INK);
   bevel(d,209,y,60,22,0,SILVER);
   label(d,209,y,60,21,i==2?"NUM *":i?"NUM -":"NUM +",14,1,1,1,INK);
 }
 bevel(d,8,111,264,24,1,RGB(0,14,8));
 COLORREF led=timer_error?RGB(255,187,51):RGB(84,255,107);
 const char *status=!freeze_requested?"TIMER: OFF":timer_error?"TIMER: WAIT":holding?"TIMER: FROZEN":"TIMER: ARMED";
 label(d,15,112,158,22,status,14,1,1,0,led);
 for(int i=0;i<10;i++)box(d,194+i*7,118,5,10,i<(holding?10:freeze_requested?4:0)?led:RGB(24,73,43));
}
static LRESULT CALLBACK hud_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_NCHITTEST)return HTTRANSPARENT;
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT){
    PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
    HDC buffer=CreateCompatibleDC(dc);
    HBITMAP image=CreateCompatibleBitmap(dc,px(W),px(H));
    HGDIOBJ prev=SelectObject(buffer,image);
    paint(buffer);BitBlt(dc,0,0,px(W),px(H),buffer,0,0,SRCCOPY);
    SelectObject(buffer,prev);DeleteObject(image);DeleteDC(buffer);
    EndPaint(w,&ps);return 0;
 }
 return DefWindowProcA(w,msg,wp,lp);
}
static void open_hud(void){
 SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 WNDCLASSA wc={0};wc.lpfnWndProc=hud_proc;wc.hInstance=GetModuleHandleA(NULL);wc.lpszClassName=winclass;
 if(!RegisterClassA(&wc))return;
 hud=CreateWindowExA(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
 winclass,"JX Street Trash +3",WS_POPUP,0,0,1,1,NULL,NULL,wc.hInstance,NULL);
 if(hud)SetLayeredWindowAttributes(hud,0,248,LWA_ALPHA);
}
static void keys(int plus,int minus,int star,int focused){
 if(focused && plus && !god_pressed)god_enabled=!god_enabled;
 if(focused && minus && !time_pressed){freeze_requested=!freeze_requested;holding=0;timer_error=0;}
 if(focused && star && !rapid_pressed)rapid=!rapid;
 rapid_pressed=star;god_pressed=plus;time_pressed=minus;
}
static void controls(int active){
 MSG msg;
 while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
 HWND front=GetForegroundWindow();DWORD pid=0;RECT r={0};
 GetWindowThreadProcessId(front,&pid);
 int show=active && pid==GetProcessId(game) && !IsIconic(front) && GetClientRect(front,&r) && r.right>=480 && r.bottom>=320;
#ifdef LIVE
 static int wasFocused=-1;
 if(wasFocused!=(pid==GetProcessId(game))){
    wasFocused=pid==GetProcessId(game);
    printf("Game focused=%d client=%ldx%ld\n",wasFocused,r.right,r.bottom);fflush(stdout);
 }
#endif
 keys(!!(GetAsyncKeyState(VK_ADD)&0x8000),!!(GetAsyncKeyState(VK_SUBTRACT)&0x8000),!!(GetAsyncKeyState(VK_MULTIPLY)&0x8000),show);
 if(!hud)return;
 if(!show){if(IsWindowVisible(hud))ShowWindow(hud,SW_HIDE);last_ui=-1;return;}
 POINT pt={0,0};ClientToScreen(front,&pt);
 scale100=min(200,max(87,(int)r.bottom*100/1080));
 int x=pt.x+r.right-px(W)-r.right/55,y=pt.y+r.bottom*12/100;
 int state=god_enabled+2*freeze_requested+4*holding+8*timer_error+16*rapid+32*rate_available+64*scale100;
 static int prevx,prevy;
 if(state!=last_ui||x!=prevx||y!=prevy){
    SetWindowPos(hud,HWND_TOPMOST,x,y,px(W),px(H),SWP_SHOWWINDOW|SWP_NOACTIVATE);
    InvalidateRect(hud,NULL,FALSE);UpdateWindow(hud);
    last_ui=state;prevx=x;prevy=y;
#ifdef LIVE
    printf("HUD %dx%d god=%d freeze=%d holding=%d wait=%d rapid=%d\n",px(W),px(H),god_enabled,freeze_requested,holding,timer_error,rapid);fflush(stdout);
#endif
 }
}

static int read_clock(U32 *now){
 if(!clock_addr){
    Addr vt=0;
    MEMORY_BASIC_INFORMATION m;
    if(!get(program,&vt,8)||!VirtualQueryEx(game,(void*)vt,&m,sizeof m)||
       vt-(Addr)m.AllocationBase!=0x654fd08)return 0;
    clock_addr=(Addr)m.AllocationBase+0xabbef40;
 }
 return get(clock_addr,now,4);
}
static int countdown(void){
 Addr round=0,timer=0,klass=0,confirm=0;
 unsigned char state[24],check[24];
 U32 now,origin;
 if(!freeze_requested || !player || !get(player+0x60,&round,8) ||
    !inside(round) || !get(round,&klass,8) || klass!=program+ROUND_CLASS ||
    !get(round+0x70,&timer,8) || !inside(timer) ||
    !get(round+0x80,&origin,4) || !get(timer,state,24) ||
    word(state+8)!=1 || word(state+20)!=ROUND_MS || !read_clock(&now))return 0;
 U32 start=word(state+12),elapsed=now-start;
 if(elapsed>=ROUND_MS)return 0;
 // An armed timer does not write anything at or above 1:00.
 if(ROUND_MS-elapsed>=60000u){holding=0;announced=0;return 1;}
 Addr sw=stopwatch(round,timer);
 U32 watch_start=0;
 if(!sw || !get(sw+12,&watch_start,4) || now-watch_start>=ROUND_MS)return 0;
 if(!holding || start!=last_start || origin!=original_start || watch_start!=last_watch){
    Addr tag=0;
    if(!build_matches() || !descriptor(ROUND_CLASS,0x42021901cba1fd1fULL) ||
       !get(ptr(state)+16,&tag,8) || tag!=0xae6f955df5893d4bULL)return 0;
    frozen_ms=ROUND_MS-elapsed;
    last_watch=watch_start;original_start=origin;last_start=start;holding=1;
    notice("Holding Street Trash III countdown at",frozen_ms);
 }
 U32 desired=now-(ROUND_MS-frozen_ms);
 if(desired==start)return 1;
 // Keep the stopwatch phase, including its initial one-frame lead.
 U32 delta=desired-start;
 U32 shifted_watch=watch_start+delta;
 U32 check_watch=0;
 if(!get(sw+12,&check_watch,4)||check_watch!=watch_start)return 0;
 if(desired-start>30000 || !get(round+0x70,&confirm,8) || confirm!=timer ||
    !get(timer,check,24) || memcmp(check,state,24))return 0;
 SIZE_T count=0;
 if(!WriteProcessMemory(game,(void*)(timer+12),&desired,4,&count)||count!=4)return 0;
 // Round controller tracks elapsed time independently of its display timer.
 U32 verify=0;
 if(!get(round+0x80,&verify,4)||verify!=origin)return 0;
 U32 shifted=origin+(desired-start);
 if(!WriteProcessMemory(game,(void*)(round+0x80),&shifted,4,&count)||count!=4)return 0;
 if(!WriteProcessMemory(game,(void*)(sw+12),&shifted_watch,4,&count)||count!=4)return 0;
 last_watch=shifted_watch;
 original_start=shifted;
 last_start=desired;
 if(!announced){notice("Session, round and display clocks held at",frozen_ms);announced=1;}
 return 1;
}

/* Rate upgrades belong to the same arcade entity as its health.
   Keep the unmodified value across heap moves and additive pickups. */
#define RATE_CLASS 0xd20f8
#define RATE_TAG 0xc79f7b4ed27255c0ULL
static Addr rate_component;
static float normal_rate,boosted_rate;
static ULONGLONG retry_rate;

static int fire_rate(void){
 Addr hp=follow(player,64),owner=follow(hp,16);
 unsigned char buf[32],check[32];
 if(!owner)return 0;
 if(!rate_component || !get(rate_component,buf,32) ||
    ptr(buf)!=program+RATE_CLASS || ptr(buf+16)!=owner){
   rate_component=0;
   ULONGLONG ticks=GetTickCount64();
   if(ticks<retry_rate)return 0;
   retry_rate=ticks+700;
   if(!descriptor(RATE_CLASS,RATE_TAG)||!get(lo,copy,ARENA))return 0;
   for(size_t i=0;i<=ARENA-32;i+=8){
     if(ptr(copy+i)==program+RATE_CLASS && ptr(copy+i+16)==owner){
       if(rate_component){rate_component=0;return 0;}
       rate_component=lo+i;
     }
   }
   if(!rate_component || !get(rate_component,buf,32) ||
      ptr(buf)!=program+RATE_CLASS || ptr(buf+16)!=owner)return 0;
   retry_rate=0;
 }
 float current;
 memcpy(&current,buf+24,4);
 if(!(current>=0.5f && current<=32.0f))return 0;
 if((rapid && current==boosted_rate) || (!rapid && !boosted_rate))return 1;
 float base=current;
 if(boosted_rate && current>=boosted_rate && current-boosted_rate<=1.0f)
   base=normal_rate+(current-boosted_rate);
 if(!(base>=0.5f && base<=8.0f))return 0;
 float target=rapid?base*4.0f:base;
 if(!build_matches() || !descriptor(RATE_CLASS,RATE_TAG) ||
    follow(follow(player,64),16)!=owner || !get(rate_component,check,32) ||
    memcmp(buf,check,32))return 0;
 SIZE_T count=0;
 if(target!=current && (!WriteProcessMemory(game,(void*)(rate_component+24),&target,4,&count)||count!=4))return 0;
 normal_rate=base;boosted_rate=rapid?target:0;
#ifdef LIVE
 printf("Fire rate %.3f -> %.3f (earned %.3f)\n",current,target,base);fflush(stdout);
#endif
 return 1;
}
static void run(void){
 copy=malloc(ARENA);
 if(!copy)return;
 open_hud();
#ifdef LIVE
 printf("Overlay created=%d error=%lu\n",!!hud,hud?0ul:GetLastError());fflush(stdout);
#endif
 int active=0;
 while(WaitForSingleObject(game,0)==WAIT_TIMEOUT){
    int result=root?refill():locate();
    if(!result)root=0;
    controls(result!=0);
    rate_available=result && fire_rate();
    if(!result){rate_component=0;retry_rate=0;}
    timer_error=0;
    if(!result || !countdown()){
        holding=0;
        timer_error=result && freeze_requested;
        if(timer_error && (!session || !follow(session,24)))root=0;
    }
#ifdef LIVE
    if(active!=!!result || result==2){
       puts(result==2?"Refilled arcade HP":result?"Arcade player verified":"Waiting for Street Trash III");
       fflush(stdout);
    }
#endif
    active=!!result;
    DWORD delay=active?(holding?5:12):1500;
    HANDLE handles[]={game};
    if(MsgWaitForMultipleObjects(1,handles,FALSE,delay,QS_ALLINPUT)==WAIT_OBJECT_0)break;
 }
 if(hud)DestroyWindow(hud);
 free(copy);
}
#ifdef LIVE
int main(int argc,char **argv){
 if(argc!=2 && argc!=3)return 1;
 // Optional handoff from the v1.5 helper in an already running round.
 if(argc==3){
    normal_rate=(float)atof(argv[2]);
    if(!(normal_rate>=0.5f && normal_rate<=8))return 1;
    boosted_rate=normal_rate*4;
 }
 game=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION|SYNCHRONIZE,FALSE,strtoul(argv[1],0,10));
 char path[MAX_PATH]; DWORD n=MAX_PATH;
 if(!game || !QueryFullProcessImageNameA(game,0,path,&n) || n<10 || _stricmp(path+n-10,"\\vodka.exe"))return 2;
 run();CloseHandle(game);return 0;
}
#else
static DWORD WINAPI worker(LPVOID ctx){
 HMODULE pinned;
 if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCSTR)ctx,&pinned))return 1;
 game=GetCurrentProcess();run();return 0;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,LPVOID unused){
 if(reason==DLL_PROCESS_ATTACH){
    char path[MAX_PATH];DWORD n=GetModuleFileNameA(NULL,path,MAX_PATH);
    if(n>=10 && n<MAX_PATH && !_stricmp(path+n-10,"\\vodka.exe")){
       HANDLE t=CreateThread(NULL,0,worker,dll,0,NULL);
       if(t)CloseHandle(t);
    }
 }
 return TRUE;
}
#endif



