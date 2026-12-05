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

#ifndef _EFI_LOAD_IMAGE_H_
#define _EFI_LOAD_IMAGE_H_

#include "efi_types.h"

typedef EFI_STATUS(EFI_API *EFI_LOAD_IMAGE)(
    IN BOOLEAN BootPolicy,
    IN EFI_HANDLE ParentImageHandle,
    IN OPTIONAL EFI_DEVICE_PATH_PROTOCOL *DevicePath,
    IN OPTIONAL VOID *SourceBuffer,
    IN UINTN SourceSize,
    OUT EFI_HANDLE *ImageHandle);

#endif /* _EFI_LOAD_IMAGE_H_ */
