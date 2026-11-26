#include <stdio.h>
#include <immintrin.h>
int main() {
  __m64 a = _mm_set_pi32(1, 2);
  __m64 b = _mm_set_pi32(3, 4);
  __m64 rsl = _mm_add_pi32(a, b);
  int* ptr = (int*)&rsl;
  printf("rsl: %d %d\n", ptr[1], ptr[0]);
  return 0;
}

