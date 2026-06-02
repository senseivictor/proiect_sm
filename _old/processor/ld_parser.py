import re

def parse_size(size_str):
    size_str = size_str.upper().strip()
    if 'K' in size_str:
        return int(re.sub(r'[^0-9]', '', size_str)) * 1024
    if 'M' in size_str:
        return int(re.sub(r'[^0-9]', '', size_str)) * 1024 * 1024
    return int(size_str, 0)

def load_ld_config(file_path):
    config = {}
    with open(file_path, 'r') as f:
        content = f.read()
        
        # Căutăm linii de forma: FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 128K
        # Această expresie caută numele memoriei și valorile de după ORIGIN și LENGTH
        pattern = r'(\w+)\s*\(.*?\)\s*:\s*ORIGIN\s*=\s*(0x[0-9A-Fa-f]+),\s*LENGTH\s*=\s*(\d+[KM])'
        matches = re.findall(pattern, content)
        
        for name, origin, length in matches:
            config[f"{name}_START"] = int(origin, 16)
            config[f"{name}_SIZE"] = parse_size(length)
            
    return config