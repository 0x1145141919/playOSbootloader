#include "global.h"
#include "EfiPrivateUtils.h"

// 双输出函数：屏幕+串口


EFI_STATUS TextInputChar8(IN UINTN MaxCount,OUT CHAR8*result)//使用此函数1务必保证字符串指针指向空间已经初始化
{
   EFI_STATUS Status;
    CHAR16 *TextInputBuffer = NULL;
    EFI_INPUT_KEY Key;
    UINTN InputIndex = 0;  // 用于存储输入位置
    UINTN EventIndex;      // 用于 WaitForEvent 的结果

    // 参数检查
    if (result == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    if (MaxCount == 0 || result == NULL) {
    return EFI_INVALID_PARAMETER;
    }
    // 分配临时缓冲区
    Status = gBS->AllocatePool(
        EfiLoaderData,
        sizeof(CHAR16) * (MaxCount+1),
        (VOID **)&TextInputBuffer
    );
    if (EFI_ERROR(Status) || TextInputBuffer == NULL) {
        return EFI_OUT_OF_RESOURCES;
    }

    // 清空缓冲区
    gBS->SetMem(TextInputBuffer, sizeof(CHAR16) * (MaxCount+1), 0);

    // 读取字符循环
    while (InputIndex < MaxCount) {  // 保留空间给终止符
        // 等待按键事件
        Status = gBS->WaitForEvent(1, &gST->ConIn->WaitForKey, &EventIndex);
        if (EFI_ERROR(Status)) {
            break;
        }

        // 读取按键
        Status = gST->ConIn->ReadKeyStroke(gST->ConIn, &Key);
        if (EFI_ERROR(Status)) {
            break;
        }

        // 处理回车键（结束输入）
        if (Key.UnicodeChar == L'\r') {
            break;
        }

        // 处理退格键（删除前一个字符）
        if (Key.UnicodeChar == L'\b') {
            if (InputIndex > 0) {
                InputIndex--;
                TextInputBuffer[InputIndex] = L'\0';
            }
            continue;
        }

        // 只处理可打印字符
        if (Key.UnicodeChar >= L' ') {
            TextInputBuffer[InputIndex++] = Key.UnicodeChar;
        }
    }

    // 确保字符串以 null 结尾
    TextInputBuffer[InputIndex] = L'\0';

    // 复制结果到输出缓冲区
    CHAR8*TransferBuffer;
    Status = gBS->AllocatePool(
        EfiLoaderData,
        sizeof(CHAR8) * (InputIndex + 1) ,
        (VOID **)&TransferBuffer
    );
    for (UINTN i = 0; i < (InputIndex + 1) ; i++)
    {
        TransferBuffer[i]=(CHAR8)(TextInputBuffer[i]&0xFF);
    }
    
    gBS->CopyMem(result, TransferBuffer, (InputIndex + 1) * sizeof(CHAR8));

    // 释放临时缓冲区
    if (TextInputBuffer != NULL) {
        gBS->FreePool(TextInputBuffer);
    }
    if (TransferBuffer != NULL) {
        gBS->FreePool(TransferBuffer);
    }
    return Status;
}

/**
  * @brief 从控制台读取UTF-16字符串输入，直到遇到回车键
  * @param[out] result 指向存储输入结果的缓冲区（调用者需确保缓冲区足够大）
  * @retval EFI_SUCCESS 成功读取输入
  * @retval EFI_INVALID_PARAMETER 参数无效
  * @retval EFI_OUT_OF_RESOURCES 内存分配失败
  * @retval EFI_DEVICE_ERROR 输入设备错误
  */
EFI_STATUS TextInputChar16(IN UINTN MaxCount,OUT CHAR16 *result)
{
    EFI_STATUS Status;
    CHAR16 *TextInputBuffer = NULL;
    EFI_INPUT_KEY Key;
    UINTN InputIndex = 0;  // 用于存储输入位置
    UINTN EventIndex;      // 用于 WaitForEvent 的结果

    // 参数检查
    if (result == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    if (MaxCount == 0 || result == NULL) {
    return EFI_INVALID_PARAMETER;
    }
    // 分配临时缓冲区
    Status = gBS->AllocatePool(
        EfiLoaderData,
        sizeof(CHAR16) * (MaxCount+1),
        (VOID **)&TextInputBuffer
    );
    if (EFI_ERROR(Status) || TextInputBuffer == NULL) {
        return EFI_OUT_OF_RESOURCES;
    }

    // 清空缓冲区
    gBS->SetMem(TextInputBuffer, sizeof(CHAR16) * (MaxCount+1), 0);

    // 读取字符循环
    while (InputIndex < MaxCount) {  // 保留空间给终止符
        // 等待按键事件
        Status = gBS->WaitForEvent(1, &gST->ConIn->WaitForKey, &EventIndex);
        if (EFI_ERROR(Status)) {
            break;
        }

        // 读取按键
        Status = gST->ConIn->ReadKeyStroke(gST->ConIn, &Key);
        if (EFI_ERROR(Status)) {
            break;
        }

        // 处理回车键（结束输入）
        if (Key.UnicodeChar == L'\r') {
            break;
        }

        // 处理退格键（删除前一个字符）
        if (Key.UnicodeChar == L'\b') {
            if (InputIndex > 0) {
                InputIndex--;
                TextInputBuffer[InputIndex] = L'\0';
            }
            continue;
        }

        // 只处理可打印字符
        if (Key.UnicodeChar >= L' ') {
            TextInputBuffer[InputIndex++] = Key.UnicodeChar;
        }
    }

    // 确保字符串以 null 结尾
    TextInputBuffer[InputIndex] = L'\0';
    
    // 复制结果到输出缓冲区
    gBS->CopyMem(result, TextInputBuffer, (InputIndex + 1) * sizeof(CHAR16));

    // 释放临时缓冲区
    if (TextInputBuffer != NULL) {
        gBS->FreePool(TextInputBuffer);
    }

    return Status;
}
CONST CHAR16* GetMemoryTypeString(UINT32 Type) {
    switch (Type) {
        case EfiReservedMemoryType: return L"Reserved";
        case EfiLoaderCode: return L"LoaderCode";
        case EfiLoaderData: return L"LoaderData";
        case EfiBootServicesCode: return L"BootServicesCode";
        case EfiBootServicesData: return L"BootServicesData";
        case EfiRuntimeServicesCode: return L"RuntimeServicesCode";
        case EfiRuntimeServicesData: return L"RuntimeServicesData";
        case EfiConventionalMemory: return L"ConventionalMemory";
        case EfiUnusableMemory: return L"UnusableMemory";
        case EfiACPIReclaimMemory: return L"ACPIReclaimMemory";
        case EfiACPIMemoryNVS: return L"ACPIMemoryNVS";
        case EfiMemoryMappedIO: return L"MemoryMappedIO";
        case EfiMemoryMappedIOPortSpace: return L"MemoryMappedIOPortSpace";
        case EfiPalCode: return L"PalCode";
        case EfiPersistentMemory: return L"PersistentMemory";
        default: return L"Unknown";
    }
}

// 辅助函数：打印内存属性
VOID PrintMemoryAttributes(UINT64 Attribute) {
    if (Attribute & EFI_MEMORY_UC) Print(L"UC ");
    if (Attribute & EFI_MEMORY_WC) Print(L"WC ");
    if (Attribute & EFI_MEMORY_WT) Print(L"WT ");
    if (Attribute & EFI_MEMORY_WB) Print(L"WB ");
    if (Attribute & EFI_MEMORY_UCE) Print(L"UCE ");
    if (Attribute & EFI_MEMORY_WP) Print(L"WP ");
    if (Attribute & EFI_MEMORY_RP) Print(L"RP ");
    if (Attribute & EFI_MEMORY_XP) Print(L"XP ");
    if (Attribute & EFI_MEMORY_RUNTIME) Print(L"RUNTIME ");
}

EFI_STATUS PrintMemMap()
{
        EFI_STATUS Status;
    UINTN MemoryMapSize = 0;
    UINTN MapKey = 0;
    UINTN DescriptorSize = 0;
    UINT32 DescriptorVersion = 0;
    EFI_MEMORY_DESCRIPTOR *MemoryMap = NULL;
    
    // 第一次调用获取所需大小
    Status = gBS->GetMemoryMap(
        &MemoryMapSize, 
        NULL, 
        &MapKey, 
        &DescriptorSize,
        &DescriptorVersion
    );
    if (Status != EFI_BUFFER_TOO_SMALL) {
        Print(L"First GetMemoryMap call failed: %r\n", Status);
        return Status;
    }
    
    // 分配缓冲区（增加额外空间）
    UINTN ExtraSize = 8 * DescriptorSize;
    MemoryMapSize +=ExtraSize;
    Status = gBS->AllocatePages(
        AllocateAnyPages,
        EfiLoaderData,
        EFI_SIZE_TO_PAGES(MemoryMapSize),
        (EFI_PHYSICAL_ADDRESS *)&MemoryMap
    );
    if (EFI_ERROR(Status)) {
        Print(L"AllocatePages failed: %r\n", Status);
        return Status;
    }
    
    // 第二次调用获取实际内存映射
    Status = gBS->GetMemoryMap(
        &MemoryMapSize,
        MemoryMap,
        &MapKey,
        &DescriptorSize,
        &DescriptorVersion
    );
    if (EFI_ERROR(Status)) {
        Print(L"GetMemoryMap failed: %d\n", Status);
        Print(L"Required size: %u, Allocated size: %u\n", 
              MemoryMapSize, (MemoryMapSize + ExtraSize));
        gBS->FreePages((EFI_PHYSICAL_ADDRESS)MemoryMap, 
                      EFI_SIZE_TO_PAGES(MemoryMapSize + ExtraSize));
        return Status;
    }
    
    // 打印内存映射摘要信息
    Print(L"\n========== Memory Map Summary ==========\n");
    Print(L"MapKey: 0x%lx\n", MapKey);
    Print(L"MemoryMapSize: %u bytes\n", MemoryMapSize);
    Print(L"DescriptorSize: %u bytes\n", DescriptorSize);
    Print(L"DescriptorVersion: 0x%x\n", DescriptorVersion);
    
    UINTN DescriptorCount = MemoryMapSize / DescriptorSize;
    Print(L"Total Memory Descriptors: %u\n", DescriptorCount);
    
    // 打印详细内存映射
    Print(L"\n========== Detailed Memory Map ==========\n");
    Print(L"Idx | Type                 | PhysicalStart   | Pages    | Size      | Attributes\n");
    Print(L"----|-----------------------|-----------------|----------|-----------|------------\n");
    
    EFI_MEMORY_DESCRIPTOR* Desc = MemoryMap;
    UINT64 TotalMemory = 0;
    
    for (UINTN i = 0; i < DescriptorCount; i++) {
        // 计算内存区域大小（以MB为单位）
        UINT64 SizeBytes = Desc->NumberOfPages * EFI_PAGE_SIZE;
        UINT64 SizeMB = SizeBytes / (1024 * 1024);
        TotalMemory += SizeBytes;
        
        // 打印当前描述符信息
        Print(L"%3d | %-20s | 0x%012lx | %8lu | %6lu MB | ", 
              i, GetMemoryTypeString(Desc->Type), 
              Desc->PhysicalStart, Desc->NumberOfPages, SizeMB);
        
        // 打印内存属性
        PrintMemoryAttributes(Desc->Attribute);
        Print(L"\n");
        
        // 移动到下一个描述符
        Desc = (EFI_MEMORY_DESCRIPTOR*)((UINT8*)Desc + DescriptorSize);
    }
    
    // 打印总内存统计
    UINT64 TotalGB = TotalMemory / (1024 * 1024 * 1024);
    UINT64 TotalMB = (TotalMemory % (1024 * 1024 * 1024)) / (1024 * 1024);
    Print(L"\nTotal System Memory: %lu GB %lu MB\n", TotalGB, TotalMB);
    
    // 释放内存
   gBS->FreePages((EFI_PHYSICAL_ADDRESS)MemoryMap, EFI_SIZE_TO_PAGES(MemoryMapSize));
    
    return EFI_SUCCESS;
}