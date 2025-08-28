#include "global.h"
#include "gSTResloveAPIs.h"
#include "ResolutionShift.h"
#include "FilesystemLoad.h"
#include "Kernelaffairs.h"
#include "KernelEntryPointDefinetion.h"
EFI_HANDLE ImageHandle=NULL;


EFI_STATUS EFIAPI UefiMain(
    EFI_HANDLE GImageHandle,
    EFI_SYSTEM_TABLE *GloabalSystemTable
)
{   
    EFI_STATUS Status;
    EFI_PHYSICAL_ADDRESS KernelEntry;
    EFI_SYSTEM_TABLE *gST=GloabalSystemTable;
    //UINT32 NumOfEntries=gST->NumberOfTableEntries;
    ImageHandle=GImageHandle;
    Print(L"PlayOSLoader Start\n");
    //Status = PrintMemMap();if(EFI_ERROR(Status))return Status;
    Status = ShiftResolution();if(EFI_ERROR(Status))return Status; 
    EFI_FILE_PROTOCOL*KernelImage=GetKernelImage(AUTO_SELECT);
    Print(L"KernelImageget:\n");
    //Status = PrintMemMap();if(EFI_ERROR(Status))return Status;
    if (KernelImage==NULL)
    {
        return EFI_INVALID_PARAMETER;
    }
    //CHAR8 KernelParameters[512];
    //Status = TextInputChar8(512,KernelParameters);
    Status = LoadKernel(KernelImage,&KernelEntry);
    Print(L"KernelLoaded:\n");
    Status = PrintMemMap();
    EFI_PHYSICAL_ADDRESS TransferPageAddress=0;
    int NumofTFPages=1;
    gBS->AllocatePages(AllocateAnyPages,EfiLoaderData,(UINTN)NumofTFPages,&TransferPageAddress);
    GlobalBasicGraphicInfoType*TFGControler=(GlobalBasicGraphicInfoType*)TransferPageAddress;//TFGControler：TransferGraphicController
    gBS->CopyMem(TFGControler,&GlobalBasicGraphicInfo,sizeof(GlobalBasicGraphicInfoType));
    /*Print(L"Kernelreturn:%d\n",Status);
    Print(L"gST address:%12x\n",GloabalSystemTable);
    Print(L"Num of Entries:%d\n",NumOfEntries);
    gSTEntryPointsAnalys(gST);*/
     UINTN MapKey, DescriptorSize, MemoryMapSize = 0;

  EFI_MEMORY_DESCRIPTOR *MemoryMap=NULL;
  
  // Phase 1: 动态计算所需缓冲区
  gBS->GetMemoryMap(&MemoryMapSize, NULL, &MapKey, &DescriptorSize, NULL);
  MemoryMapSize += 2 * DescriptorSize;  // 安全余量
    Print(L"MemoryMapSize:%d\n",MemoryMapSize);
  // Phase 2: 分配永久性内存
  Status= gBS->AllocatePages(AllocateAnyPages, EfiLoaderData,
                    EFI_SIZE_TO_PAGES(MemoryMapSize), (EFI_PHYSICAL_ADDRESS*)&MemoryMap);
    if (EFI_ERROR (Status))
    {
        Print(L"MemoryMapAllocateError:%d\n",Status);
        return Status;
    }
    
  // Phase 3: 获取最终内存快照
  gBS->GetMemoryMap(&MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, NULL);
    Print(L"MemoryMap:%p\n",MemoryMap);
    Print(L"DescriptorSize:%d\n",DescriptorSize);
  // Phase 4: 原子性退出
  do {
    Status = gBS->ExitBootServices(ImageHandle, MapKey);
    if (Status == EFI_INVALID_PARAMETER) {
      gBS->GetMemoryMap(&MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, NULL);
    }
  } while (Status == EFI_INVALID_PARAMETER);/**/
    
    kernel_start=(int(*)(void*,int,EFI_MEMORY_DESCRIPTOR*,int, EFI_SYSTEM_TABLE*))KernelEntry;
    Status = kernel_start((void*)TransferPageAddress,NumofTFPages,MemoryMap,MemoryMapSize/DescriptorSize,gST);
    
   //gBS->Stall(10000000);
   
    return EFI_SUCCESS;
}


