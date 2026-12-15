#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <xmmintrin.h>

int main(int ac, char** av) {
  void* p = malloc(64);
  int offset = atoi(av[1]);

  __m128 v = _mm_load_ps(p + offset);
}