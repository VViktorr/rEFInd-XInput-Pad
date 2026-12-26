// SPDX-License-Identifier: GPL-3.0-or-later
// A test is a temporary routing operation. Save only scalar mode values,
// never a GOP pointer across Start/SetMode. Do not silently downgrade 4K.
static UINTN complete63,failed63,ask63;
static UINTN nextQuestion63(VOID){
    for(UINTN i=1;i<=3;i++)if(ask63&(1U<<i))return i;
    return 0;
}
static VOID answer63(BOOLEAN visible){
    UINTN id=nextQuestion63();
    if(!id)return;
    used57=0;
    REPORT59(L"User observation: job=%d profile=%d %s visible=%d",job63,id,names60[id],visible);
    flush62();ask63&=~(1U<<id);
}
static GOP55 *runTests63(BOOLEAN *touched){
    *touched=FALSE;aborted63=survey62=FALSE;
    ask63=complete63=failed63=0;result62=NULL;
    if(job63==5)return cloneTest62(touched);
    used57=0;saved57=FALSE;partial57=FALSE;
    REPORT59(L"=== Patriot 6.3 output test job=%d duration=15s per route ===",job63);
    EFI_HANDLE ctrl=NULL;UINTN active=0,mask=0;
    EFI_DRIVER_BINDING_PROTOCOL *db=binding58(&ctrl,&active,&mask);
    if(!job63||job63>4||!db||!active||!valid55(*Primary55())||
       (job63==4?mask!=3:!(mask&(job63==1?1:2)))){
        result62=L"Brak zgodnej sciezki. Sprawdz DP, Denon i raport F10.";
        REPORT59(L"Skip mask=%d active=%d",mask,active);flush62();return NULL;
    }
    GOP55 *old=*Primary55();
    UINTN prev=identify60(old,active),w=old->Mode->Info->HorizontalResolution,h=old->Mode->Info->VerticalResolution;
    UINTN plan[]={job63==2?3:job63==3?2:1,3},n=job63==4?2:1;
    REPORT59(L"Original profile=%d mode=%dx%d available=%d",prev,w,h,mask);
    for(UINTN i=0;i<n;i++){
        UINTN dest=plan[i];BOOLEAN changed=FALSE;
        REPORT59(L"Stage %d/%d %s ADR=%08x",i+1,n,names60[dest],dest==1?DP58:TV58);
        flush62();
        GOP55 *g=activate60(ctrl,db,dest,&changed);
        if(changed)*touched=TRUE;
        BOOLEAN sent=valid55(g)&&bars62(g)&&hold63(g,NULL,dest);
        REPORT59(L"End stage profile=%d complete=%d aborted=%d",dest,sent,aborted63);
        if(aborted63)break;
        if(sent)complete63|=1U<<dest;
        else {
            failed63|=1U<<dest;
            // Do not continue from an unverified GOP.
            if(changed&&!valid55(g))break;
        }
    }
    if(!aborted63)ask63=complete63;
    result62=aborted63?L"Przerwano. Pozostale proby anulowane.":failed63?L"Blad testu. Sprawdz gop63.log.":L"Test zakonczony. Potwierdz obraz wzrokowo.";
    flush62();
    if(!*touched)return NULL;
    GOP55 *g=restore62(ctrl,db,prev,w,h);
    REPORT59(L"Restored profile=%d GOP=%d completeMask=%d failedMask=%d",now60,valid55(g),complete63,failed63);
    flush62();return g;
}
