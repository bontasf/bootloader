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

#include "efi_system_table.h"
#include "log.h"
#include "efi_status_defines.h"
#include "kernel_loader.h"

EFI_STATUS EFI_API EfiMain(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS Status = KernelLoaderInit(SystemTable, ImageHandle);

    if (EFI_SUCCESS == Status)
    {
        Status = KernelLoaderLoadKernel();
    }

    ASM("cli");
    while (1)
    {
        ASM("hlt");
    }

    return Status;
}
