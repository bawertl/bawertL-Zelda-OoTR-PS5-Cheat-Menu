# SPDX-License-Identifier: GPL-3.0-only
ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
ELF := bawertL_Zelda_ELF_Probe_V0.1.3.elf
.PHONY: all clean
all: $(ELF)
$(ELF): main.c probe_core.h
	$(CC) -Wall -Wextra -Werror -O2 -o $@ main.c -lScePad -lSceUserService
clean:
	rm -f $(ELF)
