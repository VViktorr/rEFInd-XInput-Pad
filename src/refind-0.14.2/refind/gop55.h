// SPDX-License-Identifier: GPL-3.0-or-later
typedef EFI_GRAPHICS_OUTPUT_PROTOCOL GOP55;
extern GOP55 **Primary55(VOID);
extern VOID (*Mirror55)(EG_IMAGE*,UINTN,UINTN,UINTN,UINTN,UINTN,UINTN);
static UINT8 display55=0;
static GOP55 *dst55;
static UINTN count55,edids55,active55,frames55;
static EFI_STATUS rc55=EFI_NOT_STARTED;
static BOOLEAN valid55(GOP55 *g){
 return g && g->Mode && g->Mode->Info && g->Blt && g->Mode->Info->HorizontalResolution && g->Mode->Info->VerticalResolution &&
 g->Mode->Info->HorizontalResolution<=8192 && g->Mode->Info->VerticalResolution<=8192;
}
static BOOLEAN distinct55(GOP55 *a,GOP55 *b){
 if(!valid55(a)||!valid55(b)||a==b||!a->Mode->FrameBufferBase||!b->Mode->FrameBufferBase)return FALSE;
 EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *x=a->Mode,*y=b->Mode;
 if(x->FrameBufferBase>y->FrameBufferBase){x=b->Mode;y=a->Mode;}
 return x->FrameBufferSize && y->FrameBufferSize && y->FrameBufferBase-x->FrameBufferBase>=x->FrameBufferSize;
}
static VOID copy55(EG_IMAGE *im,UINTN ax,UINTN ay,UINTN x,UINTN y,UINTN w,UINTN h){
 GOP55 *g=dst55,*p=*Primary55();
 if(!distinct55(p,g))return;
 UINTN W=p->Mode->Info->HorizontalResolution,H=p->Mode->Info->VerticalResolution;
 UINTN u=g->Mode->Info->HorizontalResolution,v=g->Mode->Info->VerticalResolution;
 if(!im){
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL black={0};
    rc55=refit_call10_wrapper(g->Blt,g,&black,EfiBltVideoFill,0,0,0,0,u,v,0);
 }else{
    if(!w||!h||x>=W||y>=H||w>W-x||h>H-y||ax>=im->Width||ay>=im->Height||w>im->Width-ax||h>im->Height-ay)return;
    UINTN a=u,b=v;
    if(u*H>v*W)a=v*W/H;else b=u*H/W;
    if(!a||!b)return;
    UINTN left=(x*a+W-1)/W,top=(y*b+H-1)/H,right=((x+w)*a+W-1)/W,bot=((y+h)*b+H-1)/H;
    if(right<=left||bot<=top)return;
    UINTN n=right-left;
    EG_PIXEL *buf=AllocatePool(n*32*sizeof(*buf));
    if(!buf){rc55=EFI_OUT_OF_RESOURCES;dst55=NULL;return;}
    for(UINTN j=top;j<bot;j+=32){
       UINTN rows=bot-j>32?32:bot-j;
       for(UINTN r=0;r<rows;r++){
         EG_PIXEL *src=im->PixelData+(ay+(j+r)*H/b-y)*im->Width+ax;
         for(UINTN i=0;i<n;i++)buf[r*n+i]=src[(left+i)*W/a-x];
       }
       rc55=refit_call10_wrapper(g->Blt,g,(EFI_GRAPHICS_OUTPUT_BLT_PIXEL*)buf,EfiBltBufferToVideo,0,0,(u-a)/2+left,(v-b)/2+j,n,rows,0);
       if(EFI_ERROR(rc55))break;
    }
    FreePool(buf);
 }
 if(EFI_ERROR(rc55)){dst55=NULL;trace54(L"GOP mirror failed",rc55,u,v);}
 else if(frames55++==0)trace54(L"GOP second BLT OK width/height",u,v,0);
}
static UINTN inspect55(GOP55 *g,UINTN id,UINTN width,UINTN height){
 EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *m=g->Mode;
 trace54(L"GOP index/current/max",id,m->Mode,m->MaxMode);
 trace54(L"GOP width/height/stride",m->Info->HorizontalResolution,m->Info->VerticalResolution,m->Info->PixelsPerScanLine);
 UINTN match=~(UINTN)0,flags=0;
 for(UINT32 i=0;g->QueryMode&&i<m->MaxMode&&i<256;i++){
   EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info=NULL;UINTN sz=0;
   if(EFI_ERROR(refit_call4_wrapper(g->QueryMode,g,i,&sz,&info))||!info)continue;
   if(sz<sizeof(*info)){FreePool(info);continue;}
   UINTN w=info->HorizontalResolution,h=info->VerticalResolution;
   if(w==1920&&h==1080)flags|=1;
   if(w==2560&&h==1080)flags|=2;
   if(w==3840&&h==2160)flags|=4;
   if(w==width&&h==height)match=i;
   FreePool(info);
 }
 trace54(L"GOP index/mask FHD UW UHD/format",id,flags,m->Info->PixelFormat);
 return match;
}
static VOID scan55(VOID){
 count55=edids55=0;
 EFI_GUID guid=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID,ed[]={EFI_EDID_ACTIVE_PROTOCOL_GUID,EFI_EDID_DISCOVERED_PROTOCOL_GUID};
 EFI_HANDLE *list=NULL;UINTN n=0;
 GOP55 **pp=Primary55(),*p=*pp,*alt=NULL;
 active55=display55;
 if(!valid55(p)){trace54(L"GOP missing",0,0,0);return;}
 UINTN w=display55==1?2560:display55==2?3840:display55==4?1920:0,h=display55==2?2160:1080;
 UINTN mainMatch=inspect55(p,0,w,h),secondMatch=~(UINTN)0;
 if(!EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&guid,NULL,&n,&list))){
   for(UINTN i=0;i<n&&i<32;i++){
     GOP55 *g=NULL;
     if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&guid,(VOID**)&g))||!valid55(g))continue;
     count55++;
     trace54(L"GOP handle/primary/separate",i+1,g==p,distinct55(p,g));
     if(g==p)continue;
     UINTN m=inspect55(g,i+1,w,h);
     if(distinct55(p,g)&&(!alt||m!=(UINTN)-1)){alt=g;secondMatch=m;}
   }
   FreePool(list);
 }
 for(UINTN k=0;k<2;k++){
   list=NULL;n=0;
   if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&ed[k],NULL,&n,&list)))continue;
   if(k==0)edids55=n;
   trace54(L"EDID type(0 active)/handles",k,n,0);
   for(UINTN i=0;i<n&&i<16;i++){
     EFI_EDID_ACTIVE_PROTOCOL *e=NULL;
     if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&ed[k],(VOID**)&e))||!e||!e->Edid||e->SizeOfEdid<128)continue;
     UINT8 *d=e->Edid;
     trace54(L"EDID vendor/product/bytes",d[8]*256+d[9],d[10]+256*d[11],e->SizeOfEdid);
     if(d[54]||d[55])trace54(L"EDID DTD width/height",d[56]+((d[58]&240)<<4),d[59]+((d[61]&240)<<4),i);
   }
   FreePool(list);
 }
 if(w&&mainMatch!=(UINTN)-1&&(display55!=4||!alt||secondMatch!=(UINTN)-1)){
    GlobalConfig.RequestedScreenWidth=w;GlobalConfig.RequestedScreenHeight=h;
 }
 if(display55>=2&&alt){
   if((display55==2||(display55==4&&mainMatch!=(UINTN)-1))&&secondMatch!=(UINTN)-1&&alt->SetMode&&alt->Mode->Mode!=secondMatch)
     trace54(L"GOP secondary SetMode status",refit_call2_wrapper(alt->SetMode,alt,secondMatch),secondMatch,0);
   if(distinct55(p,alt)){dst55=alt;Mirror55=copy55;}
 }
 trace54(L"GOP profile/count/mirror",display55,count55,dst55!=NULL);
}
