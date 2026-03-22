#include "global.h"
#include "gSTResloveAPIs.h"
#include "ResolutionShift.h"
#include "FilesystemLoad.h"
#include <Library/DebugLib.h>
#include "Kernelaffairs.h"
#include "KernelEntryPointDefinetion.h"
EFI_HANDLE ImageHandle=NULL;

static UINTN
AlignBootInfoOffset(
    UINTN Offset
)
{
    return ALIGN_VALUE(Offset, sizeof(UINT64));
}

static EFI_STATUS
PrepareBootInfoSnapshot(
    BootInfoHeader *BootInfo,
    UINTN BootInfoCapacity,
    struct loaded_file_entry *LoadedFiles,
    UINTN LoadedFileCount,
    UINTN *MapKey
)
{
    EFI_STATUS Status;
    UINTN DescriptorSize;
    UINT32 DescriptorVersion;
    UINTN MemoryMapSize;
    UINTN Offset;
    UINTN RequiredSize;
    UINT8 *Base;
    struct pass_through_device_info *PassThrough;
    GlobalBasicGraphicInfoType *GraphicInfo;

    if (BootInfo == NULL || LoadedFiles == NULL || MapKey == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    Base = (UINT8 *)BootInfo;
    Offset = AlignBootInfoOffset(sizeof(BootInfoHeader));
    MemoryMapSize = BootInfoCapacity - Offset;
    DescriptorSize = 0;
    DescriptorVersion = 0;

    Status = gBS->GetMemoryMap(
        &MemoryMapSize,
        (EFI_MEMORY_DESCRIPTOR *)(Base + Offset),
        MapKey,
        &DescriptorSize,
        &DescriptorVersion
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }

    BootInfo->memory_map_ptr = (EFI_MEMORY_DESCRIPTORX64 *)(Base + Offset);
    BootInfo->memory_map_size = (uint32_t)MemoryMapSize;
    BootInfo->memory_map_entry_size = (uint16_t)DescriptorSize;
    BootInfo->memory_map_entry_count = (uint16_t)(MemoryMapSize / DescriptorSize);
    BootInfo->memory_map_version = DescriptorVersion;

    Offset += AlignBootInfoOffset(MemoryMapSize);
    BootInfo->loaded_files = (struct loaded_file_entry *)(Base + Offset);
    gBS->CopyMem(
        BootInfo->loaded_files,
        LoadedFiles,
        sizeof(struct loaded_file_entry) * LoadedFileCount
    );
    BootInfo->loaded_file_count = LoadedFileCount;

    Offset += AlignBootInfoOffset(sizeof(struct loaded_file_entry) * LoadedFileCount);
    PassThrough = (struct pass_through_device_info *)(Base + Offset);
    BootInfo->pass_through_devices = PassThrough;
    BootInfo->pass_through_device_info_count = 1;

    Offset += AlignBootInfoOffset(sizeof(struct pass_through_device_info));
    GraphicInfo = (GlobalBasicGraphicInfoType *)(Base + Offset);
    gBS->CopyMem(GraphicInfo, &GlobalBasicGraphicInfo, sizeof(GlobalBasicGraphicInfoType));
    PassThrough[0].device_info = PASS_THROUGH_DEVICE_GRAPHICS_INFO;
    PassThrough[0].specify_data = GraphicInfo;

    Offset += AlignBootInfoOffset(sizeof(GlobalBasicGraphicInfoType));
    RequiredSize = Offset;
    if (RequiredSize > BootInfoCapacity) {
        return EFI_BUFFER_TOO_SMALL;
    }

    BootInfo->signature = 0x114514;
    BootInfo->version = 1;
    BootInfo->total_size = (uint32_t)RequiredSize;
    BootInfo->total_pages_count = (uint32_t)EFI_SIZE_TO_PAGES(RequiredSize);
    BootInfo->gST_ptr = gST;
    BootInfo->flags = 0;
    BootInfo->checksum = 0;
    return EFI_SUCCESS;
}


EFI_STATUS EFIAPI UefiMain(
    EFI_HANDLE GImageHandle,
    EFI_SYSTEM_TABLE *GloabalSystemTable
)
{   
  
    EFI_STATUS Status;
    EFI_PHYSICAL_ADDRESS TransferAddress;
    struct loaded_file_entry LoadedFiles[3];
    BootInfoHeader *transfer;
    UINTN MapKey;
    UINTN DescriptorSize;
    UINTN MemoryMapSize;
    UINTN EstimatedBootInfoSize;
    UINTN TransferPages;
    gST = GloabalSystemTable;
    ImageHandle=GImageHandle;    
    // 返回基地址
    Print(L"PlayOSLoader Start\n");
    Status = ShiftResolution();if(EFI_ERROR(Status))return Status; 
    LoadedFiles[0]=load_file_in_image_filesystem(
      L"\\kernel.elf",
      LOADED_FILE_ENTRY_TYPE_ELF_NO_LOAD,
      &Status
    );
    if(EFI_ERROR(Status)){
        Print(L"LoadKernelError:%d\n",Status);
        return Status;
    }
    LoadedFiles[1]=load_file_in_image_filesystem(
      L"\\init.elf",
      LOADED_FILE_ENTRY_TYPE_ELF_REAL_LOAD,
      &Status
    );
    if(EFI_ERROR(Status)){
        Print(L"LoadKernelError:%d\n",Status);
        return Status;
    }
    LoadedFiles[2]=load_file_in_image_filesystem(
      L"\\ksymbols.bin",
      LOADED_FILE_ENTRY_TYPE_BINARY,
      &Status
    );
    if(EFI_ERROR(Status)){
        Print(L"LoadKSymbolsError:%d\n",Status);
        return Status;
    }
    Print(L"After files loaded:\n");
    Status = PrintMemMap();
    if(EFI_ERROR(Status))return Status;

    if (LastLoadedElfEntryPoint == 0) {
        Print(L"Kernel entry point missing\n");
        return EFI_NOT_FOUND;
    }

    kernel_start=(int(*)(BootInfoHeader* ))LastLoadedElfEntryPoint;

    MapKey = 0;
    DescriptorSize = 0;
    MemoryMapSize = 0;
    Status = gBS->GetMemoryMap(&MemoryMapSize, NULL, &MapKey, &DescriptorSize, NULL);
    if (Status != EFI_BUFFER_TOO_SMALL) {
        Print(L"GetMemoryMap estimate failed: %r\n", Status);
        return Status;
    }

    MemoryMapSize += 8 * DescriptorSize;
    EstimatedBootInfoSize =
        AlignBootInfoOffset(sizeof(BootInfoHeader)) +
        AlignBootInfoOffset(MemoryMapSize) +
        AlignBootInfoOffset(sizeof(LoadedFiles)) +
        AlignBootInfoOffset(sizeof(struct pass_through_device_info)) +
        AlignBootInfoOffset(sizeof(GlobalBasicGraphicInfoType));
    TransferPages = EFI_SIZE_TO_PAGES(EstimatedBootInfoSize * 2);
    TransferAddress = 0;
    Status = gBS->AllocatePages(AllocateAnyPages, EfiLoaderData, TransferPages, &TransferAddress);
    if (EFI_ERROR(Status)) {
        Print(L"Failed to allocate transfer pages: %r\n", Status);
        return Status;
    }
    transfer = (BootInfoHeader *)TransferAddress;
    gBS->SetMem(transfer, EFI_PAGES_TO_SIZE(TransferPages), 0);
    Status = PrepareBootInfoSnapshot(
        transfer,
        EFI_PAGES_TO_SIZE(TransferPages),
        LoadedFiles,
        ARRAY_SIZE(LoadedFiles),
        &MapKey
    );
    if (EFI_ERROR(Status)) {
        Print(L"PrepareBootInfoSnapshot failed: %r\n", Status);
        return Status;
    }

    // 调用内核入口
    Print(L"Jumping into Kernel:\n");
    do {
        Status = gBS->ExitBootServices(ImageHandle, MapKey);
        if (Status == EFI_INVALID_PARAMETER) {
            Status = PrepareBootInfoSnapshot(
                transfer,
                EFI_PAGES_TO_SIZE(TransferPages),
                LoadedFiles,
                ARRAY_SIZE(LoadedFiles),
                &MapKey
            );
            if (EFI_ERROR(Status)) {
                Print(L"Refresh BootInfo snapshot failed: %r\n", Status);
                return Status;
            }
        }
    } while (Status == EFI_INVALID_PARAMETER);
    if (EFI_ERROR(Status)) {
        Print(L"ExitBootServices failed: %r\n", Status);
        return Status;
    }
    Status=kernel_start(transfer);
   
   //gBS->Stall(10000000);
   
    return EFI_SUCCESS;
}
