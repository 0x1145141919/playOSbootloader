#define AUTO_SELECT 10
#define MANUAL_SELECT 11
#include <Library/DevicePathLib.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/DevicePathToText.h>

EFI_FILE_PROTOCOL*GetKernelImage(UINT64 Manual_or_Auto);