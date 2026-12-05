/*
 * Copyright (C) 2024 Sebastiano-Florin Bonta
 *
 * This file is part of BontaOS.
 *
 * BontaOS is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * BontaOS is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with BontaOS.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "acpi2.h"
#include "utils.h"

#define EFI_ACPI_20_TABLE_GUID                             \
    {                                                      \
        0x8868e871, 0xe4f1, 0x11d3,                        \
        {                                                  \
            0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 \
        }                                                  \
    }

STATUS LocateAcpi2Table(IN CONST EFI_SYSTEM_TABLE* SystemTable, OUT UINT64* RootSystemDescriptionPointer)
{
    for (UINT64 i = 0; i < SystemTable->NumberOfTableEntries ; ++i)
    {
        EFI_GUID Acpi2Guid = EFI_ACPI_20_TABLE_GUID;
        if (0 == MemoryCompare(&SystemTable->ConfigurationTable[i].VendorGuid, &Acpi2Guid, sizeof(Acpi2Guid)))
        {
            *RootSystemDescriptionPointer = (UINT64)SystemTable->ConfigurationTable[i].VendorTable;
            return E_OK;
        }
    }

    return E_NOT_OK;
}
