#include <stdio.h>

extern "C" {

char *utoa(unsigned int value, char *str, int base) {
  if (base == 10)
    snprintf(str, 32, "%u", value);
  else if (base == 16)
    snprintf(str, 32, "%x", value);
  else if (base == 8)
    snprintf(str, 32, "%o", value);
  else
    return nullptr;

  return str;
}

char *ultoa(unsigned long value, char *str, int base) {
  if (base == 10)
    snprintf(str, 32, "%lu", value);
  else if (base == 16)
    snprintf(str, 32, "%lx", value);
  else if (base == 8)
    snprintf(str, 32, "%lo", value);
  else
    return nullptr;

  return str;
}

char *dtostrf(double value, signed char width, unsigned char precision, char *buffer) {
  snprintf(buffer, 64, "%*.*f", width, precision, value);
  return buffer;
}
}