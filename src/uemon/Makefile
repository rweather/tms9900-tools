
.PHONY: all clean dump

ASM990 = asm990
LNK990 = lnk990
SREC_CAT = srec_cat

NAME = uemon
TARGETS = $(NAME)_hi.bin $(NAME)_lo.bin hellorld.bin
DEPS = uebios.asm ueopcod.asm

all: $(TARGETS)

$(NAME)_hi.bin: $(NAME).bin
	$(SREC_CAT) -o $@ -binary $< -binary -split 2 0

$(NAME)_lo.bin: $(NAME).bin
	$(SREC_CAT) -o $@ -binary $< -binary -split 2 1

$(NAME).bin: $(NAME).asm $(DEPS)
	$(ASM990) -l $(NAME).lst -o $(NAME).obj $(NAME).asm
	$(LNK990) -a -o $(NAME)_tmp.obj $(NAME).obj
	dd if=$(NAME)_tmp.obj of=$(NAME).bin bs=16 skip=1

hellorld.bin: hellorld.asm
	$(ASM990) -l hellorld.lst -o hellorld.obj hellorld.asm
	$(LNK990) -a -o hellorld_tmp.obj hellorld.obj
	dd if=hellorld_tmp.obj of=hellorld.bin bs=18 skip=1

dump:
	hexdump -C $(NAME).bin

clean:
	rm -f *.lst *.bin *.obj
