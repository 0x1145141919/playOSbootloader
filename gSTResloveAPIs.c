#include "global.h"
#include "gSTResloveAPIs.h"
#include  "error.h"
#include "Guid/Acpi.h"
#define OUT_API
#define In_API
#define DEBUG_DRAWING_FUNCTIONS
#define OS_SUCCESS      0  
#ifdef DEBUG_DRAWING_FUNCTIONS
  #define DRAW_DEBUG_PRINT(PrintString) Print(PrintString)
  #define DRAW_DEBUG_PRINT_PARAMS(PrintString, ...) Print(PrintString, __VA_ARGS__)
#else
  #define DRAW_DEBUG_PRINT(PrintString)
  #define DRAW_DEBUG_PRINT_PARAMS(PrintString, ...)
#endif
typedef struct __attribute__((packed)){
    EFI_ACPI_DESCRIPTION_HEADER Header;  // 标准ACPI表头
    UINT64 Entry[];                     // 64位表指针数组
} EFI_ACPI_6_3_XSDT;
int XSDTAnalyze(EFI_ACPI_6_3_XSDT*Xsdt);
 /**
 * @brief 解析ACPI表头结构
 * @param header 指向EFI_ACPI_DESCRIPTION_HEADER的指针
 * @return 成功返回0，失败返回错误码
 */
int ACPIAnalyse(EFI_ACPI_DESCRIPTION_HEADER* header) {
    // 参数验证
    if (header == NULL) {
        DRAW_DEBUG_PRINT(L"  ! Invalid ACPI header pointer (NULL)\n");
        return -1;
    }
    int Status = 0;
    // 内存有效性验证（示例：检查是否在合法内存范围内）

    // 基础字段解析
    Print(L"  ACPI Header @ 0x%p:\n", header);
    Print(L"  ├─ Signature: %.4a (0x%08x)\n", 
          &header->Signature, 
          *(UINT32*)&header->Signature);
    
    // 长度验证
    if (header->Length < sizeof(EFI_ACPI_DESCRIPTION_HEADER)) {
        Print(L"  ├─ ! INVALID Length: %u (Min %u required)\n",
              header->Length,
              sizeof(EFI_ACPI_DESCRIPTION_HEADER));
        return -3;
    } else {
        Print(L"  ├─ Length: 0x%08x (%u bytes)\n", 
              header->Length, 
              header->Length);
    }

    // 校验和验证
    UINT8 sum = 0;
    for (UINTN i = 0; i < header->Length; i++) {
        sum += *((UINT8*)header + i);
    }
    Print(L"  ├─ Checksum: %s\n", (sum == 0) ? L"Valid" : L"Invalid");

    // 标准字段输出
    Print(L"  ├─ Revision: %d\n", header->Revision);
    Print(L"  ├─ OEMID: %.6a\n", header->OemId);
    Print(L"  ├─ OEM Table ID: %.8a\n", (UINT8*)&header->OemTableId);
    Print(L"  ├─ OEM Revision: 0x%08x\n", header->OemRevision);
    Print(L"  ├─ Creator ID: %.4a\n", (UINT8*)&header->CreatorId);
    Print(L"  └─ Creator Revision: 0x%08x\n", header->CreatorRevision);
    //尝试根据Signature调用其它函数进一步解析
    switch (header->Signature)
    {
   case  0x43495041:  //APIC
break ;
case  0x54524542:  //BERT
break ;
case  0x54524742:  //BGRT
break ;
case  0x4c454343:  //CCEL
break ;
case  0x50455043:  //CPEP
break ;
case  0x54445344:  //DSDT
break ;
case  0x54444345:  //ECDT
break ;
case  0x4a4e4945:  //EINJ
break ;
case  0x54535245:  //ERST
break ;
case  0x50434146:  //FACP
break ;
case  0x53434146:  //FACS
break ;
case  0x54445447:  //GTDT
break ;
case  0x54534548:  //HEST
break ;
case  0x4746434d:  //MCFG
break ;
case  0x4353494d:  //MISC
break ;
case  0x5443534d:  //MSCT
break ;
case  0x5453504d:  //MPST
break ;
case  0x5449464e:  //NFIT
break ;
case  0x54434350:  //PCCT
break ;
case  0x54414850:  //PHAT
break ;
case  0x54544d50:  //PMTT
break ;
case  0x54545050:  //PPTT
break ;
case  0x54445350:  //PSDT
break ;
case  0x46534152:  //RASF
break ;
case  0x32534152:  //RAS2
break ;
case  0x54445352:  //RSDT
break ;
case  0x54534253:  //SBST
break ;
case  0x54494c53:  //SLIT
break ;
case  0x54415253:  //SRAT
break ;
case  0x54445353:  //SSDT
break ;
case  0x4c4b5653:  //SVKL
break ;
case  0x54445358:  //XSDT
Status=XSDTAnalyze((EFI_ACPI_6_3_XSDT*)header);
if (Status!=OS_SUCCESS)
{
    DRAW_DEBUG_PRINT(L"XSDT Analyze Failed!\n");
    return Status;
}

break ;
case  0x32474244:  //DBG2
break ;
case  0x50474244:  //DBGP
break ;
case  0x54445046:  //FPDT
break ;
case  0x54455048:  //HPET
break ;
case  0x324d5054:  //TPM2
break ;
case  0x49464555:  //UEFI
break ;


    
    default:
        break;
    }
    

    // 版本特性检测
    if (header->Revision >= 3) {
        Print(L"  ! ACPI 6.3+ features available\n");
    }

    return 0;
}
void gSTEntryPointsAnalys(EFI_SYSTEM_TABLE *gST) {
    Print(L"gST address: 0x%p\n", gST);
    UINT32 NumOfEntries = gST->NumberOfTableEntries;
    EFI_CONFIGURATION_TABLE* CFGT = gST->ConfigurationTable;
    
    for (UINTN i = 0; i < NumOfEntries; i++) {
        Print(L"\n[%d] Table Guid: %g ", i, &CFGT[i].VendorGuid);
        Print(L"Address: 0x%p\n", CFGT[i].VendorTable);
        
        if (CFGT[i].VendorTable != NULL) {
            UINT8* VendorTableBase = (UINT8*)CFGT[i].VendorTable;
            
            // 打印前64字节原始数据（16字节/行）
            Print(L"  First 64 bytes (Hex + ASCII):\n");
            for (UINTN offset = 0; offset < 64; offset += 16) {
                // 打印偏移量
                Print(L"    %04X: ", offset);
                
                // 打印十六进制数据（使用%02X确保两位显示）
                for (UINTN j = 0; j < 16; j++) {
                    if (offset + j < 64) {
                        Print(L"%02X ", VendorTableBase[offset + j]);
                    } else {
                        Print(L"   "); // 对齐填充
                    }
                }
                
                // 打印ASCII字符（可打印字符显示，不可打印显示为'.'）
                Print(L" ");
                for (UINTN j = 0; j < 16; j++) {
                    if (offset + j < 64) {
                        CHAR8 c = VendorTableBase[offset + j];
                        Print(L"%c", (c >= 0x20 && c <= 0x7E) ? c : '.');
                    }
                }
                Print(L"\n");
            }
            //Print(L" :\n" );
            // 尝试识别ACPI表
            //Print(L"  CFGT[i].VendorGuid:%g\n",CFGT[i].VendorGuid);
            //Print(L"  gEfiAcpi20TableGuid:%g\n",gEfiAcpi20TableGuid);
          if (CompareGuid(&CFGT[i].VendorGuid, &gEfiAcpi20TableGuid)) {
                EFI_ACPI_6_3_ROOT_SYSTEM_DESCRIPTION_POINTER*RSDP=\
                (EFI_ACPI_6_3_ROOT_SYSTEM_DESCRIPTION_POINTER*)CFGT[i].VendorTable;
                Print(L" pre prase:\n" );
                ParseRsdpTable(RSDP);
            Print(L" post prase:\n" );
        } else {
            Print(L"  VendorTable is NULL\n");
        }
    }
}
}
UINT8 CalculateChecksum(UINT8 *Buffer, UINTN Length) {
    UINT8 Sum = 0;
    for (UINTN i = 0; i < Length; i++) {
        Sum += Buffer[i];
        //Print(L"i=%d\n",i);
    }
    return Sum;
}
VOID ParseRsdpTable(EFI_ACPI_6_3_ROOT_SYSTEM_DESCRIPTION_POINTER *Rsdp) {
    // 签名验证
   /* if (AsciiStrCmp(Rsdp->Signature, "RSD PTR ") != 0) {
        Print(L"ERROR: Invalid RSDP signature (%.8a)\n", Rsdp->Signature);
        return;
    }*/

    // 校验和验证
    BOOLEAN isChecksumValid = (CalculateChecksum((UINT8*)Rsdp, 20) == 0);
    BOOLEAN isExtChecksumValid = (Rsdp->Revision >= 2) ? 
                                 (CalculateChecksum((UINT8*)Rsdp, (UINT32)Rsdp->Length) == 0) : TRUE;

    // 完整表头输出
    Print(L"  RSDP @ 0x%p\n", Rsdp);
    Print(L"  ├─ Signature: %.8a\n", (CHAR8*)&Rsdp->Signature);
    Print(L"  ├─ OEM ID: %.6a\n", Rsdp->OemId);
    Print(L"  ├─ Revision: %d\n", Rsdp->Revision);
    
    // 动态字段处理
    if (Rsdp->Revision == 0) {
        Print(L"  ├─ RSDT Address: 0x%08x\n", Rsdp->RsdtAddress);
    } else {
        Print(L"  ├─ XSDT Address: 0x%016lx\n", Rsdp->XsdtAddress);
        Print(L"  ├─ Length: %u bytes\n", Rsdp->Length);
    }
    
    Print(L"  └─ Checksum: %a/%a\n", 
          isChecksumValid ? "Valid" : "Invalid",
          isExtChecksumValid ? "Valid" : "Invalid");
    
    // 版本兼容性处理
    if (Rsdp->Revision >= 3) {
        Print(L"  ! ACPI 6.3+ features detected\n");
    }
    int Status = 0;
    Status=ACPIAnalyse((EFI_ACPI_DESCRIPTION_HEADER*)Rsdp->XsdtAddress);
    if (Status !=0)
    {
      DRAW_DEBUG_PRINT(L"  ! ACPI 6.3+ features detected\n");
      return ;
    }
    
}
int XSDTAnalyze(EFI_ACPI_6_3_XSDT*Xsdt)
{
  EFI_ACPI_DESCRIPTION_HEADER*Header = (EFI_ACPI_DESCRIPTION_HEADER*)Xsdt;
  int Status = OS_SUCCESS;


  if (Status!=OS_SUCCESS)
  {
    DRAW_DEBUG_PRINT(L"  Head Analyse fail\n");
    return Status;
  }
  Print(L"  XSDT Length:%u,size of head %d\n",Header->Length,sizeof(EFI_ACPI_DESCRIPTION_HEADER));
  int numofentry = (Header->Length - sizeof(EFI_ACPI_DESCRIPTION_HEADER))/sizeof(UINT64);
  Print(L"  Num of entry in XSDT: %d\n",numofentry);
  for (int i = 0; i < numofentry; i++)
  {
    
    

    Print(L"  Entry %d content address %p\n",i,Xsdt->Entry[i]);
Status = ACPIAnalyse((EFI_ACPI_DESCRIPTION_HEADER*)(Xsdt->Entry[i]));
    if (Status!=OS_SUCCESS)
    {
      DRAW_DEBUG_PRINT(L"  Entry Analyse fail\n");  
    }
  }
  return OS_SUCCESS;
}