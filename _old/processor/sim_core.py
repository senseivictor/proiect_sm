from unicorn import *
from unicorn.arm_const import *
from ld_parser import load_ld_config
from cmsis_svd.parser import SVDParser

MEM = load_ld_config('linker.ld')

def get_peripheral_addr(peripheral_name, register_name):
    """Extrage adresa unui registru folosind SVD"""
    parser = SVDParser.for_packaged_svd('STM32G474.svd')
    device = parser.get_device()
    periph = device.peripherals.get(peripheral_name)
    reg = periph.registers.get(register_name)
    return periph.base_address + reg.address_offset

def create_stm32_emulator():
    mu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    
    # Utilizarea constantelor pentru mapare
    mu.mem_map(MEM["FLASH_START"], MEM["FLASH_SIZE"], UC_PROT_READ | UC_PROT_EXEC)
    mu.mem_map(MEM["RAM_START"], MEM["RAM_SIZE"], UC_PROT_READ | UC_PROT_WRITE)

    # Mapare manuală pentru Periferice (acestea nu sunt în linker.ld)
    PERIPH_START = 0x40000000
    PERIPH_SIZE = 1024 * 1024
    mu.mem_map(PERIPH_START, PERIPH_SIZE, UC_PROT_READ | UC_PROT_WRITE)
    
    return mu