#include "global.h"
#include "FilesystemLoad.h"
#include "Kernelaffairs.h"
#include "Protocol/SimpleFileSystem.h"
#include <Protocol/LoadedImage.h>
#include <Protocol/DevicePathToText.h>
#include <Protocol/DevicePath.h>
#include <Protocol/DevicePathUtilities.h>
#include <Guid/FileInfo.h> 
#include <Protocol/BlockIo.h>
#include <elf.h>
struct symbol_entry {
    UINT64 address;
    char name[119];
    UINT8 type;
};
UINT64 Ksymbols_phyaddress;
UINT32 Ksymbols_entry_size;
UINT32 Ksymbols_entry_count;
EFI_PHYSICAL_ADDRESS LastLoadedElfEntryPoint;
extern EFI_STATUS GetFileSize(EFI_FILE_PROTOCOL *File, UINT64 *FileSize);
static VOID
InitLoadedFileEntry(
    struct loaded_file_entry *Entry,
    UINT16 FileType
)
{
    gBS->SetMem(Entry, sizeof(*Entry), 0);
    Entry->file_type = FileType;
}

static VOID
CopyPathToLoadedFileEntryName(
    CHAR16 *FilePath,
    struct loaded_file_entry *Entry
)
{
    UINTN Index;

    if (FilePath == NULL) {
        return;
    }

    for (Index = 0; Index < sizeof(Entry->file_name) - 1 && FilePath[Index] != L'\0'; Index++) {
        Entry->file_name[Index] = (FilePath[Index] <= 0x7f) ? (CHAR8)FilePath[Index] : '?';
    }

    Entry->file_name[Index] = '\0';
}

static EFI_STATUS
OpenImageRootVolume(
    EFI_FILE_PROTOCOL **Root
)
{
    EFI_STATUS Status;
    EFI_LOADED_IMAGE_PROTOCOL *LoadedImage;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *SimpleFileSystem;

    if (Root == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    *Root = NULL;

    Status = gBS->HandleProtocol(
        ImageHandle,
        &gEfiLoadedImageProtocolGuid,
        (VOID **)&LoadedImage
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = gBS->OpenProtocol(
        LoadedImage->DeviceHandle,
        &gEfiSimpleFileSystemProtocolGuid,
        (VOID **)&SimpleFileSystem,
        ImageHandle,
        NULL,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }

    return SimpleFileSystem->OpenVolume(SimpleFileSystem, Root);
}

static EFI_STATUS
ReadFileIntoPages(
    EFI_FILE_PROTOCOL *File,
    UINT64 FileSize,
    VOID **RawData
)
{
    EFI_STATUS Status;
    EFI_PHYSICAL_ADDRESS BufferAddress;
    UINTN ReadSize;

    if (File == NULL || RawData == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    *RawData = NULL;

    if (FileSize == 0) {
        return EFI_SUCCESS;
    }

    BufferAddress = 0;
    Status = gBS->AllocatePages(
        AllocateAnyPages,
        EfiLoaderData,
        EFI_SIZE_TO_PAGES(FileSize),
        &BufferAddress
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }

    gBS->SetMem((VOID *)(UINTN)BufferAddress, (UINTN)FileSize, 0);

    Status = File->SetPosition(File, 0);
    if (EFI_ERROR(Status)) {
        gBS->FreePages(BufferAddress, EFI_SIZE_TO_PAGES(FileSize));
        return Status;
    }

    ReadSize = (UINTN)FileSize;
    Status = File->Read(File, &ReadSize, (VOID *)(UINTN)BufferAddress);
    if (EFI_ERROR(Status) || ReadSize != (UINTN)FileSize) {
        gBS->FreePages(BufferAddress, EFI_SIZE_TO_PAGES(FileSize));
        return EFI_ERROR(Status) ? Status : EFI_DEVICE_ERROR;
    }

    *RawData = (VOID *)(UINTN)BufferAddress;
    return EFI_SUCCESS;
}

struct loaded_file_entry load_file_in_image_filesystem(
  CHAR16* FilePath,
  UINT16 FileType,
  EFI_STATUS *Status
)
{
    EFI_STATUS LocalStatus;
    EFI_FILE_PROTOCOL *Root;
    EFI_FILE_PROTOCOL *File;
    EFI_PHYSICAL_ADDRESS KernelEntry;
    UINT64 FileSize;
    struct loaded_file_entry Entry;

    InitLoadedFileEntry(&Entry, FileType);
    CopyPathToLoadedFileEntryName(FilePath, &Entry);

    if (Status == NULL) {
        return Entry;
    }

    if (FilePath == NULL) {
        *Status = EFI_INVALID_PARAMETER;
        return Entry;
    }

    Root = NULL;
    File = NULL;
    KernelEntry = 0;
    FileSize = 0;

    LocalStatus = OpenImageRootVolume(&Root);
    if (EFI_ERROR(LocalStatus)) {
        *Status = LocalStatus;
        return Entry;
    }

    LocalStatus = Root->Open(
        Root,
        &File,
        FilePath,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(LocalStatus)) {
        *Status = LocalStatus;
        Root->Close(Root);
        return Entry;
    }

    LocalStatus = GetFileSize(File, &FileSize);
    if (EFI_ERROR(LocalStatus)) {
        goto CLEANUP;
    }
    Entry.file_size = (uint64_t)FileSize;

    switch (FileType) {
    case LOADED_FILE_ENTRY_TYPE_ELF_REAL_LOAD:
        LocalStatus = LoadKernel(File, &KernelEntry);
        if (!EFI_ERROR(LocalStatus)) {
            LastLoadedElfEntryPoint = KernelEntry;
        }
        Entry.raw_data = NULL;
        break;

    case LOADED_FILE_ENTRY_TYPE_BINARY:
        LocalStatus = ReadFileIntoPages(File, Entry.file_size, &Entry.raw_data);
        break;

    case LOADED_FILE_ENTRY_TYPE_ELF_NO_LOAD:
        LocalStatus = ReadFileIntoPages(File, Entry.file_size, &Entry.raw_data);
        if (EFI_ERROR(LocalStatus)) {
            break;
        }

        if (Entry.file_size < sizeof(Elf64_Ehdr)) {
            LocalStatus = EFI_LOAD_ERROR;
            break;
        }

        LocalStatus = ElfHeaderCheck((Elf64_Ehdr *)Entry.raw_data, (UINTN)Entry.file_size);
        if (EFI_ERROR(LocalStatus) && Entry.raw_data != NULL) {
            gBS->FreePages(
                (EFI_PHYSICAL_ADDRESS)(UINTN)Entry.raw_data,
                EFI_SIZE_TO_PAGES(Entry.file_size)
            );
            Entry.raw_data = NULL;
        }
        break;

    default:
        LocalStatus = EFI_UNSUPPORTED;
        break;
    }

CLEANUP:
    if (File != NULL) {
        File->Close(File);
    }
    if (Root != NULL) {
        Root->Close(Root);
    }

    *Status = LocalStatus;
    return Entry;
}
