#pragma once
#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Protocol/AcpiSystemDescriptionTable.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/PrintLib.h>  // 添加PrintLib支持
#include <Library/BaseLib.h>   // 添加字符串转换支持
#include <Library/BaseMemoryLib.h> // 添加内存操作支持，包括CompareGuid函数
#include <Library/MemoryAllocationLib.h> // 添加内存分配库支持
#include <Protocol/DebugSupport.h>
#include "EfiPrivateUtils.h"
#include "VideoDriver.h"

extern EFI_HANDLE ImageHandle;
extern GlobalBitmapControlerType GlobalCharacterSetBitmapControler;
extern BGRR32bitsRawPictureType SingleCharacterRenderedPicture;
extern GlobalBasicGraphicInfoType GlobalBasicGraphicInfo;

