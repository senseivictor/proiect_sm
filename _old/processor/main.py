import struct, socket
from sim_core import (
    create_stm32_emulator, 
    get_peripheral_addr, 
    MEM
)
from unicorn.arm_const import *
from unicorn import UC_HOOK_MEM_WRITE

# 1. Inițializare
mu = create_stm32_emulator()
UART2_TDR_ADDR = get_peripheral_addr('USART2', 'TDR')

# 2. Încărcare binar
with open("out/radar_stm32.bin", "rb") as f:
    data = f.read()
    mu.mem_write(MEM["FLASH_START"], data)

# 3. Vector Table
sp_initial = struct.unpack('<I', data[0:4])[0]
reset_handler = struct.unpack('<I', data[4:8])[0] & 0xFFFFFFFE

mu.reg_write(UC_ARM_REG_SP, sp_initial)
mu.reg_write(UC_ARM_REG_PC, reset_handler)

# 4. Socket UART
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.bind(('127.0.0.1', 4000))
s.listen(1)
conn, _ = s.accept()

# 5. Hook UART
def hook_uart(uc, acc, addr, size, val, data):
    if addr == UART2_TDR_ADDR:
        conn.send(bytes([val & 0xFF]))

mu.hook_add(UC_HOOK_MEM_WRITE, hook_uart)

# 6. Start emulare
mu.emu_start(reset_handler, MEM["FLASH_START"] + len(data))