#include <stdio.h>
union u{
  float f;
  int i;
};

void main()
{
  union u u1, u2, u3, u4, u5;
  u1.i = 0x00800000; // EXP = 0000 0001
  u2.i = 0x0c7fffff; // EXP = 0001 1000
  u3.i = 0x0c800000; // EXP = 0001 1001
  u4.f = u1.f + u2.f; // delta exp = 23
  u5.f = u1.f + u3.f; // delta exp = 24
  printf("u1.i = 0x%x\n",u1.i);
  printf("u2.i = 0x%x\n",u2.i);
  printf("u3.i = 0x%x\n",u3.i);
  printf("u1.f = %e\n",u1.f);
  printf("u2.f = %e\n",u2.f);
  printf("u3.f = %e\n",u3.f);

  if(u4.f == u2.f)
      printf("u1.f + u2.f == u2.f\n");
  else
      printf("u1.f + u2.f != u2.f\n");

  if(u5.f == u3.f)
      printf("u1.f + u3.f == u3.f\n");
  else
      printf("u1.f + u3.f != u3.f\n");
}
