#ifndef _UTILS_H_
#define _UTILS_H_

#include <Uefi.h>


// 字符串输入函数
EFI_STATUS TextInputChar8(IN UINTN MaxCount, OUT CHAR8* result);
EFI_STATUS TextInputChar16(IN UINTN MaxCount, OUT CHAR16 *result);
EFI_STATUS PrintMemMap();
#endif // _UTILS_H_