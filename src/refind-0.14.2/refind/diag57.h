// SPDX-License-Identifier: GPL-3.0-or-later
// Passive inventory. No controller reconnects or variable writes.
static UINTN discovered57,adr57,combo57,onGop57,used57;
static BOOLEAN partial57,saved57;
static UINT8 report57[49152];
static VOID append57(CHAR16 *s){
 if(used57>sizeof(report57)-4){partial57=TRUE;return;}
 while(*s && used57<sizeof(report57)-4)report57[used57++]=(UINT8)*s++;
 if(*s){partial57=TRUE;return;}
 report57[used57++]=13;report57[used57++]=10;
}
#define D57(...) do{CHAR16 line[224]={0};SPrint(line,sizeof line,__VA_ARGS__);append57(line);}while(0)
static UINTN le57(UINT8 *p){return p[0]+256U*p[1];}
// Only distinct ADRs within ONE node indicate a possible combination.
// Multiple instances or two separate displays do not prove clone support.
static BOOLEAN path57(UINT8 *p,UINTN size,UINTN id,BOOLEAN graphics){
 UINTN depth=0,instance=0,groups=0,nodes=0;
 while(size>=4&&depth++<256){
    UINTN n=le57(p+2);
    if(n<4||n>size)break;
    if(p[0]==0x7f){
      if(n!=4)break;
      if(p[1]==0xff){
         if(id){adr57+=nodes;combo57+=groups;if(graphics)onGop57+=groups;}
         return TRUE;
      }
      if(p[1]!=1)break;
      instance++;
    }else if(p[0]==2&&p[1]==ACPI_ADR_DP){
      if(n<8||n%4||n>260)break;
      BOOLEAN multi=FALSE;
      UINTN first=le57(p+4)+(le57(p+6)<<16);
      nodes++;
      for(UINTN k=4;k<n;k+=4){
        UINTN value=le57(p+k)+(le57(p+k+2)<<16);
        if(value!=first)multi=TRUE;
        D57(L"  path %d instance %d node %d ADR[%d/%d]=%08x",id,instance,depth,k/4,n/4-1,value);
      }
      if(multi)groups++;
    }
    size-=n;p+=n;
 }
 return FALSE;
}
static VOID console57(CHAR16 *name){
 EFI_GUID global=EFI_GLOBAL_VARIABLE;
 UINTN n=16384;
 UINT8 *buf=AllocatePool(n);
 if(!buf){partial57=TRUE;return;}
 EFI_STATUS status=refit_call5_wrapper(RT->GetVariable,name,&global,NULL,&n,buf);
 D57(L"%s status=%lx bytes=%d",name,status,n);
 if(!EFI_ERROR(status)&&!path57(buf,n,0,FALSE))partial57=TRUE;
 if(status==EFI_BUFFER_TOO_SMALL)partial57=TRUE;
 FreePool(buf);
}
static BOOLEAN edid57(UINT8 *d,UINTN len,UINTN id,UINTN kind){
 if(!d||len<128||d[0]||d[7])return FALSE;
 for(UINTN j=1;j<7;j++)if(d[j]!=255)return FALSE;
 UINTN blocks=1+d[126];
 if(blocks>len/128||blocks>32)return FALSE;
 for(UINTN i=0;i<blocks;i++){
    UINT8 sum=0;
    for(UINTN j=0;j<128;j++)sum+=d[i*128+j];
    if(sum)return FALSE;
 }
 D57(L"  EDID path=%d kind=%d vendor=%04x product=%04x blocks=%d digital=%d",id,kind,d[8]*256+d[9],le57(d+10),blocks,d[20]>>7);
 for(UINTN k=54;k<=108;k+=18)if(le57(d+k))
    D57(L"    DTD %dx%d clock10kHz=%d",d[k+2]+((d[k+4]&240)<<4),d[k+5]+((d[k+7]&240)<<4),le57(d+k));
 return TRUE;
}
static VOID pci57(VOID){
 EFI_GUID pci=EFI_PCI_IO_PROTOCOL_GUID,bind=EFI_DRIVER_BINDING_PROTOCOL_GUID;
 EFI_HANDLE *hs=NULL;UINTN n=0;
 if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&pci,NULL,&n,&hs)))return;
 for(UINTN i=0;i<n;i++){
   EFI_PCI_IO_PROTOCOL *io=NULL;UINT32 hdr[3]={0};
   if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&pci,(VOID**)&io))||!io||!io->Pci.Read)continue;
   if(EFI_ERROR(refit_call5_wrapper(io->Pci.Read,io,EfiPciIoWidthUint32,0,3,hdr))||(hdr[2]>>24)!=3)continue;
   D57(L"Display PCI %04x:%04x revision=%02x",hdr[0]&65535,hdr[0]>>16,hdr[2]&255);
   EFI_OPEN_PROTOCOL_INFORMATION_ENTRY *info=NULL;UINTN entries=0;
   if(EFI_ERROR(refit_call4_wrapper(BS->OpenProtocolInformation,hs[i],&pci,&info,&entries)))continue;
   for(UINTN j=0;j<entries;j++){
     EFI_DRIVER_BINDING_PROTOCOL *db=NULL;
     if((info[j].Attributes&EFI_OPEN_PROTOCOL_BY_DRIVER)&&!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,info[j].AgentHandle,&bind,(VOID**)&db))&&db)
       D57(L"  PCI managing DriverBinding version=%08x",db->Version);
   }
   if(info)FreePool(info);
 }
 FreePool(hs);
}
static VOID save57(VOID){
 EFI_FILE_PROTOCOL *f=NULL;UINT64 pos=0;UINTN len=used57;
 saved57=FALSE;
 if(!SelfDir||!logging54||!len)return;
 if(EFI_ERROR(refit_call5_wrapper(SelfDir->Open,SelfDir,&f,L"gop63.log",EFI_FILE_MODE_CREATE|EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE,0)))return;
 if(!EFI_ERROR(refit_call2_wrapper(f->SetPosition,f,~(UINT64)0))&&
    !EFI_ERROR(refit_call2_wrapper(f->GetPosition,f,&pos))&&pos<=2097152-len)
    saved57=(!EFI_ERROR(refit_call3_wrapper(f->Write,f,&len,report57))&&len==used57);
 if(EFI_ERROR(refit_call1_wrapper(f->Close,f)))saved57=FALSE;
}
static VOID inventory57(VOID){
 used57=0;partial57=saved57=FALSE;adr57=combo57=onGop57=discovered57=0;
 EFI_GUID path=EFI_DEVICE_PATH_PROTOCOL_GUID,guid=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID,ed[]={EFI_EDID_ACTIVE_PROTOCOL_GUID,EFI_EDID_DISCOVERED_PROTOCOL_GUID};
 EFI_TIME t={0};EFI_HANDLE *list=NULL;UINTN n=0;
 refit_call2_wrapper(RT->GetTime,&t,NULL);
 D57(L"=== Patriot 6.3 %04d-%02d-%02d %02d:%02d:%02d profile=%d ===",t.Year,t.Month,t.Day,t.Hour,t.Minute,t.Second,active55);
 D57(L"EDID kind 0=active 1=discovered. Path 0=console variable.");
 console57(L"ConOut");console57(L"ConOutDev");pci57();
 if(!EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,AllHandles,NULL,NULL,&n,&list))){
   for(UINTN i=0;i<n;i++){
     UINT8 *dp=NULL;GOP55 *g=NULL;UINTN id=i+1;
     BOOLEAN has=!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&guid,(VOID**)&g))&&g;
     if(has&&valid55(g)){
        D57(L"GOP path=%d primary=%d separate=%d current=%dx%d modes=%d",id,g==*Primary55(),distinct55(*Primary55(),g),g->Mode->Info->HorizontalResolution,g->Mode->Info->VerticalResolution,g->Mode->MaxMode);
        for(UINT32 m=0;g->QueryMode&&m<g->Mode->MaxMode&&m<128;m++){
           EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *inf=NULL;UINTN sz=0;
           if(!EFI_ERROR(refit_call4_wrapper(g->QueryMode,g,m,&sz,&inf))&&inf){
             if(sz>=sizeof(*inf)){D57(L"  mode %d %dx%d stride=%d",m,inf->HorizontalResolution,inf->VerticalResolution,inf->PixelsPerScanLine);}
             FreePool(inf);
           }
        }
        if(g->Mode->MaxMode>128)partial57=TRUE;
     }
     if(!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&path,(VOID**)&dp))&&dp)
       if(!path57(dp,16384,id,has))partial57=TRUE;
     for(UINTN k=0;k<2;k++){
        EFI_EDID_ACTIVE_PROTOCOL *e=NULL;
        if(!EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,list[i],&ed[k],(VOID**)&e))&&e){
          if(k)discovered57++;
          if(!edid57(e->Edid,e->SizeOfEdid,id,k))D57(L"EDID empty/invalid path=%d kind=%d bytes=%d",id,k,e->SizeOfEdid);
        }
     }
   }
   FreePool(list);
 }else partial57=TRUE;
 D57(L"SUMMARY GOP=%d EDIDactive=%d discovered=%d ADRnodes=%d multiADR=%d onGOP=%d separateTarget=%d partial=%d",count55,edids55,discovered57,adr57,combo57,onGop57,dst55!=NULL,partial57);
 D57(L"END. MultiADR is a candidate only. Check both screens visually.");
 save57();used57=0;
}
#undef D57
