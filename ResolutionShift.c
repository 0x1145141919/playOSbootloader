#include "global.h"
#include "ResolutionShift.h"
#include "errno.h"
//#include "16x32AsciiCharacterBitmapSet.h"
//#include "PortDriver.h"
#define AUTO_SELECT_HIGHEST_RESOLUTION
#define AUTO_SELECT_DEFAULT_RESOLUTION
GlobalBasicGraphicInfoType GlobalBasicGraphicInfo={0};
int InitialGlobalBasicGraphicInfo(
        UINT32 horizentalResolution,
    UINT32 verticalResolution,
    EFI_GRAPHICS_PIXEL_FORMAT pixelFormat,
    UINT32 PixelsPerScanLine,
    EFI_PHYSICAL_ADDRESS FrameBufferBase,
    UINT32 FrameBufferSize
){
    // === 新增参数校验 ===
    if(horizentalResolution == 0 || verticalResolution == 0) {
        Print(L"InitialGlobalBasicGraphicInfo: Invalid resolution\n");
        return EINVAL; // 原为OS_INVALID_ARGUMENT
    }
    
    if(FrameBufferBase == 0 || FrameBufferSize == 0) {
        Print(L"InitialGlobalBasicGraphicInfo: Invalid frame buffer\n");
        return EFAULT; // 原为OS_INVALID_ADDRESS
    }
    
    if(pixelFormat != PixelBlueGreenRedReserved8BitPerColor) {
        Print(L"InitialGlobalBasicGraphicInfo: Unsupported pixel format\n");
        return EPROTONOSUPPORT; // 原为OS_UNSUPPORTED_FORMAT
    }
    // === 校验结束 ===
    GlobalBasicGraphicInfo.horizentalResolution=horizentalResolution;
    GlobalBasicGraphicInfo.verticalResolution=verticalResolution;
    GlobalBasicGraphicInfo.pixelFormat=pixelFormat;
    GlobalBasicGraphicInfo.PixelsPerScanLine=PixelsPerScanLine;
    GlobalBasicGraphicInfo.FrameBufferBase=FrameBufferBase;
    GlobalBasicGraphicInfo.FrameBufferSize=FrameBufferSize;
    return 0;
}
EFI_STATUS
EFIAPI
ShiftResolution()
{
    Print(L"bootloader start, waiting 1 seconds\n");
//gBS->Stall(1000000);
EFI_STATUS Status = EFI_SUCCESS;
UINTN NumOfHandles = 0;
EFI_HANDLE *GraphicDevicesBuffers;

// 定位所有支持Graphics Output Protocol的设备句柄
Status = gBS->LocateHandleBuffer(
    ByProtocol,
    &gEfiGraphicsOutputProtocolGuid,
    NULL,
    &NumOfHandles,
    &GraphicDevicesBuffers
);

if (EFI_ERROR(Status)) {
    Print(L"Fail to locate handles buffer error code: %r\n", Status);
    return Status;
}

Print(L"Num of Handles: %d\n", NumOfHandles);
EFI_GRAPHICS_OUTPUT_PROTOCOL *Gop;

// 打开第一个图形设备的协议
Status = gBS->OpenProtocol(
    GraphicDevicesBuffers[0],
    &gEfiGraphicsOutputProtocolGuid,
    (VOID**)&Gop,
    ImageHandle,
    NULL,
    EFI_OPEN_PROTOCOL_GET_PROTOCOL
);

if (EFI_ERROR(Status)) {
    Print(L"Fail to open graphic protocol error code: %r\n", Status);
    return Status;
}

// 枚举所有显示模式并打印详细信息
for (UINTN i = 0; i < Gop->Mode->MaxMode; i++) {
    UINTN SizeOfInfo = 0;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    
    Status = Gop->QueryMode(Gop, i, &SizeOfInfo, &Info);
    if (EFI_ERROR(Status)) {
        Print(L"Failed to query mode %d, error code: %r\n", i, Status);
        continue;
    }
     /*
    // 将像素格式转换为可读字符串
    CHAR16 *PixelFormatStr = L"Unknown";
    switch (Info->PixelFormat) {
        case PixelRedGreenBlueReserved8BitPerColor:
            PixelFormatStr = L"RGB (8:8:8:8)";
            break;
        case PixelBlueGreenRedReserved8BitPerColor:
            PixelFormatStr = L"BGR (8:8:8:8)";
            break;
        case PixelBitMask:
            PixelFormatStr = L"BitMask";
            break;
        case PixelBltOnly:
            PixelFormatStr = L"BltOnly";
            break;
        default:
            PixelFormatStr = L"Unsupported";
            break;
    }
   
   // 打印模式详细信息
    Print(L"Mode %d:\n", i);
    Print(L"  Resolution: %d x %d\n", Info->HorizontalResolution, Info->VerticalResolution);
    Print(L"  Pixel Format: %s\n", PixelFormatStr);
    Print(L"  PixelsPerScanLine: %d\n", Info->PixelsPerScanLine);
    
    // 如果是BitMask格式，打印具体的颜色掩码
    if (Info->PixelFormat == PixelBitMask) {
        Print(L"  Pixel Information:\n");
        Print(L"    Red Mask: 0x%08x\n", Info->PixelInformation.RedMask);
        Print(L"    Green Mask: 0x%08x\n", Info->PixelInformation.GreenMask);
        Print(L"    Blue Mask: 0x%08x\n", Info->PixelInformation.BlueMask);
        Print(L"    Reserved Mask: 0x%08x\n", Info->PixelInformation.ReservedMask);
    }*/
}

#ifdef AUTO_SELECT_HIGHEST_RESOLUTION
/******************** 自动选择最高分辨率模式 ********************/
UINTN BestMode = 0;
UINTN MaxPixels = 0;

for (UINTN i = 0; i < Gop->Mode->MaxMode; i++) {
    UINTN SizeOfInfo = 0;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    
    Gop->QueryMode(Gop, i, &SizeOfInfo, &Info);
    UINTN CurrentPixels = Info->HorizontalResolution * Info->VerticalResolution;
    
    if (CurrentPixels > MaxPixels) {
        MaxPixels = CurrentPixels;
        BestMode = i;
    }
}
#ifdef AUTO_SELECT_DEFAULT_RESOLUTION
    BestMode = 0;
#endif

    Status = Gop->SetMode(Gop, BestMode);
    Print(L"Auto-selecting highest resolution mode: %d (%d x %d)\n", 
      BestMode,
      Gop->Mode->Info->HorizontalResolution,
      Gop->Mode->Info->VerticalResolution);
    //gBS->Stall(1000000);
    

if (EFI_ERROR(Status)) {
    Print(L"Failed to set auto-selected mode, error code: %d\n", Status);
    return Status;
}

#else
/******************** 手动选择分辨率模式 ********************/
ResetModeNumber:    
Print(L"Please choose a resolution (Enter Mode number):\n");

CHAR16 QueryModeInputText[4];
Status=TextInputChar16(4,QueryModeInputText);
UINTN SelectedMode = StrDecimalToUintn(QueryModeInputText);
if (SelectedMode >= Gop->Mode->MaxMode) {
    Print(L"Invalid Mode: %d\n", SelectedMode);
    goto ResetModeNumber;
}

Status = Gop->SetMode(Gop, SelectedMode);
if (EFI_ERROR(Status)) {
    Print(L"Failed to set manual-selected mode, error code: %d\n", Status);
    return Status;
}

Print(L"Successfully set manual-selected mode %d\n", SelectedMode);
#endif

    // 使用全局变量而不是局部变量
    Status = InitialGlobalBasicGraphicInfo(
        Gop->Mode->Info->HorizontalResolution,
        Gop->Mode->Info->VerticalResolution,
        Gop->Mode->Info->PixelFormat,
        Gop->Mode->Info->PixelsPerScanLine,
        Gop->Mode->FrameBufferBase,
        Gop->Mode->FrameBufferSize
    );if(Status!=EFI_SUCCESS){
        Print(L"Failed to initialize global basic graphic info, error code: %d\n", Status);
        return Status;
    }
    /*Status =InitialGlobalCharacterSetBitmapControler(
        32,
        16,
        0x00000000,
        0x00FF0000,
        (UINT8*)ter16x32_data[0][0],
        FALSE,
        NULL
    );
    Status=InitialKernelShellControler(
        GlobalBasicGraphicInfo.verticalResolution,
        GlobalBasicGraphicInfo.horizentalResolution,
        ASCII,
        16,16,16,16,
        GlobalKernelShellInputBuffer,
        GlobalKernelShellOutputBuffer,
        4096,
        &GlobalCharacterSetBitmapControler,
        4096,0,0
    );
    // 初始化全局Ascii位图控制器
    Status = kputsSecure("Welco\bme to P\nlayOSLoader\0");
    gBS->Stall(3000000);
    Status = kernelshellmoveupSecure(15);
    gBS->Stall(3000000);*/
    return EFI_SUCCESS;
}