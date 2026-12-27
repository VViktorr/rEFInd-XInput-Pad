// SPDX-License-Identifier: GPL-3.0-or-later
// Manual tests for the two verified LG paths on this RX 9070 XT.
// Seed values for tests. Every hardware operation binds to freshly observed EDIDs.
static UINT32 DP58=0x80010300U,TV58=0x80010303U;
static CHAR16 *result62;
static BOOLEAN reopen62;
static UINT32 adrSingle62(UINT8 *p){
    if(!p||p[0]!=2||p[1]!=3||le57(p+2)!=8||p[8]!=127||p[9]!=255||le57(p+10)!=4)return 0;
    UINT32 a=(UINT32)le57(p+4)|((UINT32)le57(p+6)<<16);
    return (a&0xfffffffcU)==0x80010300U?a:0;
}

static CHAR16 message58[96];
static EFI_DEVICE_PATH *request59(UINT32 *v,UINTN key){
    BOOLEAN pair=key==10||key==12;
    v[0]=pair?0x000c0302:0x00080302;
    v[1]=pair?(key==10?DP58:TV58):(key==8?DP58:TV58);
    v[2]=pair?(key==10?TV58:DP58):0x0004ff7f;
    v[3]=0x0004ff7f;
    return (EFI_DEVICE_PATH*)v;
}
static UINTN identify58(UINT8 *node,UINT8 *d,UINTN size){
    if(!node||node[0]!=2||node[1]!=3||le57(node+2)!=8||node[8]!=127||node[9]!=255||le57(node+10)!=4)return 0;
    if(!d||size<128||d[8]!=0x1e||d[9]!=0x6d||!edid57(d,size,0,1))return 0;
    if(!adrSingle62(node))return 0;
    if(le57(d+10)==0x7715)return 1;
    if(le57(d+10)==0xc0a0)return 2;
    return 0;
}
static EFI_HANDLE known60;
static EFI_DRIVER_BINDING_PROTOCOL *binding58(EFI_HANDLE *controller,UINTN *active,UINTN *available){
    EFI_GUID pci=EFI_PCI_IO_PROTOCOL_GUID,bind=EFI_DRIVER_BINDING_PROTOCOL_GUID;
    EFI_GUID ed=EFI_EDID_DISCOVERED_PROTOCOL_GUID,dp=EFI_DEVICE_PATH_PROTOCOL_GUID;
    EFI_GUID gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_HANDLE *hs=NULL,parent=NULL;UINTN n=0,mask=0,primaryMask=0;
    if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&ed,NULL,&n,&hs)))return NULL;
    UINT32 dpId=0,tvId=0;
    for(UINTN i=0;i<n;i++){
        EFI_DEVICE_PATH *path=NULL;EFI_HANDLE h=NULL;EFI_EDID_DISCOVERED_PROTOCOL *e=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&dp,(VOID**)&path))||!path||
           EFI_ERROR(refit_call3_wrapper(BS->LocateDevicePath,&pci,&path,&h))||!h||
           EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&ed,(VOID**)&e))||!e)continue;
        UINTN which=identify58((UINT8*)path,e->Edid,e->SizeOfEdid);
        if(!which)continue;
        {
            GOP55 *g=NULL;
            if(!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&gg,(VOID**)&g))&&g&&g==*Primary55())primaryMask|=which;
        }
        if((parent&&parent!=h)||(mask&which)){mask=0;break;}
        if(which==1)dpId=adrSingle62((UINT8*)path);else tvId=adrSingle62((UINT8*)path);
        parent=h;mask|=which;
    }
    FreePool(hs);
    trace54(L"probe paths mask/GOP",mask,count55,primaryMask);
    if(!mask||dpId==tvId||primaryMask==3||count55!=1)return NULL;
    if(!primaryMask&&!(parent==known60&&mask==1))return NULL;
    *active=primaryMask;*available=mask;
    EFI_PCI_IO_PROTOCOL *io=NULL;UINT32 hdr[3]={0};
    if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,parent,&pci,(VOID**)&io))||!io||!io->Pci.Read||
       EFI_ERROR(refit_call5_wrapper(io->Pci.Read,io,EfiPciIoWidthUint32,0,3,hdr))||hdr[0]!=0x75501002U||(hdr[2]>>24)!=3)return NULL;
    EFI_OPEN_PROTOCOL_INFORMATION_ENTRY *info=NULL;UINTN entries=0;
    if(EFI_ERROR(refit_call4_wrapper(BS->OpenProtocolInformation,parent,&pci,&info,&entries)))return NULL;
    EFI_DRIVER_BINDING_PROTOCOL *db=NULL;
    for(UINTN i=0;i<entries;i++){
        EFI_DRIVER_BINDING_PROTOCOL *q=NULL;
        if((info[i].Attributes&EFI_OPEN_PROTOCOL_BY_DRIVER)&&!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,info[i].AgentHandle,&bind,(VOID**)&q))&&q&&q->Version==0x3090b&&q->Start&&q->Supported){
            if(db&&db!=q){db=NULL;break;}
            db=q;
        }
    }
    if(info)FreePool(info);
    if(db){
        known60=parent;DP58=dpId;TV58=tvId;
        trace54(L"LG DP/TV ADR / active",DP58,TV58,primaryMask);
    }
    *controller=parent;return db;
}
// Re-resolve the current GOP at every boundary. No old console pointers after Start.
#define REPORT59(...) do {CHAR16 tmp[160]={0}; SPrint(tmp,sizeof tmp,__VA_ARGS__);append57(tmp);}while(0)
static UINTN adr59(UINT8 *p){
    if(!p||p[0]!=2||p[1]!=3)return 0;
    UINTN n=le57(p+2);
    if((n!=8&&n!=12)||p[n]!=127||p[n+1]!=255||le57(p+n+2)!=4)return 0;
    UINTN mask=0;
    for(UINTN i=4;i<n;i+=4){
        UINTN a=le57(p+i)+(le57(p+i+2)<<16);
        if(!a)return 0;
        if(a==TV58)mask|=2;else if(a==DP58)mask|=1;else return 0;
    }
    return n==12&&mask!=3?0:mask;
}
static GOP55 *fresh59(EFI_HANDLE ctrl,UINTN wanted,CHAR16 *stage){
    EFI_GUID gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID,dp=EFI_DEVICE_PATH_PROTOCOL_GUID;
    EFI_GUID pci=EFI_PCI_IO_PROTOCOL_GUID,ed=EFI_EDID_ACTIVE_PROTOCOL_GUID;
    EFI_HANDLE *hs=NULL;UINTN n=0,hits=0;GOP55 *chosen=NULL;
    append57(stage);
    EFI_STATUS rc=refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&gg,NULL,&n,&hs);
    trace54(L"Locate GOP status/count/wanted",rc,n,wanted);
    if(EFI_ERROR(rc))return NULL;
    for(UINTN i=0;i<n;i++){
        EFI_DEVICE_PATH *path=NULL; EFI_HANDLE parent=NULL; GOP55 *g=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&dp,(VOID**)&path))||!path||
           EFI_ERROR(refit_call3_wrapper(BS->LocateDevicePath,&pci,&path,&parent))||parent!=ctrl)continue;
        UINTN mask=adr59((UINT8*)path);
        REPORT59(L"GOP %d mask=%d (1=DP 2=TV 3=both)",i+1,mask);
        if(mask)path57((UINT8*)path,16,0,FALSE);
        EFI_EDID_ACTIVE_PROTOCOL *e=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&ed,(VOID**)&e))||!e||!edid57(e->Edid,e->SizeOfEdid,i+1,0))
            append57(L"Active EDID missing or invalid");
        else if(wanted==1||wanted==2){
            UINTN match=identify58((UINT8*)path,e->Edid,e->SizeOfEdid);
            REPORT59(L"Active EDID identity=%d requested=%d ADR mask=%d",match,wanted,mask);
        }
        if(!mask||(wanted&&mask!=wanted))continue;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&gg,(VOID**)&g))||!g||!g->Mode)continue;
        hits++;chosen=g;
    }
    if(hs)FreePool(hs);
    trace54(L"GOP matching handles",hits,wanted,0);
    return hits==1?chosen:NULL;
}
static EFI_STATUS modes59(GOP55 *g,UINTN w,UINTN h,BOOLEAN apply){
    if(!g||!g->Mode||!g->QueryMode||!g->SetMode)return EFI_NOT_FOUND;
    UINT32 match=~0U,total=g->Mode->MaxMode;
    if(!total||total>512)return EFI_UNSUPPORTED;
    for(UINT32 i=0;i<total;i++){
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *m=NULL;UINTN sz=0;
        EFI_STATUS rc=refit_call4_wrapper(g->QueryMode,g,i,&sz,&m);
        if(EFI_ERROR(rc)||!m){REPORT59(L"QueryMode %d error %016lx",i,rc);continue;}
        if(sz>=sizeof(*m)){
            REPORT59(L"QueryMode %d %dx%d stride=%d",i,m->HorizontalResolution,m->VerticalResolution,m->PixelsPerScanLine);
            if(match==~0U&&m->HorizontalResolution==w&&m->VerticalResolution==h)match=i;
        }
        FreePool(m);
    }
    trace54(L"Requested width/height/index",w,h,match);
    if(!apply)return EFI_SUCCESS;
    if(match==~0U)return EFI_UNSUPPORTED;
    append57(L"Before SetMode");save57();used57=0;
    // AMD: Start selects the output set but does not commit display timing.
    return refit_call2_wrapper(g->SetMode,g,match);
}
// Patriot 6: only dispatch from application level after menu cleanup.
// ID 0 = firmware, 1 = DP, 2 = HDMI FHD, 3 = HDMI UHD.
static UINT8 boot60,now60,pending60;
static BOOLEAN lift60,latched60,uhd60;
static CHAR16 *names60[]={L"UEFI",L"Monitor DP",L"TV Full HD",L"TV 4K"};
static UINTN tv60(VOID){return uhd60?3:2;}
static UINTN action60(BOOLEAN keyboard,UINTN scan,BOOLEAN ready,BOOLEAN docked){
    BOOLEAN back=docked&&latched60;
    BOOLEAN wake=ready&&!latched60;
    if(back||wake)trace54(L"pad state active/docked/auto",ready,docked,lift60);
    if(docked)latched60=FALSE;
    if(ready)latched60=TRUE;
    if(keyboard&&scan==SCAN_F8)return 1;
    if(keyboard&&scan==SCAN_F11)return tv60();
    if(!keyboard&&scan==0x7efe)return now60>=2?1:tv60();
    if(!lift60)return 0;
    if(keyboard&&now60>=2&&scan!=SCAN_F9)return 1;
    if(back&&now60>=2)return 1;
    if(!keyboard&&wake&&now60<2)return tv60();
    return 0;
}
// Read only the published EDID. Two absent observations are required.
static BOOLEAN lostTV60(VOID){
    static UINTN ticks,miss;
    if(now60<2){ticks=miss=0;return FALSE;}
    if(++ticks<40)return FALSE;
    ticks=0;
    EFI_GUID ed=EFI_EDID_DISCOVERED_PROTOCOL_GUID;
    EFI_HANDLE *list=NULL;UINTN n=0;
    if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&ed,NULL,&n,&list)))return FALSE;
    BOOLEAN dp=FALSE,tv=FALSE;
    for(UINTN i=0;i<n;i++){
        EFI_EDID_DISCOVERED_PROTOCOL *e=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&ed,(VOID**)&e))||!e||!e->Edid||e->SizeOfEdid<128)continue;
        if(e->Edid[8]!=0x1e||e->Edid[9]!=0x6d)continue;
        if(le57(e->Edid+10)==0xc0a0)tv=TRUE;
        if(le57(e->Edid+10)==0x7715)dp=TRUE;
    }
    if(list)FreePool(list);
    if(tv||!dp)miss=0;
    else if(++miss==2)return TRUE;
    return FALSE;
}
#include "topology62.h"
#include "protocol63.h"
static CHAR16 *report60(VOID){
    EFI_HANDLE ctrl=NULL;UINTN active=0,mask=0;
    scan55();inventory57();
    used57=0;saved57=FALSE;append57(L"F10 current output");
    EFI_DRIVER_BINDING_PROTOCOL *db=binding58(&ctrl,&active,&mask);
    if(!db){
        append57(L"Unknown path or multiple GOP. No routing.");save57();
        return saved57?L"Brak jednoznacznej sciezki AMD. Zapisano raport.":L"Brak zgodnej sciezki i zapisu. Sprawdz log.";
    }
    audit62(ctrl,mask,NULL);
    inspect63(ctrl,db);
    GOP55 *g=fresh59(ctrl,active,L"Current");
    EFI_STATUS rc=modes59(g,1920,1080,FALSE);
    save57();
    if(partial57)return L"Raport niepelny. Sprawdz gop63.log.";
    SPrint(message58,sizeof message58,L"DP %s TV %s  Tryby %s  Raport %s",mask&1?L"TAK":L"NIE",mask&2?L"TAK":L"NIE",rc?L"blad":L"OK",saved57?L"OK":L"brak");
    return message58;
}
static GOP55 *activate60(EFI_HANDLE ctrl,EFI_DRIVER_BINDING_PROTOCOL *db,UINTN dest,BOOLEAN *touched){
    UINT32 req[4];UINTN mask=dest==1?1:2;
    EFI_DEVICE_PATH *p=request59(req,dest==1?8:11);
    if(!req[1])return NULL;
    REPORT59(L"Explicit output ADR=%08x profile=%d",req[1],dest);
    EFI_STATUS rc=refit_call3_wrapper(db->Supported,db,ctrl,p);
    REPORT59(L"Supported rc=%016lx",rc);
    trace54(L"Supported dest/status/ADR",dest,rc,req[1]);
    if(rc!=EFI_SUCCESS)return NULL;
    *touched=TRUE;
    rc=refit_call3_wrapper(db->Start,db,ctrl,p);
    trace54(L"Start dest/status",dest,rc,0);
    REPORT59(L"Start dest=%d status=%016lx",dest,rc);
    if(rc!=EFI_SUCCESS)return NULL;
    GOP55 *g=fresh59(ctrl,mask,L"After Start");
    UINTN w=dest==1?2560:dest==3?3840:1920,h=dest==3?2160:1080;
    rc=modes59(g,w,h,TRUE);
    trace54(L"Mode stage status",rc,w,h);
    REPORT59(L"Mode stage %dx%d %016lx",w,h,rc);
    if(rc!=EFI_SUCCESS)return NULL;
    refit_call1_wrapper(BS->Stall,150000);
    g=fresh59(ctrl,mask,L"After SetMode");
    if(!valid55(g)||g->Mode->Info->HorizontalResolution!=w||g->Mode->Info->VerticalResolution!=h)return NULL;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL black={0};
    rc=refit_call10_wrapper(g->Blt,g,&black,EfiBltVideoFill,0,0,0,0,w,h,0);
    trace54(L"BLT clear",rc,w,h);
    return EFI_ERROR(rc)?NULL:g;
}
static UINTN identify60(GOP55 *g,UINTN active){
    return active==1?1:active==2?(valid55(g)&&g->Mode->Info->HorizontalResolution==3840?3:2):0;
}
static GOP55 *route60(UINTN dest,BOOLEAN *touched){
    EFI_HANDLE ctrl=NULL;UINTN active=0,mask=0;
    used57=0;partial57=FALSE;
    REPORT59(L"=== Patriot 6.3 request %d ===",dest);
    EFI_DRIVER_BINDING_PROTOCOL *db=binding58(&ctrl,&active,&mask);
    if(!db){trace54(L"No matching GPU",dest,0,0);return NULL;}
    now60=identify60(*Primary55(),active);
    if(!dest){save57();used57=0;return NULL;}
    if(dest>=2&&!(mask&2))dest=1;
    if(!(mask&(dest==1?1:2)))return NULL;
    GOP55 *g=activate60(ctrl,db,dest,touched);
    if(!g&&dest==3){
        dest=2;g=activate60(ctrl,db,dest,touched);
    }
    if(!g&&*touched){
        UINTN fallback=mask&1?1:2;
        if(fallback!=dest){dest=fallback;g=activate60(ctrl,db,dest,touched);}
    }
    if(!g&&*touched){
        g=fresh59(ctrl,1,L"Recovery DP");dest=1;
        if(!valid55(g)){g=fresh59(ctrl,2,L"Recovery HDMI");dest=identify60(g,2);}
    }
    if(valid55(g))now60=dest;
    trace54(L"Live result screen/valid/touched",now60,valid55(g),*touched);
    save57();used57=0;
    return valid55(g)?g:NULL;
}
#include "clone62.h"
#undef REPORT59
