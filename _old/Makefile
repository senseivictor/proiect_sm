# Toolchain configurat cu cale absoluta
CC = "C:/Users/victor/.vscode/extensions/chipcode-nl.gcc-arm-windows-1.0.1/bin/arm-none-eabi-gcc.exe"
OBJCOPY = "C:/Users/victor/.vscode/extensions/chipcode-nl.gcc-arm-windows-1.0.1/bin/arm-none-eabi-objcopy.exe"

# Flag-uri de compilare pentru Cortex-M4
# Eliminat --specs=nosys.specs pentru a evita erorile de linker
# Adaugat -e Reset_Handler pentru punctul de intrare
CFLAGS = -mcpu=cortex-m4 -mthumb -O2 -Wall -T linker.ld -nostartfiles -e Reset_Handler

# Directorul de iesire
OUT_DIR = out

# Fisierul sursa C si Startup-ul
SRC_C = src/main.c
SRC_ASM = startup.s

# Obiectivul principal
all: $(OUT_DIR)/radar_stm32.bin

# Creare director out daca nu exista (comanda Windows)
$(OUT_DIR):
	if not exist "$(OUT_DIR)" mkdir "$(OUT_DIR)"

# Generare binar final
$(OUT_DIR)/radar_stm32.bin: $(OUT_DIR)/radar_stm32.elf
	$(OBJCOPY) -O binary $< $@

# Link-editare pentru a crea fisierul ELF
$(OUT_DIR)/radar_stm32.elf: $(SRC_C) $(SRC_ASM) | $(OUT_DIR)
	$(CC) $(CFLAGS) $^ -o $@

# Curatare fisiere generate folosind comenzi Windows
clean:
	if exist "out\*.elf" del /Q "out\*.elf"
	if exist "out\*.bin" del /Q "out\*.bin"

.PHONY: all clean