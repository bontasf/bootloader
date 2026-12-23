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

COMPILER ?= llvm

include toolchain/$(COMPILER).mk

INCLUDE_DIRS = -Isources/efi \
			   -Isources/efi/defines \
			   -Isources/video_adapter \
			   -Isources/acpi2 \
			   -Isources/hii_loader \
			   -Isources/log \
			   -Isources/kernel_loader \
			   -Isources/kernel_arguments \
			   -I../platform \
			   -I../utils \
			   -I../elf_parser/

SOURCES = sources/main.c \
		  sources/log/log.c \
		  sources/kernel_loader/kernel_loader.c \
		  sources/video_adapter/video_adapter.c \
		  sources/acpi2/acpi2.c \
		  sources/hii_loader/hii_loader.c \
		  ../utils/utils.c \
		  ../elf_parser/elf_parser.c
OUTPUT_DIRECTORY = out/$(COMPILER)

OBJECTS = $(patsubst %.c,$(OUTPUT_DIRECTORY)/%.o,$(subst ../,shared/,$(SOURCES)))
DEPENDENCIES = $(OBJECTS:.o=.d)

BUILD_TARGET = BOOTX64.EFI
LINK_TARGET = $(OUTPUT_DIRECTORY)/$(BUILD_TARGET)

build: $(LINK_TARGET)
	mkdir -p build
	cp $(LINK_TARGET) build/$(BUILD_TARGET)

$(LINK_TARGET): $(OBJECTS)
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

$(OBJECTS): toolchain/$(COMPILER).mk

$(OUTPUT_DIRECTORY)/shared/%.o: ../%.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

$(OUTPUT_DIRECTORY)/%.o: %.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

-include $(DEPENDENCIES)

clean:
	rm -rf build out DSKIMG.INF
