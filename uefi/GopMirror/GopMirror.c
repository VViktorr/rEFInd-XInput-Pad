// SPDX-License-Identifier: BSD-2-Clause-Patent
// Experimental GOP-to-GOP framebuffer mirror. Both outputs must already expose GOP.
#include <Uefi.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/DevicePath.h>
#include <Protocol/PciIo.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>

#define MIRROR_INTERVAL_100NS 1000000ULL
#define MAX_DIMENSION 4096
#define MAX_PIXELS (4096ULL * 2160ULL)

STATIC EFI_EVENT mTimer;
STATIC EFI_GRAPHICS_OUTPUT_PROTOCOL *mSource, *mTarget;
STATIC EFI_GRAPHICS_OUTPUT_BLT_PIXEL *mSourcePixels, *mTargetPixels;
STATIC UINTN mSourceWidth, mSourceHeight, mTargetWidth, mTargetHeight;
STATIC BOOLEAN mStopped;

STATIC EFI_STATUS GetPciParent(EFI_HANDLE Handle, EFI_HANDLE *Parent) {
  EFI_DEVICE_PATH_PROTOCOL *Path = NULL, *Remaining;
  EFI_STATUS Status;
  *Parent = NULL;
  Status = gBS->HandleProtocol(Handle, &gEfiDevicePathProtocolGuid, (VOID **)&Path);
  if (EFI_ERROR(Status) || Path == NULL) return EFI_NOT_FOUND;
  Remaining = Path;
  Status = gBS->LocateDevicePath(&gEfiPciIoProtocolGuid, &Remaining, Parent);
  return EFI_ERROR(Status) ? Status : EFI_SUCCESS;
}

STATIC VOID EFIAPI MirrorTick(EFI_EVENT Event, VOID *Context) {
  EFI_STATUS Status;
  UINTN X, Y, DrawWidth, DrawHeight, OffsetX, OffsetY;
  UINT64 ScaleW, ScaleH, Scale;
  (VOID)Event; (VOID)Context;
  if (mStopped || mSource == NULL || mTarget == NULL ||
      mSource->Mode == NULL || mTarget->Mode == NULL ||
      mSource->Mode->Info == NULL || mTarget->Mode->Info == NULL) return;
  if (mSource->Mode->Info->HorizontalResolution != mSourceWidth ||
      mSource->Mode->Info->VerticalResolution != mSourceHeight ||
      mTarget->Mode->Info->HorizontalResolution != mTargetWidth ||
      mTarget->Mode->Info->VerticalResolution != mTargetHeight) {
    mStopped = TRUE; gBS->SetTimer(mTimer, TimerCancel, 0); return;
  }
  Status = mSource->Blt(mSource, mSourcePixels, EfiBltVideoToBltBuffer,
                        0, 0, 0, 0, mSourceWidth, mSourceHeight, 0);
  if (EFI_ERROR(Status)) { mStopped = TRUE; gBS->SetTimer(mTimer, TimerCancel, 0); return; }
  ScaleW = ((UINT64)mTargetWidth << 16) / mSourceWidth;
  ScaleH = ((UINT64)mTargetHeight << 16) / mSourceHeight;
  Scale = ScaleW < ScaleH ? ScaleW : ScaleH;
  DrawWidth = (UINTN)(((UINT64)mSourceWidth * Scale) >> 16);
  DrawHeight = (UINTN)(((UINT64)mSourceHeight * Scale) >> 16);
  if (DrawWidth == 0 || DrawHeight == 0) return;
  OffsetX = (mTargetWidth - DrawWidth) / 2;
  OffsetY = (mTargetHeight - DrawHeight) / 2;
  SetMem(mTargetPixels, mTargetWidth * mTargetHeight * sizeof(*mTargetPixels), 0);
  for (Y = 0; Y < DrawHeight; ++Y) {
    UINTN SourceY = (UINTN)(((UINT64)Y * mSourceHeight) / DrawHeight);
    for (X = 0; X < DrawWidth; ++X) {
      UINTN SourceX = (UINTN)(((UINT64)X * mSourceWidth) / DrawWidth);
      mTargetPixels[(OffsetY + Y) * mTargetWidth + OffsetX + X] =
        mSourcePixels[SourceY * mSourceWidth + SourceX];
    }
  }
  Status = mTarget->Blt(mTarget, mTargetPixels, EfiBltBufferToVideo,
                        0, 0, 0, 0, mTargetWidth, mTargetHeight, 0);
  if (EFI_ERROR(Status)) { mStopped = TRUE; gBS->SetTimer(mTimer, TimerCancel, 0); }
}

EFI_STATUS EFIAPI GopMirrorEntryPoint(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
  EFI_STATUS Status;
  EFI_HANDLE *Handles = NULL, SourceParent = NULL, SourceHandle;
  UINTN Count = 0, Index, Matches = 0;
  EFI_HANDLE TargetHandle = NULL;
  EFI_GRAPHICS_OUTPUT_PROTOCOL *Gop = NULL;
  (VOID)ImageHandle; (VOID)SystemTable;
  Status = gBS->LocateHandleBuffer(ByProtocol, &gEfiGraphicsOutputProtocolGuid,
                                  NULL, &Count, &Handles);
  if (EFI_ERROR(Status) || Count < 2) { if (Handles) FreePool(Handles); return EFI_UNSUPPORTED; }
  SourceHandle = gST->ConsoleOutHandle;
  Status = gBS->HandleProtocol(SourceHandle, &gEfiGraphicsOutputProtocolGuid, (VOID **)&mSource);
  if (EFI_ERROR(Status) || mSource == NULL) {
    SourceHandle = Handles[0];
    Status = gBS->HandleProtocol(SourceHandle, &gEfiGraphicsOutputProtocolGuid, (VOID **)&mSource);
  }
  if (EFI_ERROR(Status) || mSource == NULL ||
      EFI_ERROR(GetPciParent(SourceHandle, &SourceParent))) { FreePool(Handles); return EFI_UNSUPPORTED; }
  for (Index = 0; Index < Count; ++Index) {
    EFI_HANDLE Parent = NULL;
    if (Handles[Index] == SourceHandle) continue;
    if (EFI_ERROR(GetPciParent(Handles[Index], &Parent)) || Parent != SourceParent) continue;
    if (!EFI_ERROR(gBS->HandleProtocol(Handles[Index], &gEfiGraphicsOutputProtocolGuid, (VOID **)&Gop)) && Gop) {
      TargetHandle = Handles[Index]; mTarget = Gop; ++Matches;
    }
  }
  FreePool(Handles);
  if (Matches != 1 || TargetHandle == NULL || mTarget == NULL ||
      mSource->Mode == NULL || mTarget->Mode == NULL ||
      mSource->Mode->Info == NULL || mTarget->Mode->Info == NULL) return EFI_UNSUPPORTED;
  mSourceWidth = mSource->Mode->Info->HorizontalResolution;
  mSourceHeight = mSource->Mode->Info->VerticalResolution;
  mTargetWidth = mTarget->Mode->Info->HorizontalResolution;
  mTargetHeight = mTarget->Mode->Info->VerticalResolution;
  if (!mSourceWidth || !mSourceHeight || !mTargetWidth || !mTargetHeight ||
      mSourceWidth > MAX_DIMENSION || mSourceHeight > MAX_DIMENSION ||
      mTargetWidth > MAX_DIMENSION || mTargetHeight > MAX_DIMENSION ||
      (UINT64)mSourceWidth * mSourceHeight > MAX_PIXELS ||
      (UINT64)mTargetWidth * mTargetHeight > MAX_PIXELS) return EFI_UNSUPPORTED;
  mSourcePixels = AllocateZeroPool(mSourceWidth * mSourceHeight * sizeof(*mSourcePixels));
  mTargetPixels = AllocateZeroPool(mTargetWidth * mTargetHeight * sizeof(*mTargetPixels));
  if (!mSourcePixels || !mTargetPixels) {
    if (mSourcePixels) FreePool(mSourcePixels);
    if (mTargetPixels) FreePool(mTargetPixels);
    mSourcePixels = NULL; mTargetPixels = NULL; return EFI_OUT_OF_RESOURCES;
  }
  Status = gBS->CreateEvent(EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK, MirrorTick, NULL, &mTimer);
  if (EFI_ERROR(Status)) return Status;
  Status = gBS->SetTimer(mTimer, TimerPeriodic, MIRROR_INTERVAL_100NS);
  if (EFI_ERROR(Status)) { gBS->CloseEvent(mTimer); mTimer = NULL; return Status; }
  Print(L"GOP mirror active: %ux%u -> %ux%u (10 Hz).\r\n",
        mSourceWidth, mSourceHeight, mTargetWidth, mTargetHeight);
  return EFI_SUCCESS;
}
