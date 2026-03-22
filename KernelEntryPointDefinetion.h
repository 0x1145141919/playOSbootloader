
#pragma once
#include <stdint.h>
#include <Uefi.h>
typedef struct {
    UINT32     Type;          // 4字节
    uint32_t ReservedA;
    
    EFI_PHYSICAL_ADDRESS  PhysicalStart;  // 8字节
    EFI_VIRTUAL_ADDRESS   VirtualStart;   // 8字节
    UINT64                NumberOfPages;  // 8字节
    UINT64                Attribute;      // 8字节
    UINT64                ReservedB;      // 8字节
} EFI_MEMORY_DESCRIPTORX64;
#include "VideoDriver.h"

#define PASS_THROUGH_DEVICE_GRAPHICS_INFO 0x0001

struct pass_through_device_info {
    uint16_t device_info;
    void* specify_data;
};
typedef struct {
    uint64_t signature;          // 标识符，例如 'BOOTINFO'
    uint32_t total_size;         // 整个数据结构的总大小
    uint32_t total_pages_count; // 包含内存映射和加载文件等信息所占用的总页数
    uint16_t version;            // 结构版本

    uint64_t loaded_file_count;     // 加载的文件数量
    struct loaded_file_entry* loaded_files; // 加载的文件列表指针
    // 各字段的大小
    uint16_t memory_map_entry_count;
    uint16_t memory_map_entry_size;
    uint32_t memory_map_size;
    uint64_t memory_map_version;
    EFI_MEMORY_DESCRIPTORX64* memory_map_ptr;

    uint64_t pass_through_device_info_count;
    struct pass_through_device_info* pass_through_devices; // 传递到内核的设备的数组
    
    EFI_SYSTEM_TABLE* gST_ptr;
    char parameter_area[512]; // 预留的参数区域，可以根据需要调整大小
    uint64_t flags;
    uint64_t checksum;           // 可选的数据校验
} BootInfoHeader;
int (*kernel_start)(BootInfoHeader* header);
