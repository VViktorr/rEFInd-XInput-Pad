// SPDX-License-Identifier: GPL-3.0-or-later
// Manual, bounded visual test. No hot-unplug/reconnect, no NVRAM, no reset.
// All display calls are made after stopping gamepad I/O and leaving the panel.
static BOOLEAN survey62;
static UINTN job63;
static BOOLEAN aborted63;
static VOID flush62(VOID){save57();used57=0;}
static VOID record62(BOOLEAN both){
    used57=0;
    append57(both?L"User saw bars on BOTH screens.":L"User did NOT see bars on both screens.");
    flush62();survey62=FALSE;
}
static BOOLEAN bars62(GOP55 *g){
    if(!valid55(g))return FALSE;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL palette[6]={{0,0,240,0},{0,195,255,0},{0,214,44,0},
        {221,197,0,0},{255,42,10,0},{255,255,255,0}};
    UINTN w=g->Mode->Info->HorizontalResolution,h=g->Mode->Info->VerticalResolution;
    if(w<640||h<400)return FALSE;
    for(UINTN i=0;i<6;i++){
        EFI_STATUS rc=refit_call10_wrapper(g->Blt,g,&palette[i],EfiBltVideoFill,0,0,w*i/6,0,w*(i+1)/6-w*i/6,h,0);
        if(EFI_ERROR(rc)){REPORT59(L"Bar error %016lx",rc);return FALSE;}
    }
    REPORT59(L"Bars sent %dx%d (BLT is not proof of two physical signals)",w,h);
    return TRUE;
}
#include "pattern63.h"
// An independent pair may already exist on firmware with two active GOPs.
// Use a scaled pattern on each device without changing either mode.
static BOOLEAN separate62(GOP55 *source){
    EFI_GUID pci=EFI_PCI_IO_PROTOCOL_GUID,dp=EFI_DEVICE_PATH_PROTOCOL_GUID;
    EFI_GUID gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID,ed=EFI_EDID_ACTIVE_PROTOCOL_GUID;
    EFI_HANDLE *hs=NULL,parent=NULL;UINTN n=0,mask=0;GOP55 *p=NULL,*t=NULL;
    if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&gg,NULL,&n,&hs)))return FALSE;
    for(UINTN i=0;i<n;i++){
        EFI_DEVICE_PATH *path=NULL;EFI_HANDLE h=NULL;GOP55 *g=NULL;EFI_EDID_ACTIVE_PROTOCOL *e=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&dp,(VOID**)&path))||!path||
           EFI_ERROR(refit_call3_wrapper(BS->LocateDevicePath,&pci,&path,&h))||!h||
           EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&ed,(VOID**)&e))||!e||
           EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&gg,(VOID**)&g))||!valid55(g))continue;
        UINTN which=identify58((UINT8*)path,e->Edid,e->SizeOfEdid);
        if(!which)continue;
        if((mask&which)||(parent&&parent!=h)){mask=0;break;}
        parent=h;mask|=which;if(which==1)p=g;else t=g;
    }
    if(hs)FreePool(hs);
    if(mask!=3||!distinct55(p,t)||(source!=p&&source!=t))return FALSE;
    EFI_PCI_IO_PROTOCOL *io=NULL;UINT32 pciId=0;
    if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,parent,&pci,(VOID**)&io))||!io||!io->Pci.Read||
       EFI_ERROR(refit_call5_wrapper(io->Pci.Read,io,EfiPciIoWidthUint32,0,1,&pciId))||pciId!=0x75501002U)return FALSE;
    GOP55 *other=p==source?t:p;
    UINTN w=other->Mode->Info->HorizontalResolution,h=other->Mode->Info->VerticalResolution;
    if(w>4096||h>2160)return FALSE;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *backup=AllocatePool(w*h*sizeof(*backup));
    if(!backup)return FALSE;
    EFI_STATUS rc=refit_call10_wrapper(other->Blt,other,backup,EfiBltVideoToBltBuffer,0,0,0,0,w,h,0);
    if(EFI_ERROR(rc)){FreePool(backup);return FALSE;}
    append57(L"Two active LG GOPs. Visual copy on both native modes.");
    BOOLEAN sent=bars62(p)&&bars62(t);
    if(sent)sent=hold63(p,t,4);
    rc=refit_call10_wrapper(other->Blt,other,backup,EfiBltBufferToVideo,0,0,0,0,w,h,0);
    FreePool(backup);
    REPORT59(L"Restore second screen %016lx",rc);
    result62=EFI_ERROR(rc)?L"Blad odtworzenia drugiego ekranu.":aborted63?L"Przerwano test klonu.":sent?L"Dwa GOP. Czy pasy byly na obu?":L"Blad rysowania na dwoch GOP.";
    return TRUE;
}
static GOP55 *restore62(EFI_HANDLE ctrl,EFI_DRIVER_BINDING_PROTOCOL *db,UINTN dest,UINTN w,UINTN h){
    // Rebuild using the original single output and exact resolution first.
    UINT32 req[4];UINTN mask=dest==1?1:2;
    EFI_DEVICE_PATH *p=request59(req,mask==1?8:11);
    EFI_STATUS rc=refit_call3_wrapper(db->Supported,db,ctrl,p);
    if(rc==EFI_SUCCESS)rc=refit_call3_wrapper(db->Start,db,ctrl,p);
    REPORT59(L"Restore start mask=%d status=%016lx",mask,rc);
    GOP55 *g=fresh59(ctrl,mask,L"Restore after Start");
    if(g){
        rc=modes59(g,w,h,TRUE);
        REPORT59(L"Restore %dx%d status=%016lx",w,h,rc);
        g=fresh59(ctrl,mask,L"Restore after SetMode");
        if(valid55(g)&&g->Mode->Info->HorizontalResolution==w&&g->Mode->Info->VerticalResolution==h){
            now60=dest;return g;
        }
    }
    BOOLEAN touched=FALSE;
    UINTN fallback=dest==1?2:1;
    g=activate60(ctrl,db,fallback,&touched);
    if(valid55(g)){result62=L"Powrot awaryjny na drugi ekran.";now60=fallback;return g;}
    for(UINTN i=1;i<=3;i++){
        g=fresh59(ctrl,i,L"Recovery current handle");
        if(valid55(g)){now60=i==3?0:identify60(g,i);result62=L"Przywrocono dostepny tryb GOP.";return g;}
    }
    return NULL;
}
static GOP55 *cloneTest62(BOOLEAN *touched){
    EFI_HANDLE ctrl=NULL;
    UINTN active=0,mask=0;
    UINT32 req[4]={0};
    *touched=FALSE;survey62=FALSE;
    used57=0;saved57=FALSE;partial57=FALSE;
    append57(L"=== Patriot 6.3 joint GOP test ===");
    if(separate62(*Primary55())){flush62();return NULL;}
    EFI_DRIVER_BINDING_PROTOCOL *db=binding58(&ctrl,&active,&mask);
    if(!db||mask!=3||!active||!valid55(*Primary55())){
        result62=L"Test pominiety. Sprawdz oba LG, wejscie Denona i F10.";
        append57(L"Skipped: require two unique LG paths and this AMD driver.");flush62();return NULL;
    }
    UINTN pairs=audit62(ctrl,mask,req);
    if(pairs>1){
        result62=L"Niejednoznaczne pary. Zapisano raport bez zmiany obrazu.";
        append57(L"Multiple advertised joint paths. Refusing to choose.");flush62();return NULL;
    }

    EFI_DEVICE_PATH *p=(EFI_DEVICE_PATH*)req;
    EFI_STATUS rc=EFI_UNSUPPORTED;
    BOOLEAN supported=FALSE;
    UINTN attempts=0;
    if(pairs==1){
        append57(L"Using the single firmware-advertised joint path.");
        rc=refit_call3_wrapper(db->Supported,db,ctrl,p);
        attempts=1;
        REPORT59(L"Supported advertised joint path status=%016lx",rc);
        supported=rc==EFI_SUCCESS;
    }else{
        append57(L"No advertised pair. Probe both DP/HDMI ADR orders with Supported().");
        UINT32 candidate[4]={0};
        for(UINTN order=0;order<2;order++){
            request59(candidate,order==0?10:12);
            attempts++;
            REPORT59(L"Probe joint order=%d first=%08x second=%08x",order,
                     candidate[1],candidate[2]);
            rc=refit_call3_wrapper(db->Supported,db,ctrl,(EFI_DEVICE_PATH*)candidate);
            REPORT59(L"Supported synthetic order=%d status=%016lx",order,rc);
            if(rc==EFI_SUCCESS){
                for(UINTN j=0;j<4;j++)req[j]=candidate[j];
                p=(EFI_DEVICE_PATH*)req;
                supported=TRUE;
                break;
            }
            // A rejected ordering may be represented by either status.
            // Other errors are not evidence that trying another path is safe.
            if(rc!=EFI_UNSUPPORTED&&rc!=EFI_INVALID_PARAMETER)break;
        }
    }
    if(!supported){
        if(pairs==0&&attempts==2&&(rc==EFI_UNSUPPORTED||rc==EFI_INVALID_PARAMETER))
            result62=L"AMD odrzucil oba porzadki DP + HDMI. Ekran bez zmian.";
        else
            result62=L"AMD odrzucil wspolna sciezke. Ekran bez zmian.";
        REPORT59(L"No joint path accepted. Supported attempts=%d last=%016lx",attempts,rc);
        flush62();return NULL;
    }
    REPORT59(L"Accepted joint ADR first=%08x second=%08x",req[1],req[2]);

    GOP55 *old=*Primary55();
    UINTN previous=identify60(old,active),w=old->Mode->Info->HorizontalResolution,h=old->Mode->Info->VerticalResolution;
    append57(L"Before Start");flush62();
    *touched=TRUE;
    rc=refit_call3_wrapper(db->Start,db,ctrl,p);
    REPORT59(L"Joint GOP Start status=%016lx previous=%d %dx%d",rc,previous,w,h);
    BOOLEAN sent=FALSE;UINTN target=0;
    if(rc==EFI_SUCCESS){
        GOP55 *g=fresh59(ctrl,3,L"Look for combined GOP");
        if(g)target=3;
        else {
            GOP55 *a=fresh59(ctrl,1,L"Default DP"),*b=fresh59(ctrl,2,L"Default HDMI");
            if(a&&b&&separate62(a)){
                target=4;sent=survey62;
            }
        }
        if(g&&target){
            rc=modes59(g,1920,1080,TRUE);
            REPORT59(L"Full HD SetMode status=%016lx mask=%d",rc,target);
            g=fresh59(ctrl,target,L"After full HD");
            if(rc==EFI_SUCCESS&&valid55(g)&&g->Mode->Info->HorizontalResolution==1920&&g->Mode->Info->VerticalResolution==1080)
                sent=bars62(g);
        }
    }
    if(sent&&target!=4)sent=hold63(fresh59(ctrl,3,L"Combined overlay"),NULL,4);
    if(target!=4)result62=sent?L"GOP laczony. Sprawdz oba ekrany.":
        L"Brak zgodnego trybu albo odmowa AMD. Sprawdz raport.";
    REPORT59(L"Pattern=%d target=%d. Restoring previous display.",sent,target);flush62();
    if(aborted63)result62=L"Przerwano test klonu.";
    GOP55 *back=restore62(ctrl,db,previous,w,h);
    REPORT59(L"End test. Recovered graphics=%d",valid55(back));flush62();
    return back;
}

#include "single63.h"
