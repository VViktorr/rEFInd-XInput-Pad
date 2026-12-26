// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only on x64, before ExitBootServices. No MMIO or option ROM execution.
// Layouts: ACPI RSDP/XSDT, AMD UEFI_ACPI_VFCT, atom_rom_header_v2_2,
// atom_master_data_table_v2_1, display_object_info_table_v1_4/v1_5.
static UINT32 u32p62(UINT8 *p){
    return (UINT32)le57(p)|((UINT32)le57(p+2)<<16);
}
static UINT64 u64p62(UINT8 *p){return u32p62(p)|((UINT64)u32p62(p+4)<<32);}
static BOOLEAN check62(UINT8 *p,UINTN n){
    UINT8 sum=0;
    for(UINTN i=0;i<n;i++)sum+=p[i];
    return !sum;
}
static BOOLEAN table62(UINT8 *p,UINTN n,UINTN off,UINTN min){
    return off && off<n && n-off>=min && le57(p+off)>=min && le57(p+off)<=n-off;
}
static UINTN atom62(UINT8 *p,UINTN n){
    if(n<0x4a||le57(p)!=0xaa55)return 0;
    UINTN rom=le57(p+0x48);
    if(!table62(p,n,rom,34)||u32p62(p+rom+4)!=0x4d4f5441U)return 0;
    UINTN master=le57(p+rom+32);
    if(!table62(p,n,master,50)||p[master+2]!=2||p[master+3]!=1)return 0;
    UINTN off=le57(p+master+48);
    if(!table62(p,n,off,8))return 0;
    UINT8 *t=p+off;
    UINTN sz=le57(t),paths=t[6];
    REPORT59(L"ATOM display objects %d.%d paths=%d bytes=%d",t[2],t[3],paths,sz);
    if(t[2]!=1||(t[3]!=4&&t[3]!=5)||!paths||paths>16||paths>(sz-8)/16)return 0;
    UINTN dp63=0,hd63=0,hpd63=0;
    for(UINTN i=0;i<paths;i++){
        UINT8 *row=t+8+i*16;
        UINTN obj=le57(row),pin=0xffff,record=le57(row+2);
        // Some ROMs place HPD records after the path array, outside table_header.size.
        for(UINTN j=0;record>=8+16*paths&&record<n-off&&n-off-record>=2&&j<64;j++){
            UINTN type=t[record],len=t[record+1];
            if(type==255||len<2||len>n-off-record)break;
            if(type==2&&len>=4){pin=t[record+2];break;}
            record+=len;
        }
        CHAR16 *name=(obj>>12)!=3?L"OTHER":(obj&255)==0x13?L"DP":
            (obj&255)==0x0c?L"HDMI":L"OTHER";
        if(name[0]=='D')dp63++;
        if(name[0]=='H')hd63++;
        if(pin!=0xffff)hpd63++;
        REPORT59(L"ATOM port[%d] %s obj=%04x encoder=%04x deviceTag=%04x HPDgpio=%04x",
                 i,name,obj,le57(row+4),le57(row+12),pin);
    }
    REPORT59(L"ROM physical paths DP=%d HDMI=%d HPD records=%d. Not a list of active outputs.",dp63,hd63,hpd63);
    return paths;
}
static UINTN vfct62(UINT8 *t,UINTN n,UINTN bus,UINTN dev,UINTN fn){
    if(n<76||n>0x400000||u32p62(t)!=0x54434656||u32p62(t+4)!=n||!check62(t,n))return 0;
    UINTN k=u32p62(t+52);
    for(UINTN i=0;k>=76&&k<=n&&n-k>=28&&i<64;i++){
        UINT8 *v=t+k;
        UINTN len=u32p62(v+24);k+=28;
        if(len>n-k)return 0;
        if(len&&u32p62(v+12)==0x75501002U&&u32p62(v)==bus&&u32p62(v+4)==dev&&u32p62(v+8)==fn){
            REPORT59(L"VFCT AMD Navi48 BDF %02x:%02x.%d subsystem %04x:%04x size=%d",bus,dev,fn,le57(v+16),le57(v+18),len);
            return atom62(t+k,len);
        }
        k+=len;
    }
    return 0;
}
typedef struct {UINT8 *data;UINTN size,step;} Map62;
static UINT8 *ram62(Map62 *m,UINT64 at,UINTN n){
    if(!at||!n||n>0x400000||at>~(UINT64)0-n || m->step<sizeof(EFI_MEMORY_DESCRIPTOR) ||
        m->step>m->size || m->step%8)return NULL;
    for(UINTN j=0;j<=m->size-m->step;j+=m->step){
        EFI_MEMORY_DESCRIPTOR *d=(EFI_MEMORY_DESCRIPTOR*)(m->data+j);
        if(d->Type!=EfiACPIReclaimMemory&&d->Type!=EfiACPIMemoryNVS)continue;
        if(at<d->PhysicalStart||d->NumberOfPages>(~(UINT64)0>>12))continue;
        if(at-d->PhysicalStart+n<=(d->NumberOfPages<<12))return (UINT8*)(UINTN)at;
    }
    return NULL;
}
static UINTN xsdt62(Map62 *m,UINT64 root,UINTN bus,UINTN dev,UINTN fn){
    UINT8 *x=ram62(m,root,36);
    if(!x||u32p62(x)!=0x54445358)return 0;
    UINTN n=u32p62(x+4);
    if(n<36||n>36+8*512||(n-36)%8||!ram62(m,root,n)||!check62(x,n))return 0;
    for(UINTN k=36;k<n;k+=8){
        UINT64 a=u64p62(x+k);
        UINT8 *s=ram62(m,a,36);
        if(!s||u32p62(s)!=0x54434656)continue;
        UINTN len=u32p62(s+4);
        if(!ram62(m,a,len))continue;
        UINTN ports=vfct62(s,len,bus,dev,fn);
        if(ports)return ports;
    }
    return 0;
}
static UINTN readPorts62(EFI_HANDLE ctrl){
    EFI_GUID acpi=ACPI_20_TABLE_GUID,pci=EFI_PCI_IO_PROTOCOL_GUID;
    EFI_PCI_IO_PROTOCOL *io=NULL;
    UINTN seg=0,bus=0,dev=0,fn=0;
    if(!ST||!ST->ConfigurationTable||ST->NumberOfTableEntries>4096||!BS->GetMemoryMap)return 0;
    if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,ctrl,&pci,(VOID**)&io))||!io||!io->GetLocation||
       EFI_ERROR(refit_call5_wrapper(io->GetLocation,io,&seg,&bus,&dev,&fn))||seg)return 0;
    UINT64 root=0;
    for(UINTN i=0;i<ST->NumberOfTableEntries;i++){
        EFI_CONFIGURATION_TABLE *e=ST->ConfigurationTable+i;
        UINTN k=0;
        while(k<sizeof(acpi)&&((UINT8*)&e->VendorGuid)[k]==((UINT8*)&acpi)[k])k++;
        if(k!=sizeof(acpi)||!e->VendorTable)continue;
        UINT8 *r=e->VendorTable;
        if(u64p62(r)==0x2052545020445352ULL&&r[15]>=2&&u32p62(r+20)==36&&check62(r,20)&&check62(r,36))
            root=u64p62(r+24);
        break;
    }
    if(!root)return 0;
    Map62 m={0};UINTN key=0;UINT32 ver=0;
    if(refit_call5_wrapper(BS->GetMemoryMap,&m.size,NULL,&key,&m.step,&ver)!=EFI_BUFFER_TOO_SMALL||m.size>0x100000)return 0;
    UINTN cap=m.size+8192;m.size=cap;
    m.data=AllocatePool(cap);if(!m.data)return 0;
    UINTN ports=0;
    if(!EFI_ERROR(refit_call5_wrapper(BS->GetMemoryMap,&m.size,(EFI_MEMORY_DESCRIPTOR*)m.data,&key,&m.step,&ver))&&m.size<=cap)
        ports=xsdt62(&m,root,bus,dev,fn);
    FreePool(m.data);
    return ports;
}
// An advertised pair must be one 12-byte ADR node on this PCI controller,
// in the exact firmware order, not two physical nodes or a ConOut variable.
static UINTN pairs62(EFI_HANDLE ctrl,UINT32 *request){
    EFI_GUID pci=EFI_PCI_IO_PROTOCOL_GUID,dp=EFI_DEVICE_PATH_PROTOCOL_GUID;
    EFI_HANDLE *hs=NULL;UINTN n=0,hits=0;
    if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&dp,NULL,&n,&hs))){
        append57(L"Failed to enumerate device paths, refusing test.");return ~(UINTN)0;
    }
    for(UINTN i=0;i<n;i++){
        EFI_DEVICE_PATH *p=NULL;EFI_HANDLE h=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&dp,(VOID**)&p))||!p||
          EFI_ERROR(refit_call3_wrapper(BS->LocateDevicePath,&pci,&p,&h))||!p||h!=ctrl)continue;
        UINT8 *a=(UINT8*)p;
        if(adr59(a)!=3)continue;
        REPORT59(L"Advertised pair %08x + %08x",u32p62(a+4),u32p62(a+8));
        if(request)for(UINTN j=0;j<4;j++)request[j]=u32p62(a+j*4);
        hits++;
    }
    if(hs)FreePool(hs);
    return hits;
}
static UINTN audit62(EFI_HANDLE ctrl,UINTN mask,UINT32 *pair){
    REPORT59(L"Current LG display IDs: mask=%d monitor=%08x TV=%08x",mask,DP58,TV58);
    UINTN paths=readPorts62(ctrl);
    if(!paths)append57(L"VFCT absent, unreadable, wrong GPU or unknown ATOM layout. GOP only.");
    UINTN pairs=mask==3?pairs62(ctrl,pair):0;
    REPORT59(L"Matching firmware combinations=%d ATOM paths=%d",pairs,paths);
    return pairs;
}
