#include <stdio.h>
#include <emmintrin.h>

void vec_add(float* a, float* b, float* rlt, int size) {
  int i;
  __m128 vec_a, vec_b, vec_rlt;
  for (i = 0; i < size; i += 4) {
    vec_a = _mm_loadu_ps(&a[i]);
    vec_b = _mm_loadu_ps(&b[i]);
    vec_rlt = _mm_add_ps(vec_a, vec_b);
    _mm_storeu_ps(&rlt[i], vec_rlt);
  }
}

int main() {
  float a[16] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0};
  float b[16] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0};
  float c[16];
  vec_add(a, b, c, 16);
  for (int i = 0; i < 16; i++) {
    printf("%f ", c[i]);
  }
  printf("\n");
  return 0;
}

