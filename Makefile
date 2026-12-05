# Copyright (C) 2024 Sebastiano-Florin Bonta
#
# This file is part of BontaOS.
#
# BontaOS is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# BontaOS is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with BontaOS.  If not, see <https://www.gnu.org/licenses/>.

.POSIX:
.PHONY: build clean

INCLUDE_DIRS = -Isources/efi \
			   -Isources/efi/defines \
			   -Isources/video_adapter \
			   -Isources/acpi2 \
			   -Isources/hii_loader \
			   -Isources/log \
			   -Isources/menu \
			   -Isources/kernel_arguments \
			   -I../platform \
			   -I../utils \
			   -I../elf_parser/

SOURCES = sources/main.c \
		  sources/log/log.c \
		  sources/menu/menu.c \
		  sources/video_adapter/video_adapter.c \
		  sources/acpi2/acpi2.c \
		  sources/hii_loader/hii_loader.c \
		  ../utils/utils.c \
		  ../elf_parser/elf_parser.c
OBJS = $(SOURCES:.c=.o)
DEPENDENCIES = $(SOURCES:.c=.d)

BUILD_TARGET = BOOTX64.EFI

CC = clang \
	 -target x86_64-unknown-windows

LDFLAGS = \
	-target x86_64-unknown-windows \
	-fuse-ld=lld-link \
	-Wl,-subsystem:efi_application \
	-Wl,-entry:EfiMain \
	-nostdlib


CFLAGS = \
	-std=c17 \
	-MMD \
	-Wall \
	-Wextra \
	-Wpedantic \
	-mno-red-zone \
	-ffreestanding

WRITE_ISO = ./build/write_gpt

build: $(BUILD_TARGET)

$(BUILD_TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)
	rm -rf build
	mkdir build
	mv $(BUILD_TARGET) build/$(BUILD_TARGET)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

-include $(DEPENDS)

clean:
	rm -rf build $(BUILD_TARGET) $(OBJS) $(DEPENDENCIES) DSKIMG.INF
