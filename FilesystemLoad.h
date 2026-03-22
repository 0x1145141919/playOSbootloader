#define AUTO_SELECT 10
#define MANUAL_SELECT 11
#include <Library/DevicePathLib.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/DevicePathToText.h>
#include <stdint.h>
extern UINT64 Ksymbols_phyaddress;
extern UINT32 Ksymbols_entry_size;
extern UINT32 Ksymbols_entry_count;
extern EFI_PHYSICAL_ADDRESS LastLoadedElfEntryPoint;
#define LOADED_FILE_ENTRY_TYPE_ELF_REAL_LOAD 0x01
#define LOADED_FILE_ENTRY_TYPE_BINARY 0x02
#define LOADED_FILE_ENTRY_TYPE_ELF_NO_LOAD 0x03//不加载的elf文件，内核主体
struct loaded_file_entry {
    char file_name[256];//文件系统路径
    uint64_t file_size; //文件大小
    uint16_t file_type;//file_type文件类型，是elf可执行文件还是裸二进制普通文件
    void* raw_data; //文件内容的原始指针，loader负责加载到内存中，内核负责解析,LOADED_FILE_ENTRY_TYPE_ELF_REAL_LOAD这里是nullptr(是按图索骥不是连续地址)
};
struct loaded_file_entry load_file_in_image_filesystem(
  CHAR16* FilePath,
  UINT16 FileType,
  EFI_STATUS *Status
);
