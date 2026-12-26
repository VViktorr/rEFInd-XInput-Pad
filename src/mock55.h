#include <stdlib.h>
typedef struct {UINT8 b,g,r,a;} EG_PIXEL;
typedef struct {UINTN Width,Height;EG_PIXEL *PixelData;} EG_IMAGE;
#define refit_call10_wrapper(f,...) f(__VA_ARGS__)
#define AllocatePool malloc
#define FreePool free
static EFI_GRAPHICS_OUTPUT_PROTOCOL *primary;
EFI_GRAPHICS_OUTPUT_PROTOCOL **Primary55(void){return &primary;}
VOID (*Mirror55)(EG_IMAGE*,UINTN,UINTN,UINTN,UINTN,UINTN,UINTN);
#include "refind-0.14.2/refind/gop55.h"
#include "refind-0.14.2/refind/diag57.h"
#include "refind-0.14.2/refind/probe58.h"
#undef FreePool
#define UGAWidth 2560
#define UGAHeight 1080
#define egGetFontHeight() 16
#define egGetFontCellWidth() 8
#define egCreateFilledImage(...) NULL
#define egRenderText(...) ((void)0)
#define egScaleImage(...) NULL
#define egDrawImage(...) ((void)0)
#define egFreeImage(...) ((void)0)
#define egClearScreen(...) ((void)0)
#define BltClearScreen(...) ((void)0)
static UINTN x0,y0,x1,y1;
static EFI_STATUS EFIAPI blit(GOP55 *g,EFI_GRAPHICS_OUTPUT_BLT_PIXEL *buf,EFI_GRAPHICS_OUTPUT_BLT_OPERATION op,UINTN sx,UINTN sy,UINTN x,UINTN y,UINTN w,UINTN h,UINTN delta){
 if(!y1){x0=x;y0=y;}x1=x+w;y1=y+h;assert(x1<=3840&&y1<=2160);return EFI_SUCCESS;
}
static void check55(void){
 EFI_GRAPHICS_OUTPUT_MODE_INFORMATION a={.HorizontalResolution=2560,.VerticalResolution=1080},b={.HorizontalResolution=3840,.VerticalResolution=2160};
 EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE ma={.Info=&a,.FrameBufferBase=4096,.FrameBufferSize=11059200},mb={.Info=&b,.FrameBufferBase=4096,.FrameBufferSize=33177600};
 GOP55 p={.Mode=&ma,.Blt=blit},q={.Mode=&mb,.Blt=blit};
 primary=&p;dst55=&q;assert(!distinct55(&p,&q));mb.FrameBufferBase=20000000;assert(distinct55(&p,&q));
 EG_IMAGE im={2560,1080,calloc(2560*1080,4)};
 copy55(&im,0,0,0,0,2560,1080);assert(x0==0&&x1==3840&&y0==270&&y1==1890);
 y1=0;copy55(&im,0,0,2559,1079,1,1);assert(x1==3840&&y1==1890);
 free(im.PixelData);primary=dst55=NULL;
}
