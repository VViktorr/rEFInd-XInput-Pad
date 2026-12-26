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
int main(void){
    bs.LocateHandleBuffer=locate;bs.HandleProtocol=handle;bs.FreePool=release;
    io.control=control;io.device=dev;io.iface=iface;io.endpoint=ep;io.sync=syncTest;io.async=asyncTest;
    EFI_INPUT_KEY k={0};
    assert(!poll54(&k)&&!pad54&&seen54==0x6013 && !calls);
    assert(dock61==1);for(int j=0;j<9;j++)assert(!poll54(&k));assert(dock61==2);assert(!poll54(&k)&&dock61==3);
    pid=0x310b;
    for(int j=0;j<20;j++)assert(!poll54(&k));
    assert(pad54 && calls==1 && leds==1);
    assert(select54(0,0));for(int j=0;j<40;j++)assert(!poll54(&k));assert(!polling && !pad54);
    for(int i=1;i<=6;i++){
        int prev=leds;
        assert(select54(i,0));assert(!poll54(&k));assert(pad54);
        assert(leds==prev+(i!=1 && i!=5));assert(!!cb==(i>=5));
        UINT16 masks[]={1,2,4,8,4096,8192,32768},sc[]={SCAN_UP,SCAN_DOWN,SCAN_LEFT,SCAN_RIGHT,0,SCAN_ESC,SCAN_ESC};
        for(int j=0;j<7;j++){
            send54(masks[j]);assert(poll54(&k)&&k.ScanCode==sc[j]&&k.UnicodeChar==(j==4?13:0));
            send54(masks[j]);assert(!poll54(&k));send54(0);assert(!poll54(&k));
        }
    }
    assert(cancelled==2);
    reject=1;assert(!select54(2,0)&&blocked54&&cb);
    reject=0;assert(select54(3,0)&&!blocked54&&!cb&&cancelled==3);
    assert(!poll54(&k));malformed=1;assert(!poll54(&k)&&unknown54==1);malformed=0;
    pid=0x6013;assert(!poll54(&k)&&!pad54);assert(!poll54(&k));pid=0x310b;
    for(int j=0;j<20;j++)assert(!poll54(&k));assert(pad54);
    silent=1;autoCount=0;assert(select54(1,1));
    for(int j=0;j<900 && auto54;j++)assert(!poll54(&k));
    assert(!auto54&&!mode&&!cb&&autoCount==6);
    autoCount=0;assert(select54(1,1));while(mode<5)assert(!poll54(&k));
    assert(!poll54(&k));send54(8);assert(poll54(&k)&&!auto54&&mode==5&&k.ScanCode==SCAN_RIGHT);
    PadCB stale=cb;void *prevctx=context;assert(select54(6,0));assert(!poll54(&k));
    UINT8 a[20]={0,20,4};stale(a,20,prevctx,0);assert(!poll54(&k));
    for(int j=0;j<70;j++)send54(0);assert(lost54==7);assert(!poll54(&k));assert(end54()&&!cb);
    failStart=1;assert(select54(5,0));assert(!poll54(&k)&&!async54&&bad54==1);assert(select54(0,0));
    clear54();last54=0;suppress54=FALSE;cap54=32;
    UINT8 buf[20]={0,20};
#define STICK62(x,y) (buf[6]=(UINT16)(x)&255,buf[7]=(UINT16)(x)>>8,buf[8]=(UINT16)(y)&255,buf[9]=(UINT16)(y)>>8,sample54(buf,20,0,EFI_SUCCESS,&k))
    assert(!STICK62(20000,0)&&!stick62);
    assert(!STICK62(0,0)&&!STICK62(15499,-100));
    assert(STICK62(15500,0)&&k.ScanCode==SCAN_RIGHT);
    assert(!STICK62(14000,0)&&!STICK62(0,-32000));
    assert(!STICK62(8500,8500)&&STICK62(-32768,0)&&k.ScanCode==SCAN_LEFT);
    assert(!STICK62(0,0)&&STICK62(-17000,20000)&&k.ScanCode==SCAN_UP);
    assert(!STICK62(0,0)&&STICK62(21000,-32768)&&k.ScanCode==SCAN_DOWN);
    buf[2]=8;assert(STICK62(-21000,-32768)&&k.ScanCode==SCAN_RIGHT);
    buf[2]=0;assert(!STICK62(-21000,-32768)&&!STICK62(0,0));
    assert(!sample54(buf,8,0,EFI_SUCCESS,&k));
    mode=6;failStart=0;assert(!poll54(&k)&&cb);
    assert(!cb(buf,20,context,0)&&!poll54(&k));
    buf[7]=110;assert(!cb(buf,20,context,0)&&poll54(&k)&&k.ScanCode==SCAN_RIGHT);
    assert(!cb(buf,20,context,0)&&!poll54(&k));assert(end54());
    puts("PASS F6 left stick, neutral, signed axes, hysteresis, diagonals, priority, no repeats, USB callback");
    puts("PASS OFF, F1-F6, LED, AUTO exhaustion and selection, D-pad/A/B/Y, switch failure, reconnect, queue overflow, stale callbacks, async unsupported");
}
