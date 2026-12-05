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

#ifndef _LOG_H_
#define _LOG_H_

#include "efi_system_table.h"
#include "platform_types.h"

STATUS EFI_API LogInitialize(IN CONST EFI_SYSTEM_TABLE *SystemTable);

STATUS LogClearScreen(VOID);

STATUS EFI_API LogString(IN CONST CHAR16 *OutputString);

STATUS EFI_API LogHighlightedString(IN CONST CHAR16 *OutputString);

STATUS EFI_API LogInt(IN CONST CHAR16 *Info, INT64 Value);

STATUS EFI_API LogIntPair(IN CONST CHAR16 *Info, INT64 FirstValue, INT64 SecondValue);

STATUS EFI_API LogHighlightedIntPair(IN CONST CHAR16 *Info, INT64 FirstValue, INT64 SecondValue);

STATUS EFI_API LogHex(IN CONST CHAR16 *Info, UINT64 Value);

STATUS EFI_API LogBuffer(IN CONST UINT8* Buffer, UINT64 BufferSize);

#endif /* _LOG_H_ */
