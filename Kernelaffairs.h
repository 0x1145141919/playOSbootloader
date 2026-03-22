#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>
#include <elf.h>

EFI_STATUS LoadKernel(EFI_FILE_PROTOCOL*KernelImage,EFI_PHYSICAL_ADDRESS*KernelEntryPoint);
EFI_STATUS GetFileSize(EFI_FILE_PROTOCOL *File, UINT64 *FileSize);
EFI_STATUS ElfHeaderCheck(Elf64_Ehdr* KernelElfHead, UINTN FileSize);
