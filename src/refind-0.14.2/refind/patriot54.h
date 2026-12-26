// SPDX-License-Identifier: GPL-3.0-or-later
// GNU-EFI x64, firmware calls the interrupt callback with Microsoft ABI.
typedef EFI_STATUS (__attribute__((ms_abi)) *PadCB)(VOID*,UINTN,VOID*,UINT32);
typedef struct PUsb PUsb;
struct PUsb {
    EFI_STATUS (EFIAPI *control)(PUsb*,VOID*,UINT32,UINT32,VOID*,UINTN,UINT32*);
    VOID *bulk;
    EFI_STATUS (EFIAPI *async)(PUsb*,UINT8,BOOLEAN,UINTN,UINTN,PadCB,VOID*);
    EFI_STATUS (EFIAPI *sync)(PUsb*,UINT8,VOID*,UINTN*,UINTN,UINT32*);
    VOID *iso,*asyncIso;
    EFI_STATUS (EFIAPI *device)(PUsb*,VOID*);
    VOID *config;
    EFI_STATUS (EFIAPI *iface)(PUsb*,VOID*);
    EFI_STATUS (EFIAPI *endpoint)(PUsb*,UINT8,VOID*);
};
static EFI_GUID usb54={0x2b2f68d6,0x0cd2,0x44cf,{0x8e,0x8b,0xbb,0xa2,0x0b,0x1b,0x5b,0x75}};
static EFI_HANDLE pad54;
static UINT8 ep54,cap54;
static UINT16 last54;
static INT32 axisX62,axisY62;
static UINT16 stick62;
static BOOLEAN armed62;
// One gesture per departure from neutral. Require centering after reconnect.
// XInput transmits signed little-endian axes. Positive Y means up.
static UINT16 leftStick62(UINT8 *d,UINT16 buttons){
    axisX62=(INT16)(d[6]|((UINT16)d[7]<<8));
    axisY62=(INT16)(d[8]|((UINT16)d[9]<<8));
    INT32 x=axisX62<0?-axisX62:axisX62,y=axisY62<0?-axisY62:axisY62;
    if(buttons & 15){armed62=FALSE;stick62=0;return 0;}
    if(x<=8500 && y<=8500){armed62=TRUE;stick62=0;return 0;}
    if(armed62 && (x>=15500 || y>=15500)){
        armed62=FALSE;
        stick62=x>=y ? (axisX62<0?4:8) : (axisY62<0?2:1);
    }
    return stick62;
}
static UINTN dock61,heartbeat61;
static UINTN seq54,delay54,errors54,reads54,valid54,seen54=0xffff;

static UINTN mode=6, bad54, timeouts54, packets54, changes54, unknown54, idle54;
static UINTN initRc,initUsb,ledRc,ledUsb,readRc,readUsb,button54,raw54,len54;
static BOOLEAN logging54=TRUE,blocked54,async54,auto54,haveLed54,started54,logError54;
static UINTN optTime,autoCount,step54;
static UINTN waits[]={0,3,3,25,100,0,0};
static BOOLEAN withLed[]={FALSE,FALSE,TRUE,TRUE,TRUE,FALSE,TRUE};
static VOID trace54(CHAR16 *what,UINTN a,UINTN b,UINTN c) {
    EFI_FILE_PROTOCOL *f=NULL;
    CHAR16 w[154]; UINT8 bytes[154]; UINTN n=0;
    EFI_TIME t={0}; UINT64 pos=0;
    if(!logging54 || !SelfDir || seq54>=256) return;
    seq54++;
    refit_call2_wrapper(RT->GetTime,&t,NULL);
    SPrint(w,sizeof w,L"%04d-%02d-%02d %02d:%02d:%02d #%d %s %lx %lx %lx\r\n",
       t.Year,t.Month,t.Day,t.Hour,t.Minute,t.Second,seq54,what,a,b,c);
    while(n<sizeof(bytes)-1 && w[n]) {bytes[n]=(UINT8)w[n];n++;}
    if(EFI_ERROR(refit_call5_wrapper(SelfDir->Open,SelfDir,&f,L"patriot63.log",
      EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE|EFI_FILE_MODE_CREATE,0))) {logError54=TRUE;seq54=256;return;}
    if(!EFI_ERROR(refit_call2_wrapper(f->SetPosition,f,~(UINT64)0)) &&
       !EFI_ERROR(refit_call2_wrapper(f->GetPosition,f,&pos)) && pos<1048576)
       { UINTN wanted=n; if(EFI_ERROR(refit_call3_wrapper(f->Write,f,&n,bytes)) || n!=wanted) logError54=TRUE; }
    else {logError54=TRUE;seq54=256;}
    refit_call1_wrapper(f->Close,f);
}
// Linux xpad_start_input, XTYPE_XBOX360 vendor IN request for interface zero.
// ControlTransfer has no returned byte count. Log requested length only.
static VOID init54(PUsb *u) {
    UINT8 req[8]={0xc1,1,0,1,0,0,20,0}, reply[20]={0};
    UINT32 result=0xffffffff;
    EFI_STATUS status=EFI_UNSUPPORTED;
    if(u->control)
        status=uefi_call_wrapper(u->control,7,u,req,0,25,reply,sizeof reply,&result);
    initRc=status; initUsb=result;
    trace54((status==EFI_SUCCESS && !result) ?
       L"xpad OK EFI/USB/requested" : L"xpad FAIL EFI/USB/requested",
       status,result,sizeof reply);
}
static PUsb *match54(EFI_HANDLE h,UINTN *pid,UINT8 *count) {
    PUsb *u=NULL; UINT8 d[18]={0},i[9]={0};
    if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,h,&usb54,(VOID **)&u)) || !u ||
       EFI_ERROR(refit_call2_wrapper(u->device,u,d)) || d[8]!=0xc8 || d[9]!=0x2d) return NULL;
    if(d[10]==0x13 && d[11]==0x60 && !*pid) *pid=0x6013;
    if(d[10]!=0x0b || d[11]!=0x31) return NULL;
    *pid=0x310b;
    if(EFI_ERROR(refit_call2_wrapper(u->iface,u,i)) || i[2] || i[5]!=255 || i[6]!=0x5d || i[7]!=1) return NULL;
    *count=i[4];return u;
}
static VOID find54(VOID) {
    EFI_HANDLE *list=NULL; UINTN count=0,j,k,pid=0; UINT8 num=0;
    EFI_STATUS s=refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&usb54,NULL,&count,&list);
    delay54=4;
    if(!EFI_ERROR(s) && list) {
        for(j=0;j<count && !pad54;j++){
            PUsb *u=match54(list[j],&pid,&num);
            if(!u) continue;
            haveLed54=FALSE;
            for(k=0;k<num && k<32;k++){
                UINT8 e[7]={0};
                if(EFI_ERROR(refit_call3_wrapper(u->endpoint,u,k,e))) continue;
                if(e[2]==5 && (e[3]&3)==3 && e[4]>=3) haveLed54=TRUE;
                if(!pad54 && (e[2]&128) && (e[2]&15) && (e[3]&3)==3 && !e[5] && e[4]>=20 && e[4]<=64) {
                    pad54=list[j];ep54=e[2];cap54=e[4];last54=0;errors54=reads54=valid54=0;
                }
            }
        }
        refit_call1_wrapper(BS->FreePool,list);
    }
    if(pid!=seen54 || pad54) trace54(L"PID/endpoint/capacity",pid,pad54?ep54:0,pad54?cap54:0);
    if(pid!=0x6013)dock61=0;
    else if(dock61<3)dock61++;
    seen54=pid;
}
static BOOLEAN map54(UINT16 held,EFI_INPUT_KEY *out) {
    UINT16 press=held & ~last54;
    last54=held;
    if(press&0x4000) out->ScanCode=0x7efe;
    else if(press&0x8000) out->ScanCode=SCAN_ESC;
    else if(press&1) out->ScanCode=SCAN_UP;
    else if(press&2) out->ScanCode=SCAN_DOWN;
    else if(press&4) out->ScanCode=SCAN_LEFT;
    else if(press&8) out->ScanCode=SCAN_RIGHT;
    else if(press&0x1000) out->UnicodeChar=CHAR_CARRIAGE_RETURN;
    else if(press&0x2000) out->ScanCode=SCAN_ESC;
    else return FALSE;
    return TRUE;
}
// One producer (UEFI callback), one consumer (application TPL). No I/O in callback.
typedef struct { UINT8 data[64]; UINTN n; UINT32 result; } PadSample;
static PadSample queue54[64];
static UINT32 head54,tail54,lost54;
static UINTN generation54, owner54;
static BOOLEAN suppress54;
static EFI_STATUS __attribute__((ms_abi)) receive54(VOID *data,UINTN n,VOID *ctx,UINT32 result) {
    UINT32 i=__atomic_load_n(&head54,__ATOMIC_RELAXED),next=(i+1)&63;
    if((UINTN)ctx!=__atomic_load_n(&generation54,__ATOMIC_ACQUIRE)) return EFI_SUCCESS;
    if(next==__atomic_load_n(&tail54,__ATOMIC_ACQUIRE)){
        __atomic_add_fetch(&lost54,1,__ATOMIC_RELAXED);return EFI_SUCCESS;
    }
    if(!data || n>64) n=0;
    for(UINTN k=0;k<n;k++) queue54[i].data[k]=((UINT8*)data)[k];
    queue54[i].n=n;queue54[i].result=result;
    __atomic_store_n(&head54,next,__ATOMIC_RELEASE);
    return EFI_SUCCESS;
}
static PUsb *current54(VOID) {
    UINTN id=0;UINT8 num=0;
    return pad54?match54(pad54,&id,&num):NULL;
}
static BOOLEAN end54(VOID) {
    if(async54){
        PUsb *u=NULL;
        EFI_STATUS lookup=refit_call3_wrapper(BS->HandleProtocol,pad54,&usb54,(VOID**)&u);
        if(EFI_ERROR(lookup) && lookup!=EFI_UNSUPPORTED && lookup!=EFI_NOT_FOUND && lookup!=EFI_INVALID_PARAMETER){
            blocked54=TRUE;return FALSE;
        }
        if(!EFI_ERROR(lookup) && u && (UINTN)u==owner54){
            trace54(L"cancel begin",mode,ep54,0);
            EFI_STATUS s=uefi_call_wrapper(u->async,7,u,ep54,FALSE,0,0,NULL,NULL);
            trace54(L"async stop EFI/mode",s,mode,0);
            if(EFI_ERROR(s) && s!=EFI_NOT_FOUND){blocked54=TRUE;return FALSE;}
        }
        // Removed interfaces no longer have a USB I/O protocol. Reject stale generations.
        __atomic_add_fetch(&generation54,1,__ATOMIC_RELEASE);
    }
    if(started54) {
        trace54(L"mode/reads/valid",mode,reads54,valid54);
        trace54(L"timeouts/errors/changes",timeouts54,bad54,changes54);
        trace54(L"unknown/idle/dropped",unknown54,idle54,lost54);
    }
    blocked54=async54=started54=FALSE;pad54=NULL;delay54=0;last54=0;
    return TRUE;
}
static VOID clear54(VOID){
    reads54=valid54=bad54=timeouts54=packets54=changes54=unknown54=idle54=0;
    button54=raw54=len54=step54=lost54=0;
    axisX62=axisY62=0;armed62=FALSE;stick62=0;
    initRc=ledRc=readRc=EFI_NOT_STARTED;initUsb=ledUsb=readUsb=0;
}
static BOOLEAN select54(UINTN m,BOOLEAN automatic){
    if(m>6 || !end54())return FALSE;
    mode=m;auto54=automatic;seen54=0;clear54();
    trace54(L"mode/auto/wait-ms",mode,auto54,waits[mode]);
    return TRUE;
}
static VOID begin54(VOID){
    PUsb *u=current54();
    if(!u){pad54=NULL;delay54=0;return;}
    clear54();started54=TRUE;
    init54(u);
    if(withLed[mode]){
        UINT8 led[]={1,3,2};UINTN len=3;UINT32 r=0;
        u=current54();
        ledRc=EFI_UNSUPPORTED;
        if(u && haveLed54) ledRc=refit_call6_wrapper(u->sync,u,5,led,&len,25,&r);
        ledUsb=r;trace54(L"LED EFI/USB/length",ledRc,r,len);
    }
    if(mode>=5){
        u=current54();
        head54=tail54=0;
        UINTN gen=__atomic_add_fetch(&generation54,1,__ATOMIC_RELEASE);
        readRc=EFI_UNSUPPORTED;
        if(u && u->async) readRc=uefi_call_wrapper(u->async,7,u,ep54,TRUE,4,cap54,receive54,(VOID*)gen);
        async54=(readRc==EFI_SUCCESS);owner54=(UINTN)u;
        if(!async54)bad54++;
        trace54(L"async start EFI/ep/interval",readRc,ep54,4);
    }
}
static BOOLEAN sample54(UINT8 *d,UINTN n,UINT32 r,EFI_STATUS s,EFI_INPUT_KEY *out){
    reads54++;readRc=s;readUsb=r;len54=n;
    if(s==EFI_TIMEOUT||r==0x40||r==0x10){timeouts54++;return FALSE;}
    if(EFI_ERROR(s)||r){if(!bad54++)trace54(L"read error",s,r,n);return FALSE;}
    packets54++;raw54=0;
    for(UINTN j=0;j<n && j<4;j++)raw54=(raw54<<8)|d[j];
    if(n<20||n>cap54||d[0]!=0||d[1]!=20){
        if(unknown54++<3)trace54(L"unknown length/first4",n,raw54,0);
        return FALSE;
    }
    if(!valid54++)trace54(L"XInput length/endpoint/mode",n,ep54,mode);
    UINT16 held=d[2]|((UINT16)d[3]<<8);
    held|=leftStick62(d,held);
    if(last54!=held){changes54++;trace54(L"buttons old/new/mode",last54,held,mode);}
    EFI_INPUT_KEY k={0,0};
    if(suppress54){last54=held;if(!held)suppress54=FALSE;return FALSE;}
    if(!map54(held,&k))return FALSE;
    button54=held;
    if(auto54){auto54=FALSE;trace54(L"AUTO match mode",mode,held,0);}
    *out=k;return TRUE;
}
static BOOLEAN poll54(EFI_INPUT_KEY *out){
    if(!mode||blocked54)return FALSE;
    if(++heartbeat61>=400){heartbeat61=0;trace54(L"heartbeat PID/async/valid",seen54,async54,valid54);}
    if(!pad54){
        if(delay54){delay54--;return FALSE;}
        find54();
        if(pad54)begin54();
        return FALSE;
    }
    PUsb *u=current54();
    if(!u || (async54 && (UINTN)u!=owner54)){trace54(L"disconnect",mode,0,0);end54();delay54=3;seen54=dock61=0;return FALSE;}
    BOOLEAN found=FALSE;
    if(mode<5){
        UINT8 d[64]={0};UINTN n=cap54;UINT32 r=0;
        EFI_STATUS s=refit_call6_wrapper(u->sync,u,ep54,d,&n,waits[mode],&r);
        found=sample54(d,n,r,s,out);
    }else if(async54){
        UINT32 i=__atomic_load_n(&tail54,__ATOMIC_RELAXED);
        UINT32 head=__atomic_load_n(&head54,__ATOMIC_ACQUIRE);
        if(i==head)idle54++;
        while(i!=head && !found){
            PadSample *q=&queue54[i];
            found=sample54(q->data,q->n,q->result,0,out);
            i=(i+1)&63;__atomic_store_n(&tail54,i,__ATOMIC_RELEASE);
        }
    }
    if(++step54==1||step54==40||step54==100)trace54(L"read EFI/USB/len",readRc,readUsb,len54);
    // AUTO is confined to the diagnostic panel. Stop on mapped input, not idle reports.
    if(auto54 && step54>=(mode==4?40:mode==3?80:120)){
        if(++autoCount>=6){select54(0,FALSE);trace54(L"AUTO finished no key",0,0,0);}
        else select54(mode%6+1,TRUE);
    }
    return found;
}
