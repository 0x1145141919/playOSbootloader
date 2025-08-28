#pragma once
#include "global.h"
void gSTEntryPointsAnalys(EFI_SYSTEM_TABLE *gST);
VOID ParseRsdpTable(EFI_ACPI_6_3_ROOT_SYSTEM_DESCRIPTION_POINTER *Rsdp);