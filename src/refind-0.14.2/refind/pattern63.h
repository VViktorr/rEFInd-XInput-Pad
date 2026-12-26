// SPDX-License-Identifier: GPL-3.0-or-later
// Self-contained overlay. During a mode change the prior libeg console
// may no longer be valid. Draw solely through the freshly acquired GOP.
static const CHAR8 chars63[]="0123456789ACDEHIMNOPSTVX+ ";
static const UINT8 glyphs63[][7]={
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{14,17,17,31,17,17,17},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,10,4},{17,17,10,4,10,17,17},
 {0,4,4,31,4,4,0},{0,0,0,0,0,0,0}};
static VOID decimal63(CHAR8 *s,UINTN value,UINTN len){
    while(len){s[--len]='0'+value%10;value/=10;}
}
typedef struct {GOP55 *g;UINTN w,h,z;EFI_GRAPHICS_OUTPUT_BLT_PIXEL *buf;CHAR8 text[48];} Strip63;
static BOOLEAN strip63(Strip63 *r,GOP55 *g,UINTN dest){
    if(!valid55(g))return FALSE;
    r->g=g;r->w=g->Mode->Info->HorizontalResolution;r->h=g->Mode->Info->VerticalResolution;
    if(r->w<640||r->h<400)return FALSE;
    r->z=r->w/252;if(r->z>r->h/95)r->z=r->h/95;
    r->buf=AllocatePool(r->w*14*r->z*sizeof(*r->buf));
    if(!r->buf)return FALSE;
    const CHAR8 *name=dest==1?(const CHAR8*)"MONITOR DP":dest==4?(const CHAR8*)"DP + HDMI ":(const CHAR8*)"TV    HDMI";
    const CHAR8 *suffix=(const CHAR8*)"   0000X0000    00 S    ESC";
    for(UINTN i=0;i<10;i++)r->text[i]=name[i];
    for(UINTN i=0;suffix[i];i++)r->text[10+i]=suffix[i];
    decimal63(r->text+13,r->w,4);decimal63(r->text+18,r->h,4);
    if(r->text[18]=='0')r->text[18]=' ';
    return TRUE;
}
static BOOLEAN countdown63(Strip63 *r,UINTN sec){
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL ink={255,255,255,0},navy={39,20,10,0},bright={193,237,53,0};
    decimal63(r->text+26,sec,2);
    UINTN z=r->z,w=r->w,sz=z*14;
    for(UINTN j=0;j<w*sz;j++)r->buf[j]=navy;
    for(UINTN j=0;j<37;j++){
        UINTN k=0;
        while(chars63[k]&&chars63[k]!=r->text[j])k++;
        if(!chars63[k])continue;
        UINTN x=(w-221*z)/2+j*6*z;
        for(UINTN y=0;y<7*z;y++)for(UINTN a=0;a<5*z;a++)
            if(glyphs63[k][y/z]&(16>>(a/z)))r->buf[(3*z+y)*w+x+a]=(j>=26&&j<30)?bright:ink;
    }
    for(UINTN row=sz-z;row<sz;row++)for(UINTN i=0;i<w*sec/15;i++)r->buf[row*w+i]=bright;
    EFI_STATUS rc=refit_call10_wrapper(r->g->Blt,r->g,r->buf,EfiBltBufferToVideo,0,0,0,(r->h-sz)/2,w,sz,w*4);
    if(EFI_ERROR(rc))REPORT59(L"Overlay BLT failed %016lx",rc);
    return !EFI_ERROR(rc);
}
static BOOLEAN hold63(GOP55 *g,GOP55 *second,UINTN dest){
    Strip63 a={0},b={0};
    if(!strip63(&a,g,second?1:dest))return FALSE;
    if(second&&!strip63(&b,second,3)){FreePool(a.buf);return FALSE;}
    EFI_EVENT timer=NULL;
    BOOLEAN ok=TRUE;
    append57(L"Bars. Requested 15 seconds, Esc aborts remaining stages.");flush62();
    if(BS->CreateEvent&&BS->SetTimer&&BS->CloseEvent&&BS->CheckEvent&&
       !EFI_ERROR(refit_call5_wrapper(BS->CreateEvent,EVT_TIMER,0,NULL,NULL,&timer))){
        if(EFI_ERROR(refit_call3_wrapper(BS->SetTimer,timer,TimerPeriodic,10000000))){
            refit_call1_wrapper(BS->CloseEvent,timer);timer=NULL;
        }
    }else timer=NULL;
    for(UINTN sec=15;sec&&!aborted63;sec--){
        if(!countdown63(&a,sec)||(second&&!countdown63(&b,sec))){ok=FALSE;break;}
        for(UINTN tick=0;tick<(timer?15:10);tick++){
            EFI_INPUT_KEY k={0};
            if(ST->ConIn&&!EFI_ERROR(refit_call2_wrapper(ST->ConIn->ReadKeyStroke,ST->ConIn,&k))&&k.ScanCode==SCAN_ESC){
                aborted63=TRUE;REPORT59(L"Keyboard Esc at second %d remaining",sec);break;
            }
            if(timer){
                EFI_STATUS state=refit_call1_wrapper(BS->CheckEvent,timer);
                if(state==EFI_SUCCESS)break;
                if(state!=EFI_NOT_READY){
                    refit_call1_wrapper(BS->CloseEvent,timer);timer=NULL;
                }
            }
            refit_call1_wrapper(BS->Stall,100000);
        }
    }
    if(timer)refit_call1_wrapper(BS->CloseEvent,timer);
    if(b.buf)FreePool(b.buf);
    FreePool(a.buf);
    if(dest==4)survey62=ok&&!aborted63;
    return ok&&!aborted63;
}
