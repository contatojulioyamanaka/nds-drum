.RECIPEPREFIX = >
include $(DEVKITARM)/ds_rules
TARGET := drum
LN := $(DEVKITPRO)/libnds
CFLAGS := -O2 -Wall -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -DARM9 -I$(LN)/include
LDFLAGS := -specs=ds_arm9.specs -mthumb -mthumb-interwork -L$(LN)/lib
LIBS := -lfat -lnds9
all: $(TARGET).nds
$(TARGET).elf: source/main.c
> arm-none-eabi-gcc $(CFLAGS) source/main.c $(LDFLAGS) $(LIBS) -o $@
$(TARGET).nds: $(TARGET).elf
> ndstool -c $@ -9 $< -7 $(LN)/default.elf -b $(LN)/icon.bmp "Drum Machine;16 steps;"
clean:
> rm -f *.elf *.nds
