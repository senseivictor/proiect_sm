from vpython import canvas, sphere, vector, color, label, mag
import struct
import serial
import sys
import time
import threading
import atexit

# --- CONFIGURARE PORT SERIAL ---
# Viteza oficiala LD2450 este 256000 bps
PORT_SERIAL = "COM3"
BAUD_RATE = 115200  

try:
    # Modifică linia de inițializare în scriptul tău Python:
    ser = serial.Serial(PORT_SERIAL, BAUD_RATE, timeout=2, write_timeout=2)
    print(f"=========================================================")
    print(f"CONEXIUNE REUȘITĂ: Transmisie CONTINUĂ pe {PORT_SERIAL} la {BAUD_RATE}bps!")
    print(f"Apasă tasta 'Q' în fereastra 3D pentru a opri scriptul.")
    print(f"=========================================================")
except Exception as e:
    print(f"EROARE CRITICĂ: Nu s-a putut deschide portul {PORT_SERIAL}.")
    print(f"Detalii eroare: {e}")
    sys.exit(1)

# Functie pentru inchiderea garantata a portului
def cleanup_serial():
    if ser and ser.is_open:
        ser.close()
        print("\n[INFO] Portul serial a fost închis curat la ieșire.")

atexit.register(cleanup_serial)

# 1. Inițializăm scena 3D
scena = canvas(title="Control Sferă & Radar Stabil", width=800, height=600, 
               center=vector(0,0,0), background=color.black)
scena.autoscale = False
scena.userzoom = False   
scena.userrotate = False 

# 2. Creăm sfera
sfera = sphere(pos=vector(0, 0, 0), radius=0.6, color=color.cyan)
label(pos=vector(0, 4, 0), text="Mouse -> X/Z | W/S -> Y | Q -> Ieșire", box=False, height=14)

# Variabile globale
trebuie_sa_ruleze = True
ultima_pozitie = vector(0, 0, 0)
viteza_calculata_cms = 0.0
INTERVAL_TRIMITERE = 0.1 

def bucla_transmisie_seriala():
    global ultima_pozitie, viteza_calculata_cms, trebuie_sa_ruleze
    
    t_urmator = time.perf_counter() + INTERVAL_TRIMITERE
    ultimul_timp_viteza = time.time()
    
    while trebuie_sa_ruleze:
        t_acum = time.perf_counter()
        timp_de_dormit = t_urmator - t_acum
        if timp_de_dormit > 0:
            time.sleep(timp_de_dormit)
        
        t_urmator += INTERVAL_TRIMITERE
        
        timp_curent_viteza = time.time()
        dt = timp_curent_viteza - ultimul_timp_viteza
        ultimul_timp_viteza = timp_curent_viteza
        
        poz_curenta = vector(sfera.pos.x, sfera.pos.y, sfera.pos.z)
        
        if dt > 0:
            delta_poz = poz_curenta - ultima_pozitie
            distanta_cm = mag(delta_poz) * 100.0
            viteza_bruta = distanta_cm / dt
            viteza_calculata_cms = viteza_bruta if poz_curenta.z >= ultima_pozitie.z else -viteza_bruta

        ultima_pozitie = poz_curenta

        # Calcul valori
        x_int = int(round(poz_curenta.x * 1000))
        y_int = int(round(poz_curenta.z * 1000))
        v_int = int(round(viteza_calculata_cms))
        
        # Formatare pachet radar conform protocol LD2450
        val_x = (1 << 15) | (abs(x_int) & 0x7FFF) if x_int >= 0 else (0 << 15) | (abs(x_int) & 0x7FFF)
        val_y = (1 << 15) | (abs(y_int) & 0x7FFF) if y_int >= 0 else (0 << 15) | (abs(y_int) & 0x7FFF)
        val_v = (1 << 15) | (abs(v_int) & 0x7FFF) if v_int >= 0 else (0 << 15) | (abs(v_int) & 0x7FFF)
        
        # Construire cadru 32 octeti
        frame = bytes([0xAA, 0xFF, 0x03, 0x00]) + \
                struct.pack('>HHHH', val_x, val_y, val_v, 384) + \
                bytes([0]*16) + bytes([0x55, 0xCC])
        
        try:
            if ser.is_open:
                ser.write(frame)
        except:
            pass

        print(f"X:{x_int}mm Y:{y_int}mm | Pachet trimis", end="\r")

# Pornire Thread
fir_serial = threading.Thread(target=bucla_transmisie_seriala, daemon=True)
fir_serial.start()

# Evenimente
def muta_mouse(ev): 
    if trebuie_sa_ruleze: sfera.pos.x, sfera.pos.y = ev.pos.x, ev.pos.y
def apasare_tasta(ev):
    global trebuie_sa_ruleze
    if ev.key == 'q': trebuie_sa_ruleze = False
    elif ev.key == 'w': sfera.pos.z = min(5, sfera.pos.z + 0.2)
    elif ev.key == 's': sfera.pos.z = max(-5, sfera.pos.z - 0.2)

scena.bind('mousemove', muta_mouse)
scena.bind('keydown', apasare_tasta)

while trebuie_sa_ruleze:
    scena.waitfor('tick')