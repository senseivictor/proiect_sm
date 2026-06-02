#include <avr/io.h>
#include <math.h>
#include <avr/interrupt.h>

// Variabile globale partajate între întrerupere și main
volatile uint8_t dataBuffer[4];
volatile uint8_t dataReady = 0;

void init_hardware()
{
  // 1. Configurare Pin 9 (PB1/OC1A) ca ieșire pentru Servomotor
  DDRB |= (1 << PB1);

  // 2. Configurare Timer 1 pentru Fast PWM cu TOP în ICR1 (Modul 14)
  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11); // Prescaler = 8

  // Setează perioada PWM la 20ms (50 Hz) la frecvența de 16MHz
  ICR1 = 39999;
  OCR1A = 3000;

  // 3. Configurare Serială (USART) - Baud Rate 115200 la ceas de 16MHz cu Double Speed
  UCSR0A = (1 << U2X0);
  UBRR0H = 0;
  UBRR0L = 16;

  // Activăm Receptorul (RX) și Întreruperile de Recepție (RXCIE0)
  UCSR0B = (1 << RXEN0) | (1 << RXCIE0);

  // Configurare format cadru: 8 biți de date, 1 bit de stop (8N1)
  UCSR0C = 0x06;
}

// Această funcție se execută automat hardware imediat cum un octet este primit
ISR(USART_RX_vect)
{
  static uint8_t stare = 0;
  static uint8_t countDate = 0;

  // Citim registrul imediat pentru a elibera bufferul hardware și simulatorul
  uint8_t b = UDR0;

  if (stare == 0)
  {
    if (b == 0xAA)
      stare = 1;
  }
  else if (stare == 1)
  {
    if (b == 0xFF)
      stare = 2;
    else
      stare = 0;
  }
  else if (stare == 2)
  {
    if (b == 0x03)
      stare = 3;
    else
      stare = 0;
  }
  else if (stare == 3)
  {
    if (b == 0x00)
    {
      stare = 4;
      countDate = 0;
    }
    else
      stare = 0;
  }
  else if (stare == 4)
  {
    if (countDate < 4)
    {
      dataBuffer[countDate] = b;
    }

    countDate++;

    if (countDate == 4)
    {
      dataReady = 1; // Anunțăm bucla main că datele sunt gata de calcul
      stare = 0;     // Resetăm mașina de stări pentru următorul pachet
    }
  }
}

int main(void)
{
  init_hardware();

  // Activăm întreruperile globale obligatoriu pentru funcționarea ISR
  sei();

  while (1)
  {
    // Dacă întreruperea a strâns un pachet de 4 octeți valid
    if (dataReady == 1)
    {
      // Mutăm datele rapid în variabile locale pentru a nu fi
      // suprascrise de întrerupere în timp ce facem calculele lente
      uint8_t b0 = dataBuffer[0];
      uint8_t b1 = dataBuffer[1];
      uint8_t b2 = dataBuffer[2];
      uint8_t b3 = dataBuffer[3];

      // Resetăm flag-ul
      dataReady = 0;

      // 1. Decodificare coordonată X din Target 1
      uint16_t raw_x = (b0 << 8) | b1;
      float x_mm;
      if ((raw_x & 0x8000) != 0)
      {
        x_mm = (float)(raw_x & 0x7FFF);
      }
      else
      {
        x_mm = -((float)(raw_x & 0x7FFF));
      }

      // 2. Decodificare coordonată Y din Target 1 (Adâncime)
      uint16_t raw_y = (b2 << 8) | b3;
      float y_mm;
      if ((raw_y & 0x8000) != 0)
      {
        y_mm = (float)(raw_y & 0x7FFF);
      }
      else
      {
        y_mm = -((float)(raw_y & 0x7FFF));
      }

      if (y_mm <= 0.0f)
      {
        y_mm = 1.0f;
      }

      // 3. Calcul unghi trigonometric (această zonă nu mai blochează seriala)
      float unghi_radiani = atan2f(x_mm, y_mm);
      float unghi_grade = unghi_radiani * 57.29578f;

      float unghi_final = 90.0f - unghi_grade;

      if (unghi_final < 0.0f)
        unghi_final = 0.0f;
      if (unghi_final > 180.0f)
        unghi_final = 180.0f;

      // 4. Calcul valoare registru OCR1A
      uint16_t ocr_valoare = (uint16_t)(2000.0f + (unghi_final * 11.1111f));

      OCR1A = ocr_valoare;
    }
  }

  return 0;
}