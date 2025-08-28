#include <Uefi.h>
int (*kernel_start)(void* TransferPage,int numofpages,EFI_MEMORY_DESCRIPTOR*memDescript,int numofDiscriptors, EFI_SYSTEM_TABLE*gST);