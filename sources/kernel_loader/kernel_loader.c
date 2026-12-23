/*
 * Copyright (C) 2024, 2026 Sebastiano-Florin Bonta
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

#include "kernel_loader.h"

#include "log.h"
#include "efi_status_defines.h"
#include "protocols/efi_graphics_output_protocol.h"
#include "protocols/efi_loaded_image_protocol.h"
#include "protocols/efi_simple_file_system_protocol.h"
#include "protocols/efi_file_protocol.h"
#include "protocols/efi_hii_font_protocol.h"
#include "kernel_arguments.h"
#include "video_adapter.h"
#include "hii_loader.h"
#include "system_memory_types.h"
#include "acpi2.h"
#include "utils.h"
#include "elf_parser.h"

/* Room for the descriptors that allocations made after the size query add to the map */
#define KERNEL_LOADER_MEMORY_MAP_SLACK_DESCRIPTORS 8

static EFI_HANDLE Handle;
static EFI_SYSTEM_TABLE *SystemTableG = NULL_PTR;
static EFI_BOOT_SERVICES *BootServices = NULL_PTR;
static EFI_GRAPHICS_OUTPUT_PROTOCOL *Gop = NULL_PTR;
static EFI_FILE_PROTOCOL *KernelFp = NULL_PTR;
static EFI_HII_FONT_PROTOCOL *Hiifp = NULL_PTR;

static UINT64 KernelPhysicalBaseAddress = 0;
static UINT64 KernelAllocatedSize = 0;

static VOID GraphicsOutputProtocolInit(VOID);
static VOID FileSystemInit(VOID);
static VOID HiiFontInit(VOID);

static STATUS API AllocateKernelMemory(OUT VOID **Buffer, IN CONST UINT64 Size);

static STATUS API BuildMemoryDescriptors
(
    IN EFI_MEMORY_DESCRIPTOR *MemoryMap,
    IN UINTN MemoryMapSize,
    IN UINTN DescriptorSize,
    OUT MEMORY_REGION_DESCRIPTOR *Descriptors,
    IN UINT64 DescriptorCapacity,
    OUT UINT64 *NumberOfDescriptors
);

static STATUS API EmitMemoryDescriptor
(
    MEMORY_REGION_DESCRIPTOR *Descriptors,
    UINT64 DescriptorCapacity,
    UINT64 *CurrentIndex,
    UINT64 PhysicalStart,
    UINT64 PageCount,
    MEMORY_TYPE Type,
    UINT64 Attribute
);

UINT64 API PhysicalToVirtual(UINT64 PhysicalAddress)
{
    return PhysicalAddress;
}

UINT64 API VirtualToPhysical(UINT64 VirtualAddress)
{
    return VirtualAddress;
}

EFI_STATUS EFI_API KernelLoaderInit(EFI_SYSTEM_TABLE *SystemTable, EFI_HANDLE ImageHandle)
{
    SystemTableG = SystemTable;
    BootServices = SystemTable->BootServices;
    Handle = ImageHandle;

    LogInitialize(SystemTable);
    GraphicsOutputProtocolInit();
    FileSystemInit();
    HiiFontInit();

    return EFI_SUCCESS;
}

EFI_STATUS EFI_API KernelLoaderLoadKernel(VOID)
{
    EFI_FILE_PROTOCOL *NewFp = NULL_PTR;

    KERNEL_ARGUMENTS *KernelArguments = NULL_PTR;
    BootServices->AllocatePool(EfiLoaderData, sizeof(*KernelArguments), (VOID **)&KernelArguments);
    BootServices->AllocatePool(EfiLoaderData, sizeof(*KernelArguments->SystemMemory), (VOID **)&KernelArguments->SystemMemory);
    VideoAdapterInit(BootServices, &KernelArguments->VideoAdapter);
    if (E_OK != HiiLetterLoader(BootServices, &KernelArguments->CharatersBitmap))
    {
        LogString(u"Hii letter loader failed");
    }
    else
    {
        LogBuffer(KernelArguments->CharatersBitmap->Letters[u'A'].LetterBuffer, KernelArguments->CharatersBitmap->Letters[u'A'].LetterHeight * KernelArguments->CharatersBitmap->Letters[u'A'].LetterHeight);
    }

    UINT64 Rsdp = 0;
    LocateAcpi2Table(SystemTableG, &Rsdp);

    KernelArguments->RootSystemDescriptorPointer = Rsdp;

    VOID *FileBuffer = NULL_PTR;

    KernelFp->Open(KernelFp, &NewFp, u"BONTAOS", EFI_FILE_MODE_READ, 0);
    if (NULL_PTR != NewFp)
    {
        KernelFp->Close(KernelFp);
        KernelFp = NewFp;
        LogString(u"Opened BontaOS\r\n");
    }

    KernelFp->Open(KernelFp, &NewFp, u"KERNEL.BIN", EFI_FILE_MODE_READ, 0);
    if (NULL_PTR != NewFp)
    {
        KernelFp->Close(KernelFp);
        KernelFp = NewFp;
        LogString(u"Opened Kernel.bin\r\n");
    }

    BootServices->AllocatePool(EfiLoaderData, 16 * 1024 * 1024, &FileBuffer);
    if (NULL_PTR != FileBuffer)
    {
        LogString(u"File Buffer Allocated\r\n");
    }

    UINT64 KernelSize = 16 * 1024 * 1024;
    KernelFp->Read(KernelFp, &KernelSize, FileBuffer);

    VOID *KernelEntryBuffer = NULL_PTR;
    ParseElf64(FileBuffer, &KernelEntryBuffer, AllocateKernelMemory);
    KERNEL_ENTRY KernelEntry = (KERNEL_ENTRY)(KernelEntryBuffer);

    LogHex(u"Kernel Base Address: ", KernelPhysicalBaseAddress);
    LogString(u"\r\n");
    LogHex(u"Kernel Size: ", KernelAllocatedSize);
    LogString(u"\r\n");
    LogHex(u"Kernel Entry Point: ", (UINT64)KernelEntry);
    LogString(u"\r\n");

    EFI_STATUS Status = EFI_SUCCESS;
    UINTN MemoryMapSize = 0;
    UINTN MemoryMapCapacity = 0;
    EFI_MEMORY_DESCRIPTOR *MemoryMap = NULL_PTR;
    UINTN MapKey = 0;
    UINTN DescriptorSize = 0;
    UINT32 DescriptorVersion = 0;
    UINT64 DescriptorCapacity = 0;
    UINT64 NumberOfDescriptors = 0;
    BOOLEAN ExitBootServicesCalled = FALSE;

    BootServices->GetMemoryMap(&MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, &DescriptorVersion);
    MemoryMapCapacity = MemoryMapSize + KERNEL_LOADER_MEMORY_MAP_SLACK_DESCRIPTORS * DescriptorSize;
    BootServices->AllocatePool(EfiLoaderData, MemoryMapCapacity, (void **)&MemoryMap);

    /* Every firmware descriptor can split in three around the kernel image or the framebuffer */
    DescriptorCapacity = (MemoryMapCapacity / DescriptorSize) + 4;
    BootServices->AllocatePool(EfiLoaderData, sizeof(*KernelArguments->SystemMemory->MemoryDescriptors) * DescriptorCapacity, (VOID **)&KernelArguments->SystemMemory->MemoryDescriptors);

    /* No allocation and no console output from here on: either changes the memory map */
    for (UINT64 Attempt = 0; Attempt < 2; Attempt++)
    {
        MemoryMapSize = MemoryMapCapacity;
        Status = BootServices->GetMemoryMap(&MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, &DescriptorVersion);
        if (EFI_SUCCESS != Status)
        {
            break;
        }

        Status = BuildMemoryDescriptors(MemoryMap, MemoryMapSize, DescriptorSize, KernelArguments->SystemMemory->MemoryDescriptors, DescriptorCapacity, &NumberOfDescriptors);
        if (E_OK != Status)
        {
            Status = (E_OUT_OF_MEMORY == Status) ? EFI_BUFFER_TOO_SMALL : EFI_INVALID_PARAMETER;
            break;
        }

        KernelArguments->SystemMemory->NumberOfMemoryDescriptors = NumberOfDescriptors;

        ExitBootServicesCalled = TRUE;
        Status = BootServices->ExitBootServices(Handle, MapKey);
        if (EFI_SUCCESS == Status)
        {
            KernelEntry(KernelArguments);
        }
    }

    /* After a failed ExitBootServices the console may no longer be used */
    if (FALSE == ExitBootServicesCalled)
    {
        LogHex(u"Kernel load failed before ExitBootServices, status: ", Status);
        LogString(u"\r\n");
    }

    return Status;
}

static VOID GraphicsOutputProtocolInit(VOID)
{
    EFI_GUID GraphicsOutputProtocolGuid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    BootServices->LocateProtocol(&GraphicsOutputProtocolGuid, NULL_PTR, (VOID **)&Gop);
    Gop->SetMode(Gop, 18);
}

static VOID FileSystemInit(VOID)
{
    EFI_GUID LoadedImageProtocolGuid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Sfsp = NULL_PTR;
    EFI_LOADED_IMAGE_PROTOCOL *Lip = NULL_PTR;
    EFI_GUID SfspGuid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;

    BootServices->OpenProtocol(Handle, &LoadedImageProtocolGuid, (VOID **)&Lip, Handle, NULL_PTR, EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL);
    BootServices->OpenProtocol(Lip->DeviceHandle, &SfspGuid, (VOID **)&Sfsp, Handle, NULL_PTR, EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL);
    Sfsp->OpenVolume(Sfsp, &KernelFp);
}

static VOID HiiFontInit(VOID)
{
    EFI_GUID HiiFontProtocolGuid = EFI_HII_FONT_PROTOCOL_GUID;
    BootServices->LocateProtocol(&HiiFontProtocolGuid, NULL_PTR, (VOID **)&Hiifp);
}

static MEMORY_TYPE ConvertType(EFI_MEMORY_TYPE FirmwareType)
{
    switch (FirmwareType)
    {
        case EfiReservedMemoryType:
            return MemoryReserved;

        case EfiLoaderCode:
        case EfiLoaderData:
        case EfiBootServicesCode:
        case EfiBootServicesData:
            return MemoryBootloader;

        case EfiRuntimeServicesCode:
        case EfiRuntimeServicesData:
            return MemoryReserved;

        case EfiConventionalMemory:
            return MemoryUsable;

        case EfiUnusableMemory:
            return MemoryReserved;

        case EfiACPIReclaimMemory:
        case EfiACPIMemoryNVS:
            return MemoryACPI;

        case EfiMemoryMappedIO:
        case EfiMemoryMappedIOPortSpace:
            return MemoryMMIO;

        case EfiPalCode:
        case EfiPersistentMemory:
        case EfiUnacceptedMemoryType:
            return MemoryReserved;

        default:
            return MemoryReserved;
    }
}

static STATUS API BuildMemoryDescriptors
(
    IN EFI_MEMORY_DESCRIPTOR *MemoryMap,
    IN UINTN MemoryMapSize,
    IN UINTN DescriptorSize,
    OUT MEMORY_REGION_DESCRIPTOR *Descriptors,
    IN UINT64 DescriptorCapacity,
    OUT UINT64 *NumberOfDescriptors
)
{
    STATUS Status = E_OK;
    UINT64 CurrentMemoryDescriptorIndex = 0;
    UINT64 KernelStartAddress = KernelPhysicalBaseAddress;
    UINT64 KernelEndAddress = KernelStartAddress + KernelAllocatedSize;
    UINT64 FramebufferStartAddress = Gop->Mode->FrameBufferBase;
    UINT64 FramebufferEndAddress = FramebufferStartAddress + ((Gop->Mode->FrameBufferSize + 0xFFF) & ~0xFFF);

    if ((NULL_PTR == MemoryMap) || (NULL_PTR == Descriptors) || (NULL_PTR == NumberOfDescriptors) || (0 == DescriptorSize))
    {
        return E_INVALID_PARAMETER;
    }

    for (EFI_MEMORY_DESCRIPTOR *FirmwareDescriptor = MemoryMap; (UINT8*)FirmwareDescriptor < (UINT8*)MemoryMap + MemoryMapSize; FirmwareDescriptor = (EFI_MEMORY_DESCRIPTOR*)((UINT8*)FirmwareDescriptor + DescriptorSize))
    {
        UINT64 DescriptorStartAddress = FirmwareDescriptor->PhysicalStart;
        UINT64 DescriptorEndAddress = DescriptorStartAddress + FirmwareDescriptor->NumberOfPages * 0x1000;
        MEMORY_TYPE ConvertedType = ConvertType(FirmwareDescriptor->Type);
        UINT64 DescriptorAttribute = FirmwareDescriptor->Attribute;
        BOOLEAN KernelOverlaps = (KernelStartAddress < DescriptorEndAddress) && (KernelEndAddress > DescriptorStartAddress);
        BOOLEAN FramebufferOverlaps = (FramebufferStartAddress < DescriptorEndAddress) && (FramebufferEndAddress > DescriptorStartAddress);
        UINT64 SplitStartAddress = 0;
        UINT64 SplitEndAddress = 0;
        MEMORY_TYPE SplitType = MemoryReserved;
        UINT64 SplitAttribute = 0;

        if (KernelOverlaps)
        {
            SplitStartAddress = KernelStartAddress;
            SplitEndAddress = KernelEndAddress;
            SplitType = MemoryKernelImage;
            SplitAttribute = MEMORY_WB;
        }
        else if (FramebufferOverlaps)
        {
            SplitStartAddress = FramebufferStartAddress;
            SplitEndAddress = FramebufferEndAddress;
            SplitType = MemoryFramebuffer;
            SplitAttribute = MEMORY_WC;
        }
        else
        {
            Status = EmitMemoryDescriptor(Descriptors, DescriptorCapacity, &CurrentMemoryDescriptorIndex, DescriptorStartAddress, FirmwareDescriptor->NumberOfPages, ConvertedType, DescriptorAttribute);
            if (E_OK != Status)
            {
                return Status;
            }
            continue;
        }

        UINT64 PagesBefore = 0;
        UINT64 PagesAfter = 0;

        if (SplitStartAddress > DescriptorStartAddress)
        {
            PagesBefore = (SplitStartAddress - DescriptorStartAddress) / 0x1000;
        }

        if (SplitEndAddress < DescriptorEndAddress)
        {
            PagesAfter = (DescriptorEndAddress - SplitEndAddress) / 0x1000;
        }

        Status = EmitMemoryDescriptor(Descriptors, DescriptorCapacity, &CurrentMemoryDescriptorIndex, DescriptorStartAddress, PagesBefore, ConvertedType, DescriptorAttribute);
        if (E_OK == Status)
        {
            Status = EmitMemoryDescriptor(Descriptors, DescriptorCapacity, &CurrentMemoryDescriptorIndex, SplitStartAddress, (SplitEndAddress - SplitStartAddress) / 0x1000, SplitType, SplitAttribute);
        }
        if (E_OK == Status)
        {
            Status = EmitMemoryDescriptor(Descriptors, DescriptorCapacity, &CurrentMemoryDescriptorIndex, SplitEndAddress, PagesAfter, ConvertedType, DescriptorAttribute);
        }
        if (E_OK != Status)
        {
            return Status;
        }
    }

    *NumberOfDescriptors = CurrentMemoryDescriptorIndex;
    return E_OK;
}

static STATUS API AllocateKernelMemory(OUT VOID **Buffer, IN CONST UINT64 Size)
{
    UINTN Pages = (Size + 0xFFF) / 0x1000;
    EFI_PHYSICAL_ADDRESS Address = 0;

    if (EFI_SUCCESS != BootServices->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            Pages,
            &Address))
    {
        return E_NOT_OK;
    }

    *Buffer = (VOID*)Address;

    KernelPhysicalBaseAddress = Address;
    KernelAllocatedSize = Pages * 0x1000;

    return E_OK;
}

static STATUS API EmitMemoryDescriptor
(
    MEMORY_REGION_DESCRIPTOR *Descriptors,
    UINT64 DescriptorCapacity,
    UINT64 *CurrentIndex,
    UINT64 PhysicalStart,
    UINT64 PageCount,
    MEMORY_TYPE Type,
    UINT64 Attribute
)
{
    if ((NULL_PTR == Descriptors) || (NULL_PTR == CurrentIndex))
    {
        return E_INVALID_PARAMETER;
    }

    if (0 == PageCount)
    {
        return E_OK;
    }

    if (*CurrentIndex >= DescriptorCapacity)
    {
        return E_OUT_OF_MEMORY;
    }

    Descriptors[*CurrentIndex].PhysicalStart = PhysicalStart;
    Descriptors[*CurrentIndex].PageCount     = PageCount;
    Descriptors[*CurrentIndex].Type          = Type;
    Descriptors[*CurrentIndex].Attribute     = Attribute;

    (*CurrentIndex)++;
    return E_OK;
}
