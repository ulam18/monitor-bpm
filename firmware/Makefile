# Makefile adaptado do lab-07 para a estrutura do monitor-bpm
PROGNAME = monitor_bpm

CC = arm-none-eabi-gcc
LD = arm-none-eabi-gcc
CP = arm-none-eabi-objcopy
RM = rm -rf

OBJDIR = build
DEPDIR = deps

INCLUDES = -Icmsis -Idrivers -Idevices -Iapp
CFLAGS   = -g -mcpu=cortex-m4 -mthumb -O0 -Wall -ffreestanding $(INCLUDES)
DEPFLAGS = -MMD -MF $(DEPDIR)/$*.d
LFLAGS   = -nostdlib -Tlinker/stm32f411-flash.ld

# Todos os .c das pastas do firmware
SRCS = $(wildcard startup/*.c drivers/*.c devices/*.c app/*.c)

OBJS = $(patsubst %.c,$(OBJDIR)/%.o,$(SRCS))
$(shell mkdir -p $(sort $(dir $(OBJS))))

DEPS = $(patsubst %.c,$(DEPDIR)/%.d,$(SRCS))
$(shell mkdir -p $(sort $(dir $(DEPS))))

all: $(PROGNAME).elf

$(PROGNAME).elf: $(OBJS)
	$(LD) $(LFLAGS) $^ -o $@
	$(CP) -O binary $@ $(PROGNAME).bin

$(OBJDIR)/%.o: %.c $(DEPS)
	$(CC) -c $(CFLAGS) $(DEPFLAGS) $< -o $@

$(DEPS):

-include $(DEPS)

clean:
	$(RM) $(OBJDIR) $(DEPDIR) $(PROGNAME).elf $(PROGNAME).bin

# --- Gravacao e depuracao (OpenOCD + GDB via ST-LINK/SWD) ---
OPENOCD = openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
GDB     = arm-none-eabi-gdb

flash: $(PROGNAME).elf
	$(OPENOCD) -c "program $(PROGNAME).elf verify reset exit"

openocd:
	$(OPENOCD)

debug: $(PROGNAME).elf
	$(GDB) -x debug.gdb $(PROGNAME).elf

diag: $(PROGNAME).elf
	$(GDB) -x diag.gdb $(PROGNAME).elf

captura:
	$(GDB) -x captura.gdb $(PROGNAME).elf

.PHONY: all clean flash openocd debug diag captura

# --- Testes no PC (gcc nativo, sem hardware) ---
HOSTCC = gcc

test:
	$(HOSTCC) -Wall -Wextra -Idrivers -Idevices -o $(OBJDIR)/test_max30102 tests/test_max30102.c devices/max30102.c -lm
	./$(OBJDIR)/test_max30102
	$(HOSTCC) -Wall -Wextra -Iapp -o $(OBJDIR)/test_bpm tests/test_bpm.c app/bpm.c -lm
	./$(OBJDIR)/test_bpm
	$(HOSTCC) -Wall -Wextra -Idrivers -o $(OBJDIR)/test_debounce tests/test_debounce.c drivers/debounce.c
	./$(OBJDIR)/test_debounce
	$(HOSTCC) -Wall -Wextra -Idrivers -o $(OBJDIR)/test_alarme tests/test_alarme.c drivers/alarme.c
	./$(OBJDIR)/test_alarme
	$(HOSTCC) -Wall -Wextra -Iapp -o $(OBJDIR)/test_telemetria tests/test_telemetria.c app/telemetria.c
	./$(OBJDIR)/test_telemetria
	$(HOSTCC) -Wall -Wextra -Iapp -o $(OBJDIR)/test_vigia tests/test_vigia.c app/vigia.c
	./$(OBJDIR)/test_vigia

.PHONY: test
