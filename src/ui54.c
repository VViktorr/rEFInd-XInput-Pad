#include <efi.h>
#include <efilib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
EFI_BOOT_SERVICES bs,*BS=&bs;
EFI_RUNTIME_SERVICES *RT;
EFI_FILE_PROTOCOL *SelfDir;
#define refit_call1_wrapper(f,...) f(__VA_ARGS__)
#define refit_call2_wrapper(f,...) f(__VA_ARGS__)
#define refit_call3_wrapper(f,...) f(__VA_ARGS__)
#define refit_call5_wrapper(f,...) f(__VA_ARGS__)
#define refit_call6_wrapper(f,...) f(__VA_ARGS__)
#undef uefi_call_wrapper
#define uefi_call_wrapper(f,n,...) f(__VA_ARGS__)
#undef SPrint
#define SPrint(...) ((void)0)
#include "refind-0.14.2/refind/patriot54.h"
static UINT16 pid=0x6013,buttons;static UINT8 len=20;
static int calls;
static EFI_STATUS EFIAPI control(PUsb *p,VOID *req,UINT32 dir,UINT32 ms,VOID *data,UINTN size,UINT32 *result){
    const UINT8 expected[]={0xc1,1,0,1,0,0,0x14,0};
    assert(pid==0x310b && dir==0 && ms==25 && size==20 && data && !memcmp(req,expected,8));
    calls++;
    *result=calls==2 ? 0x40 : 0;
    return calls==2 ? EFI_TIMEOUT : EFI_SUCCESS;
}
static PUsb io;
static EFI_HANDLE h=&io;
static EFI_STATUS EFIAPI locate(EFI_LOCATE_SEARCH_TYPE t,EFI_GUID *g,VOID *x,UINTN *n,EFI_HANDLE **l){*l=&h;*n=1;return 0;}
static EFI_STATUS EFIAPI handle(EFI_HANDLE a,EFI_GUID *g,VOID **p){*p=&io;return 0;}
static EFI_STATUS EFIAPI release(VOID *p){return 0;}
static EFI_STATUS EFIAPI dev(PUsb *p,VOID *b){UINT8 d[]={0xc8,0x2d,pid&255,pid>>8};memcpy((UINT8*)b+8,d,4);return 0;}
static EFI_STATUS EFIAPI iface(PUsb *p,VOID *b){UINT8 i[]={2,255,93,1};memcpy((UINT8*)b+4,i,4);return 0;}
static EFI_STATUS EFIAPI ep(PUsb *p,UINT8 k,VOID *b){UINT8 e[]={k?0x84:5,3,32,0};memcpy((UINT8*)b+2,e,4);return 0;}

static PadCB cb;
static void *context;
static int cancelled, leds, reject, silent, malformed, polling,failStart;
static EFI_STATUS EFIAPI asyncTest(PUsb *p,UINT8 ep,BOOLEAN start,UINTN ms,UINTN size,PadCB f,VOID *ctx){
    assert(ep==0x84);
    if(start){
        assert(f && ctx && ms==4 && size==32 && !cb);
        if(failStart)return EFI_UNSUPPORTED;
        cb=f;context=ctx;
    }else{
        assert(cb && !ctx && !f && !size && !ms);
        if(reject)return EFI_DEVICE_ERROR;
        cb=0;cancelled++;
    }
    return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI syncTest(PUsb *p,UINT8 ep,VOID *b,UINTN *n,UINTN timeout,UINT32 *r){
    if(ep==5){assert(*n==3 && !memcmp(b,"\x01\x03\x02",3) && timeout==25);leds++;return 0;}
    assert(!cb && ep==0x84 && *n==32 && mode<5 && timeout==waits[mode]);
    polling++;
    if(silent){*r=64;*n=0;return EFI_TIMEOUT;}
    UINT8 data[]={0,20,buttons&255,buttons>>8};memcpy(b,data,4);*n=malformed?3:len;return 0;
}
static void send54(UINT16 mask){
    buttons=mask;
    if(cb){UINT8 data[20]={0,20,buttons&255,buttons>>8};assert(!cb(data,20,context,0));}
}

EFI_SYSTEM_TABLE st,*ST=&st;
SIMPLE_INPUT_INTERFACE cin54;
SIMPLE_TEXT_OUTPUT_INTERFACE cout54;
#define refit_call4_wrapper(f,...) f(__VA_ARGS__)
#define SwitchToText(a) ((void)0)
#define SwitchToGraphicsAndClear() ((void)0)
#define WaitForInput(a) ((void)0)
static BOOLEAN AllowGraphicsMode;
#define ConHeight 25
#define ConWidth 80
struct {UINTN Timeout,RequestedScreenWidth,RequestedScreenHeight;} GlobalConfig;
#include "mock55.h"
#include "mocktools63.h"
#include "refind-0.14.2/refind/panel54.h"
static UINTN idx;
static EFI_STATUS EFIAPI readkey(SIMPLE_INPUT_INTERFACE *i,EFI_INPUT_KEY *k){
    static EFI_INPUT_KEY keys[]={{SCAN_F1,0},{SCAN_F2,0},{SCAN_F3,0},{SCAN_F4,0},{SCAN_F5,0},{SCAN_F6,0},{0,'0'},{0,'T'},{0,'L'},{0,'S'},{0,'A'},{SCAN_ESC,0},{0,'M'}};
    if(idx>=1&&idx<=6)assert(mode==idx);
    if(idx==7)assert(mode==0);
    if(idx==10)assert(!logging54 && optTime==1);
    if(idx==11)assert(auto54);
    assert(idx<13);*k=keys[idx++];return 0;
}
static EFI_STATUS EFIAPI attr(SIMPLE_TEXT_OUTPUT_INTERFACE *c,UINTN x){return 0;}
static EFI_STATUS EFIAPI pos(SIMPLE_TEXT_OUTPUT_INTERFACE *c,UINTN x,UINTN y){assert(y<24);return 0;}
static EFI_STATUS EFIAPI line(SIMPLE_TEXT_OUTPUT_INTERFACE *c,CHAR16 *s){return 0;}
static EFI_STATUS EFIAPI clear(SIMPLE_TEXT_OUTPUT_INTERFACE *c){return 0;}
static EFI_FILE_PROTOCOL file;
static UINT8 saved[8];
static EFI_STATUS EFIAPI fileOpen(EFI_FILE_PROTOCOL *a,EFI_FILE_PROTOCOL **b,CHAR16 *name,UINT64 m,UINT64 attr){*b=&file;return 0;}
static EFI_STATUS EFIAPI fileRead(EFI_FILE_PROTOCOL *a,UINTN *n,VOID *d){memcpy(d,saved,*n);return 0;}
static EFI_STATUS EFIAPI fileWrite(EFI_FILE_PROTOCOL *a,UINTN *n,VOID *d){memcpy(saved,d,*n);return 0;}
static EFI_STATUS EFIAPI fileClose(EFI_FILE_PROTOCOL *a){return 0;}
#include "mock59.inc"
#include "extra62.inc"
static UINTN i62;
static EFI_STATUS EFIAPI keys62(SIMPLE_INPUT_INTERFACE *i,EFI_INPUT_KEY *k){
    static EFI_INPUT_KEY keys[]={
      {0,13},{SCAN_F12,0},{SCAN_ESC,0},{SCAN_ESC,0},{SCAN_ESC,0},
      {SCAN_F9,0},{0,'4'},{0,'K'},
      {0,'D'},{0,'N'},{SCAN_ESC,0},{SCAN_ESC,0},
      {0,13},{0,'1'},{0,'K'},{SCAN_ESC,0},{SCAN_ESC,0},
      {SCAN_DOWN,0},{0,13},{SCAN_DOWN,0},{0,13},{SCAN_ESC,0},{0,13},{0,13},
      {0,13},{SCAN_UP,0},{0,13},{SCAN_ESC,0},{SCAN_ESC,0},{SCAN_ESC,0}
    };
    assert(i62<sizeof(keys)/sizeof(*keys));*k=keys[i62++];return 0;
}
static void checkPanel62(void){
    SelfDir=NULL;st.ConIn=&cin54;cin54.ReadKeyStroke=keys62;
    assert(select54(0,0));AllowGraphicsMode=TRUE;result62=NULL;
    assert(!dashboard54(0)&&i62==5&&!pending60);
    assert(!dashboard54(0)&&i62==8&&pending60==4&&job63==4);
    pending60=0;result62=L"Test";ask63=10;
    assert(!dashboard54(0)&&i62==12&&!pending60);
    AllowGraphicsMode=FALSE;
    assert(!dashboard54(0)&&i62==17&&!pending60);
    puts("PASS nested test menu, cancel, sequence confirmation, return to tests, text refusal");
    REFIT_MENU_ENTRY icons[10]={0}, *items[10];
    for(int j=0;j<10;j++){icons[j]=(REFIT_MENU_ENTRY){j==3?L"Boot Ustawienia":L"test",j>=4,j>=4?TAG_REBOOT:TAG_LOADER};items[j]=icons+j;}
    REFIT_MENU_SCREEN tmp={items,10};
    icons[3].Title=L"other";assert(!split63(&tmp)&&tmp.EntryCount==10);icons[3].Title=L"Ustawienia";
    REFIT_MENU_ENTRY **borrow=split63(&tmp);
    assert(borrow&&tmp.EntryCount==4&&toolCount63==6);
    for(int j=0;j<10;j++)assert((j<4?tmp.Entries[j]:rack63[j-4])==items[j]);
    assert(dashboard54(0)&&i62==24&&picked63==items[4]);
    assert(!dashboard54(0)&&i62==30&&!picked63);
    free(borrow);rack63=NULL;toolCount63=0;
    puts("PASS four large entries, six tools only in Settings, cancel and confirm exact tool, pad test submenu");
}
int main(void){
    UINT8 pair[]={2,3,12,0,1,0,0,0,2,0,0,0,127,255,4,0};
    UINT8 separate[]={2,3,8,0,1,0,0,0,127,1,4,0,2,3,8,0,2,0,0,0,127,255,4,0};
    assert(path57(separate,sizeof separate,1,0)&&adr57==2&&!combo57);
    assert(path57(pair,sizeof pair,2,1)&&combo57==1&&onGop57==1);
    pair[8]=1;assert(path57(pair,sizeof pair,3,0)&&combo57==1);
    pair[2]=0;assert(!path57(pair,sizeof pair,1,0));
    UINT8 ed[128]={0,255,255,255,255,255,255,0};ed[127]=6;
    assert(edid57(ed,128,1,0));ed[32]=11;assert(!edid57(ed,128,1,0));
    assert(!edid57(ed,100,1,0));
    puts("PASS separate paths, multi-ADR, duplicates, malformed node, EDID checksum and bounds");
    UINT32 v58[4];request59(v58,12);assert(v58[0]==0xc0302 && v58[1]==TV58 && v58[2]==DP58 && v58[3]==0x4ff7f);request59(v58,11);assert(v58[0]==0x80302 && v58[1]==TV58 && v58[2]==0x4ff7f);UINT8 e58[128]={0,255,255,255,255,255,255,0,0x1e,0x6d,0xa0,0xc0};for(int z=0;z<127;z++)e58[127]-=e58[z];assert(identify58((UINT8*)v58,e58,128)==2);e58[127]++;assert(!identify58((UINT8*)v58,e58,128));
    check60();check59();liveTest();check55();checkTables62();checkClone62();assert(mode==6&&display55==0);
    bs.LocateHandleBuffer=locate;bs.HandleProtocol=handle;bs.FreePool=release;
    io.control=control;io.device=dev;io.iface=iface;io.endpoint=ep;io.sync=syncTest;io.async=asyncTest;
    st.ConIn=&cin54;st.ConOut=&cout54;cin54.ReadKeyStroke=readkey;
    cout54.SetAttribute=attr;cout54.SetCursorPosition=pos;cout54.OutputString=line;cout54.ClearScreen=clear;
    assert(!dashboard54(0));assert(!auto54);assert(dashboard54(0));
    SelfDir=&file;file.Open=fileOpen;file.Write=fileWrite;file.Read=fileRead;file.Close=fileClose;
    mode=6;optTime=5;uhd60=TRUE;lift60=TRUE;boot60=3;assert(prefs54(TRUE));mode=1;optTime=2;uhd60=FALSE;lift60=FALSE;boot60=0;assert(prefs54(FALSE)&&mode==6&&optTime==5&&boot60==3&&lift60&&uhd60);
    saved[2]=255;assert(!prefs54(FALSE)&&mode==6);
    puts("PASS panel keys and binary preferences");checkPanel62();
}
