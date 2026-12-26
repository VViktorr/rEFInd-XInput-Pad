// SPDX-License-Identifier: GPL-3.0-or-later
static UINTN hot54;
static UINT8 times54[]={0,5,10,20,30,60};
static CHAR16 *names54[]={L"OFF",L"F1  Sync 3 ms",L"F2  Sync 3 ms + LED",L"F3  Sync 25 ms + LED",L"F4  Sync 100 ms + LED",L"F5  Async",L"F6  Async + LED"};
static BOOLEAN prefs54(BOOLEAN save){
    EFI_FILE_PROTOCOL *f=NULL;
    UINT8 buf[8]={'P',60,mode,optTime,logging54,uhd60,boot60,lift60};UINTN n=8;
    if(!SelfDir)return FALSE;
    if(EFI_ERROR(refit_call5_wrapper(SelfDir->Open,SelfDir,&f,L"patriot63.cfg",
        EFI_FILE_MODE_READ|(save?(EFI_FILE_MODE_CREATE|EFI_FILE_MODE_WRITE):0),0)))return FALSE;
    EFI_STATUS s;
    if(save)s=refit_call3_wrapper(f->Write,f,&n,buf);
    else s=refit_call3_wrapper(f->Read,f,&n,buf);
    EFI_STATUS closed=refit_call1_wrapper(f->Close,f);
    if(EFI_ERROR(s)||EFI_ERROR(closed)||n!=8||buf[0]!='P'||buf[1]!=60||buf[6]>3||buf[7]>1||buf[5]>1||buf[2]>6||buf[3]>5||buf[4]>1)return FALSE;
    if(!save){mode=buf[2];optTime=buf[3];logging54=buf[4];display55=0;uhd60=buf[5];boot60=buf[6];lift60=buf[7];}
    return TRUE;
}
static CHAR16 *key54(UINTN b){
    if(b&0x4000)return L"X / Ekran";
    if(b&0x8000)return L"Y / Esc";
    if(b&1)return L"GORA";
    if(b&2)return L"DOL";
    if(b&4)return L"LEWO";
    if(b&8)return L"PRAWO";
    if(b&4096)return L"A / Enter";
    if(b&8192)return L"B / Esc";
    return L"-";
}
#include "settings63.h"
