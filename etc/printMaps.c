#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

int main() {
  FILE* fptr;
  char* filename = "/proc/self/maps";

  fptr = fopen(filename, "r");
  if (fptr == NULL) {
    printf("Cannot open file '%s'\n", filename);
    return 1;
  }

  const uint16_t bufferSize = 4600;
  char myString[bufferSize];
  memset(myString, 0, bufferSize);

  while (fgets(myString, bufferSize, fptr)) {
    printf("%s", myString);
  }

  fclose(fptr);
}