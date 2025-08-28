#include  "global.h"
#include "Kernelaffairs.h"
#include  <elf.h>
#include <Protocol/SimpleFileSystem.h> // 文件系统协议定义

#include <Guid/FileInfo.h>    
typedef struct {
    Elf64_Ehdr *ehdr;//elf头指针
    Elf64_Shdr*shdr;//节区头表
    Elf64_Phdr*phdr;//程序头表
}TypeForKernelELFInfo;
/**
 * 打印ELF文件的完整元数据（兼容EDK2的Print函数）
 * @param ElfInfo  已加载的ELF信息结构体
 * @param Verbose  是否输出详细字段
 */
VOID PrintElfMetadata(const TypeForKernelELFInfo *ElfInfo, BOOLEAN Verbose) 
{
    // 0. 参数检查
    if (ElfInfo == NULL || ElfInfo->ehdr == NULL) {
        Print(L"[Error] Invalid ELF info pointer\n");
        return;
    }

    Elf64_Ehdr *ehdr = ElfInfo->ehdr;
    Elf64_Phdr *phdr = ElfInfo->phdr;
    Elf64_Shdr *shdr = ElfInfo->shdr;

    // 1. 打印ELF头概览
    Print(L"\n========== ELF Header Summary ==========\n");
    Print(L"  Magic:      %02x %02x %02x %02x\n", 
          ehdr->e_ident[0], ehdr->e_ident[1], ehdr->e_ident[2], ehdr->e_ident[3]);
    
    // 使用条件表达式代替%s
    Print(L"  Class:      %s\n", 
          ehdr->e_ident[EI_CLASS] == ELFCLASS64 ? L"ELF64" : L"Unknown");
    
    // 类型描述转换为宽字符
    CONST CHAR16 *TypeDesc = L"Other";
    if (ehdr->e_type == ET_EXEC) TypeDesc = L"Executable";
    else if (ehdr->e_type == ET_DYN) TypeDesc = L"Shared Object";
    Print(L"  Type:       0x%04x (%s)\n", ehdr->e_type, TypeDesc);
    
    // 机器类型描述
    Print(L"  Machine:    0x%04x (%s)\n", ehdr->e_machine,
          ehdr->e_machine == EM_X86_64 ? L"x86-64" : L"Other");
    
    Print(L"  Entry:      0x%016lx\n", ehdr->e_entry);
    Print(L"  PHDR:       %d entries @ 0x%lx (Size: %d bytes)\n", 
          ehdr->e_phnum, ehdr->e_phoff, ehdr->e_phentsize);
    Print(L"  SHDR:       %d entries @ 0x%lx (Size: %d bytes)\n", 
          ehdr->e_shnum, ehdr->e_shoff, ehdr->e_shentsize);

    // 2. 详细模式：打印完整ELF头（十六进制）
    if (Verbose) {
        Print(L"\n[Verbose] ELF Header Dump (Hex):\n");
        for (UINTN i = 0; i < sizeof(Elf64_Ehdr); i++) {
            Print(L"%02x ", ((UINT8*)ehdr)[i]);
            if ((i + 1) % 16 == 0) Print(L"\n");
        }
        Print(L"\n");
    }

    // 3. 打印程序头表关键信息
    Print(L"\n========== Program Headers ==========\n");
    for (UINTN i = 0; i < ehdr->e_phnum; i++) {
        // 程序头类型描述
        CONST CHAR16 *PTypeDesc = L"OTHER";
        if (phdr[i].p_type == PT_LOAD) PTypeDesc = L"LOAD";
        else if (phdr[i].p_type == PT_DYNAMIC) PTypeDesc = L"DYNAMIC";
        
        Print(L"  [%02d] Type: 0x%08x (%s)\n", i, phdr[i].p_type, PTypeDesc);
        Print(L"       Flags: %c%c%c  Offset: 0x%016lx\n",
              (phdr[i].p_flags & PF_R) ? L'R' : L'-',
              (phdr[i].p_flags & PF_W) ? L'W' : L'-',
              (phdr[i].p_flags & PF_X) ? L'X' : L'-',
              phdr[i].p_offset);
        Print(L"       VAddr: 0x%016lx  MemSz: 0x%016lx\n",
              phdr[i].p_vaddr, phdr[i].p_memsz);
        
        if (Verbose && phdr[i].p_type == PT_LOAD) {
            Print(L"       Align: 0x%lx  FileSz: 0x%lx\n",
                  phdr[i].p_align, phdr[i].p_filesz);
        }
    }

    // 4. 打印节区头表关键信息
    Print(L"\n========== Section Headers ==========\n");
    for (UINTN i = 0; i < ehdr->e_shnum; i++) {
        if (shdr[i].sh_type == SHT_NULL) continue;

        // 安全获取节区名（转换为宽字符）
        CHAR16 SectionName[64] = {0};
        if (ehdr->e_shstrndx != SHN_UNDEF) {
            CONST CHAR8 *ShName = (CHAR8*)((UINTN)ehdr + shdr[ehdr->e_shstrndx].sh_offset + shdr[i].sh_name);
            for (UINTN j = 0; j < ARRAY_SIZE(SectionName)-1 && ShName[j] != 0; j++) {
                SectionName[j] = ShName[j];
            }
        } else {
            StrCpyS(SectionName, ARRAY_SIZE(SectionName), L"<no-name>");
        }
        
        Print(L"  [%02d] %-12s  Type: 0x%08x\n", i, SectionName, shdr[i].sh_type);
        Print(L"       Addr: 0x%016lx  Offset: 0x%016lx\n",
              shdr[i].sh_addr, shdr[i].sh_offset);
        Print(L"       Size: 0x%016lx  Flags: %c%c%c\n",
              shdr[i].sh_size,
              (shdr[i].sh_flags & SHF_ALLOC) ? L'A' : L'-',
              (shdr[i].sh_flags & SHF_WRITE) ? L'W' : L'-',
              (shdr[i].sh_flags & SHF_EXECINSTR) ? L'X' : L'-');
    }
}
//接下来写一个加载内核elf的函数，输入是TypeForKernelELFInfo的指针
EFI_STATUS LoadKernelOnlyForStatic(TypeForKernelELFInfo*KernelELFInfo,EFI_FILE_PROTOCOL*KernelImage)
{ 
    EFI_STATUS Status;
    UINT16 NumOfProgramHeaders=KernelELFInfo->ehdr->e_phnum;
    Elf64_Phdr*ProgramHeaders=KernelELFInfo->phdr;
    for(UINT16 i=0;i<NumOfProgramHeaders;i++)
    { 
        if(ProgramHeaders[i].p_type==PT_LOAD)
        { 
           EFI_PHYSICAL_ADDRESS DestinationAddress=ProgramHeaders[i].p_paddr;
            Print(L"in %u\n",i);
           Status=gBS->AllocatePages(
            AllocateAddress,
             (ProgramHeaders[i].p_flags & PF_X) ? EfiLoaderCode : EfiLoaderData,
            EFI_SIZE_TO_PAGES(ProgramHeaders[i].p_memsz),
            &DestinationAddress
            );
            if(EFI_ERROR(Status))
            {   
            Print(L"[Error] AllocatePages failed: %r\n",Status);
            return Status;
            }
            gBS->SetMem((void*)DestinationAddress,ProgramHeaders[i].p_memsz,0);
            Status=KernelImage->SetPosition(KernelImage,ProgramHeaders[i].p_offset);
            if (EFI_ERROR(Status)){
                Print(L"[Error] SetPosition failed: %r\n",Status);
                return Status;
            }
            UINTN Size=ProgramHeaders[i].p_filesz;
            Status=KernelImage->Read(KernelImage,&Size,(void*)DestinationAddress);
            if (EFI_ERROR(Status)){
                Print(L"[Error] Read failed: %r\n",Status);
                return Status;
            }
            
        
        }
    }
    return EFI_SUCCESS;
}
EFI_STATUS GetFileSize(EFI_FILE_PROTOCOL *File, UINT64 *FileSize) {
    EFI_FILE_INFO *FileInfo;
    UINTN InfoSize = 0;
    
    // 第一次调用获取所需缓冲区大小
    EFI_STATUS Status = File->GetInfo(
        File,
        &gEfiFileInfoGuid,
        &InfoSize,
        NULL
    );
    
    if (Status != EFI_BUFFER_TOO_SMALL) {
        return Status;
    }
    
    // 分配缓冲区
    FileInfo = AllocatePool(InfoSize);
    if (FileInfo == NULL) {
        return EFI_OUT_OF_RESOURCES;
    }
    
    // 第二次调用获取实际信息
    Status = File->GetInfo(
        File,
        &gEfiFileInfoGuid,
        &InfoSize,
        FileInfo
    ); 
    
    if (!EFI_ERROR(Status)) {
        *FileSize = FileInfo->FileSize;
    }
    
    FreePool(FileInfo);
    return Status;
}

EFI_STATUS ElfHeaderCheck(Elf64_Ehdr* KernelElfHead, UINTN FileSize) {

    BOOLEAN IsHeaderValid = TRUE;

    // 0. 检查空指针
    if (KernelElfHead == NULL) {
        Print(L"[Error] Null ELF header pointer\n");
        return EFI_INVALID_PARAMETER;
    }

    // 1. 分项校验并记录错误
if (KernelElfHead->e_ident[EI_MAG0] != ELFMAG0 ||
    KernelElfHead->e_ident[EI_MAG1] != ELFMAG1 ||
    KernelElfHead->e_ident[EI_MAG2] != ELFMAG2 ||
    KernelElfHead->e_ident[EI_MAG3] != ELFMAG3) {
    Print(L"[Error] Invalid ELF magic\n");
    IsHeaderValid = FALSE;
}
    if (KernelElfHead->e_ident[EI_CLASS] != ELFCLASS64) {
        Print(L"[Error] Not 64-bit ELF (Class=0x%02x)\n", KernelElfHead->e_ident[EI_CLASS]);
        IsHeaderValid = FALSE;
    }

    if (KernelElfHead->e_ident[EI_DATA] != ELFDATA2LSB) {
        Print(L"[Error] Unsupported byte order (Big-Endian)\n");
        IsHeaderValid = FALSE;
    }

    if (KernelElfHead->e_version != EV_CURRENT) {
        Print(L"[Error] Unsupported ELF version (Version=0x%08x)\n", KernelElfHead->e_version);
        IsHeaderValid = FALSE;
    }

    if (KernelElfHead->e_machine != EM_X86_64) {
        Print(L"[Error] Unsupported architecture (Machine=0x%04x)\n", KernelElfHead->e_machine);
        IsHeaderValid = FALSE;
    }

    if (KernelElfHead->e_type != ET_EXEC && KernelElfHead->e_type != ET_DYN) {
        Print(L"[Error] Invalid ELF type (Type=0x%04x)\n", KernelElfHead->e_type);
        IsHeaderValid = FALSE;
    }

    if (KernelElfHead->e_ehsize != sizeof(Elf64_Ehdr)) {
        Print(L"[Error] Corrupted header size (Size=0x%04x)\n", KernelElfHead->e_ehsize);
        IsHeaderValid = FALSE;
    }

    // 2. 若校验失败，打印完整ELF头（十六进制）
    if (!IsHeaderValid) {
        Print(L"\n[Debug] Dump ELF Header (Hex):\n");
        for (UINTN i = 0; i < sizeof(Elf64_Ehdr); i++) {
            Print(L"%02x ", ((UINT8*)KernelElfHead)[i]);
            if ((i + 1) % 16 == 0) Print(L"\n"); // 每16字节换行
        }
        Print(L"\n"); 

        // 3. 统一返回错误
        return EFI_LOAD_ERROR;
    }

    // 4. 额外检查：程序头/节区头偏移是否合法
    if (KernelElfHead->e_phoff >= FileSize || KernelElfHead->e_shoff >= FileSize) {
        Print(L"[Error] Invalid header offset (phoff=0x%lx, shoff=0x%lx)\n",
              KernelElfHead->e_phoff, KernelElfHead->e_shoff);
        return EFI_LOAD_ERROR;
    }

    return EFI_SUCCESS;
}
EFI_STATUS LoadKernel(
    EFI_FILE_PROTOCOL* KernelImage,
    EFI_PHYSICAL_ADDRESS* KernelEntryPoint
)
{
    EFI_STATUS Status = EFI_SUCCESS;
    TypeForKernelELFInfo KernelELFInfo = {0};
    UINT64 FileOffset = 0;
    UINT64 FileSize = 0;
    UINTN ReadSize = 0;  // 新增变量用于Read调用
// 2. 获取文件大小
    Status = GetFileSize(KernelImage, &FileSize);
    if (EFI_ERROR(Status)) {
        Print(L"GetFileSize Failed! Status=%r\n", Status);
        goto FREE_EHDR;
    }
    Print(L"FileSize=%lld\n", FileSize);
    // 1. 分配并读取ELF头
    Status = gBS->AllocatePool(EfiLoaderData, sizeof(Elf64_Ehdr), (VOID**)&KernelELFInfo.ehdr);
    if (EFI_ERROR(Status)) {
        Print(L"AllocatePool Failed for elf head! Status=%r\n", Status);
        return Status;
    }

    // 修正Read调用
    ReadSize = sizeof(Elf64_Ehdr);
    Status = KernelImage->SetPosition(KernelImage, FileOffset);
    if (EFI_ERROR(Status)) {
        Print(L"SetPosition Failed for elf head! Status=%r\n", Status);
        goto FREE_EHDR;
    }
    
    Status = KernelImage->Read(KernelImage, &ReadSize, KernelELFInfo.ehdr);  // 关键修改
    if (EFI_ERROR(Status) || ReadSize != sizeof(Elf64_Ehdr)) {
        Print(L"Read Failed for elf head! Status=%r, ReadSize=%d\n", Status, ReadSize);
        goto FREE_EHDR;
    }

    

    // 3. 校验ELF头
    Status = ElfHeaderCheck(KernelELFInfo.ehdr, FileSize);
    if (EFI_ERROR(Status)) {
        goto FREE_EHDR;
    }

    // 4. 分配并读取程序头表
    ReadSize = KernelELFInfo.ehdr->e_phentsize * KernelELFInfo.ehdr->e_phnum;
    Status = gBS->AllocatePool(EfiLoaderData, ReadSize, (VOID**)&KernelELFInfo.phdr);
    if (EFI_ERROR(Status)) {
        Print(L"AllocatePool Failed for program header! Status=%r\n", Status);
        goto FREE_EHDR;
    }

    Status = KernelImage->SetPosition(KernelImage, KernelELFInfo.ehdr->e_phoff);
    if (EFI_ERROR(Status)) {
        Print(L"SetPosition Failed for program header! Status=%r\n", Status);
        goto FREE_PHDR;
    }

    Status = KernelImage->Read(KernelImage, &ReadSize, KernelELFInfo.phdr);  // 关键修改
    if (EFI_ERROR(Status)) {
        Print(L"Read Failed for program header! Status=%r\n", Status);
        goto FREE_PHDR;
    }

    // 5. 分配并读取节区头表
    ReadSize = KernelELFInfo.ehdr->e_shentsize * KernelELFInfo.ehdr->e_shnum;
    Status = gBS->AllocatePool(EfiLoaderData, ReadSize, (VOID**)&KernelELFInfo.shdr);
    if (EFI_ERROR(Status)) {
        Print(L"AllocatePool Failed for section header! Status=%r\n", Status);
        goto FREE_PHDR;
    }

    Status = KernelImage->SetPosition(KernelImage, KernelELFInfo.ehdr->e_shoff);
    if (EFI_ERROR(Status)) {
        Print(L"SetPosition Failed for section header! Status=%r\n", Status);
        goto FREE_SHDR;
    }

    Status = KernelImage->Read(KernelImage, &ReadSize, KernelELFInfo.shdr);  // 关键修改
    if (EFI_ERROR(Status)) {
        Print(L"Read Failed for section header! Status=%r\n", Status);
        goto FREE_SHDR;
    }

    // 6. 打印ELF元数据
    //PrintElfMetadata(&KernelELFInfo, TRUE);
    Status=LoadKernelOnlyForStatic(&KernelELFInfo,KernelImage);
    // 7. 设置内核入口点
    *KernelEntryPoint = KernelELFInfo.ehdr->e_entry;
    Status = EFI_SUCCESS;

FREE_SHDR:
    if (KernelELFInfo.shdr) gBS->FreePool(KernelELFInfo.shdr);
FREE_PHDR:
    if (KernelELFInfo.phdr) gBS->FreePool(KernelELFInfo.phdr);
FREE_EHDR:
    if (KernelELFInfo.ehdr) gBS->FreePool(KernelELFInfo.ehdr);
    return Status;
}
