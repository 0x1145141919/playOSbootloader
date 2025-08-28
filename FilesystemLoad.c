#include "global.h"
#include "FilesystemLoad.h"

#include <Protocol/LoadedImage.h>
#include <Protocol/DevicePathToText.h>
#include <Protocol/DevicePath.h>
#include <Protocol/DevicePathUtilities.h>
#include <Protocol/BlockIo.h>

/**
 * 获取内核镜像文件
 * 
 * 根据指定的方式（手动或自动）从文件系统中查找并返回内核镜像文件。
 * 如果是手动选择模式，会列出所有可用的磁盘分区供用户选择；
 * 如果是自动选择模式，则从当前加载镜像所在的设备加载内核。
 *
 * @param[in] Manual_or_Auto 选择模式，MANUAL_SELECT表示手动选择，AUTO_SELECT表示自动选择
 *
 * @retval EFI_FILE_PROTOCOL* 成功时返回内核镜像文件句柄，调用者负责关闭
 * @retval NULL               失败时返回NULL
 */
EFI_FILE_PROTOCOL* GetKernelImage(UINT64 Manual_or_Auto) {
    EFI_STATUS Status = EFI_SUCCESS;
    EFI_FILE_PROTOCOL *Root = NULL;
    EFI_FILE_PROTOCOL *KernelImage = NULL;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *SimpleFileSystemForKernelImage = NULL;
    EFI_DEVICE_PATH_TO_TEXT_PROTOCOL *pathwriter = NULL;
    EFI_HANDLE *DisksPartionHandles = NULL;
    UINTN DisksPartionHandleCount = 0;

    // 获取DevicePathToText协议
    Status = gBS->LocateProtocol(
        &gEfiDevicePathToTextProtocolGuid,
        NULL,
        (VOID**)&pathwriter
    );
    if (EFI_ERROR(Status)) {
        Print(L"Error: Failed to locate DevicePathToText protocol (%r)\n", Status);
        return NULL;
    }

    // 手动选择模式：列出所有磁盘分区供用户选择
    if (Manual_or_Auto == MANUAL_SELECT) {
        // 获取所有支持BlockIo协议的句柄
        Status = gBS->LocateHandleBuffer(
            ByProtocol,
            &gEfiBlockIoProtocolGuid,
            NULL,
            &DisksPartionHandleCount,
            &DisksPartionHandles
        );
        if (EFI_ERROR(Status)) {
            Print(L"Error: Failed to locate BlockIo handles (%r)\n", Status);
            return NULL;
        }

        // 遍历所有磁盘分区，显示逻辑分区信息
        for (UINTN i = 0; i < DisksPartionHandleCount; i++) {
            EFI_BLOCK_IO_PROTOCOL *BlockIo = NULL;
            Status = gBS->HandleProtocol(
                DisksPartionHandles[i],
                &gEfiBlockIoProtocolGuid,
                (VOID**)&BlockIo
            );
            if (EFI_ERROR(Status)) {
                Print(L"Warning: Failed to get BlockIo protocol for handle %d (%r)\n", i, Status);
                continue;
            }

            if (BlockIo->Media && BlockIo->Media->LogicalPartition) {
                Print(L"Disk %d: BlockSize=%d, LastBlock=%d\n",
                    i, BlockIo->Media->BlockSize, BlockIo->Media->LastBlock);
                
                EFI_DEVICE_PATH_PROTOCOL *DiskDevicePath = NULL;
                Status = gBS->HandleProtocol(
                    DisksPartionHandles[i],
                    &gEfiDevicePathProtocolGuid,
                    (VOID**)&DiskDevicePath
                );
                if (EFI_ERROR(Status)) {
                    Print(L"Warning: Failed to get DevicePath for handle %d (%r)\n", i, Status);
                    continue;
                }

                CHAR16 *DiskDevicePathText = pathwriter->ConvertDevicePathToText(
                    DiskDevicePath,
                    TRUE,
                    TRUE
                );
                if (DiskDevicePathText != NULL) {
                    Print(L"Disk [%d]DevicePath: %s\n", i, DiskDevicePathText);
                    FreePool(DiskDevicePathText);
                }
            }
        }

        // 用户选择分区
        UINTN SelectedPartion = 0;
        do {
            Print(L"Please select the partition you want to load kernel from (0-%d):\n", 
                  DisksPartionHandleCount-1);
            
            CHAR16 QueryModeInputText[4];
            gBS->SetMem(QueryModeInputText, sizeof(QueryModeInputText), 0);
            Status = TextInputChar16(4, QueryModeInputText);
            if (EFI_ERROR(Status)) {
                Print(L"Error: Failed to get user input (%r)\n", Status);
                goto CLEANUP;
            }

            SelectedPartion = StrDecimalToUintn(QueryModeInputText);
            if (SelectedPartion >= DisksPartionHandleCount) {
                Print(L"Invalid partition number %d\n", SelectedPartion);
            }
        } while (SelectedPartion >= DisksPartionHandleCount);

        // 打开文件系统协议
        Status = gBS->OpenProtocol(
            DisksPartionHandles[SelectedPartion],
            &gEfiSimpleFileSystemProtocolGuid,
            (void**)&SimpleFileSystemForKernelImage,
            ImageHandle,
            NULL,
            EFI_OPEN_PROTOCOL_GET_PROTOCOL
        );
        if (EFI_ERROR(Status)) {
            Print(L"Error: Failed to open SimpleFileSystem protocol (%r)\n", Status);
            goto CLEANUP;
        }
    } 
    // 自动选择模式：从当前加载镜像所在设备加载内核
    else {
        EFI_LOADED_IMAGE_PROTOCOL *OSLoaderImage = NULL;
        Status = gBS->HandleProtocol(
            ImageHandle,
            &gEfiLoadedImageProtocolGuid,
            (VOID**)&OSLoaderImage
        );
        if (EFI_ERROR(Status)) {
            Print(L"Error: LoadedImage protocol failed (%r)\n", Status);
            goto CLEANUP;
        }

        EFI_DEVICE_PATH_PROTOCOL *LoaderDevicePath = NULL;
        Status = gBS->HandleProtocol(
            OSLoaderImage->DeviceHandle,
            &gEfiDevicePathProtocolGuid,
            (VOID**)&LoaderDevicePath
        );
        if (EFI_ERROR(Status)) {
            Print(L"Error: Failed to get DevicePath protocol (%r)\n", Status);
            goto CLEANUP;
        }
        
        CHAR16* OSLoaderDevicePath = pathwriter->ConvertDevicePathToText(
            LoaderDevicePath,
            FALSE,
            FALSE
        );
        if (OSLoaderDevicePath != NULL) {
            Print(L"OSLoader's device is %s\n", OSLoaderDevicePath);
            FreePool(OSLoaderDevicePath);
        }
 
        Status = gBS->OpenProtocol(
            OSLoaderImage->DeviceHandle,
            &gEfiSimpleFileSystemProtocolGuid,
            (VOID**)&SimpleFileSystemForKernelImage,
            ImageHandle,
            NULL,
            EFI_OPEN_PROTOCOL_GET_PROTOCOL
        );
        if (EFI_ERROR(Status)) {
            Print(L"Error: SimpleFileSystem protocol failed (%r)\n", Status);
            goto CLEANUP;
        }
    }

    // 打开卷
    Status = SimpleFileSystemForKernelImage->OpenVolume(
        SimpleFileSystemForKernelImage,
        &Root
    );
    if (EFI_ERROR(Status)) {
        Print(L"Error: OpenVolume failed (%r)\n", Status);
        goto CLEANUP;
    }

    // 尝试打开内核镜像文件
    Status = Root->Open(
        Root,
        &KernelImage,
        L"\\kernel.elf",
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(Status)) {
        Print(L"Error: Failed to open kernel.elf (%r)\n", Status);
        goto CLEANUP;
    }

    Print(L"Kernel Image found!\n");

CLEANUP:
    // 清理资源
    if (DisksPartionHandles != NULL) {
        FreePool(DisksPartionHandles);
    }
    
    // 如果失败，关闭已打开的文件和卷
    if (KernelImage == NULL) {
        if (Root != NULL) {
            Root->Close(Root);
        }
    } else {
        // 成功时只关闭Root，KernelImage由调用者关闭
        if (Root != NULL) {
            Root->Close(Root);
        }
    }

    return KernelImage;
}