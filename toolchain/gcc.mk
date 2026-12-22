# Copyright (C) 2026 Sebastiano-Florin Bonta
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

CC = x86_64-w64-mingw32-gcc

CFLAGS = \
	-std=c17 \
	-MMD \
	-MP \
	-Wall \
	-Wextra \
	-Wpedantic \
	-ffreestanding \
	-mno-red-zone \
	-fno-stack-protector \
	-fcf-protection=none \
	-mno-stack-arg-probe

LD = x86_64-w64-mingw32-ld

LDFLAGS = \
	-m i386pep \
	--subsystem 10 \
	-e EfiMain
