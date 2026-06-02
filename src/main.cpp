#include <avr/io.h>
#include <avr/interrupt.h>

// Definiție pentru 115200 baud la frecvența de 16MHz
#define UBRR_VAL 8

void pwm_init(void)
{
  // Setează pinul PB1 (OC1A) ca ieșire pentru servomotor
  DDRB |= (1 << DDB1);

  // Configurare Timer 1 în mod Fast PWM, unde TOP este definit de ICR1
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11); // Prescaler = 8

  // Pentru un ceas de 16MHz și prescaler 8, ICR1 = 39999 generează o perioadă de 20ms (50Hz)
  ICR1 = 39999;

  // Setează poziția inițială a servomotorului la mijloc (90 de grade -> ~1.5ms puls)
  OCR1A = 3000;
}

void uart_init(void)
{
  // Setează baud rate-ul la 115200
  UBRR0H = (unsigned char)(UBRR_VAL >> 8);
  UBRR0L = (unsigned char)UBRR_VAL;

  // Activează doar modulul de recepție (RX) și întreruperea la primirea datelor
  UCSR0B = (1 << RXEN0) | (1 << RXCIE0);

  // Format cadru standard: 8 biți de date, 1 bit de stop
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

// Rutina de întrerupere: se execută automat când vine o poziție nouă de la sferă
ISR(USART_RX_vect)
{
  uint8_t unghi_sfera = UDR0; // Valoare primită direct din Blender (între 0 și 180)

  // Validare de siguranță pentru unghi
  if (unghi_sfera > 180)
    unghi_sfera = 180;

  // Mapare unghi (0 - 180 grade) -> Valoare registru PWM (1000 - 5000)
  // 1000 corespunde unui puls de 0.5ms (0 grade)
  // 5000 corespunde unui puls de 2.5ms (180 grade)
  uint16_t pulse_width = 1000 + ((uint32_t)unghi_sfera * 4000 / 180);

  // Actualizează direct registrul hardware; servomotorul din SimulIDE își va schimba poziția instant
  OCR1A = pulse_width;
}

int main(void)
{
  pwm_init();
  uart_init();
  sei(); // Activează întreruperile globale

  while (1)
  {
    // Bucla principală rămâne complet liberă.
    // Totul este gestionat hardware prin timere și întreruperi, eliminând latențele.
  }
}