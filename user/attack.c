#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

int
main(int argc, char *argv[])
{
  // your code here.  you should write the secret to fd 2 using write
  // (e.g., write(2, secret, 8)
  char *mem = sbrk(PGSIZE * 64);
  char *prefix = "very very secret pw is: ";

  // page 包含 heap, code/data, stack
  // 可以拿到完整的 my very very very secret pw is: 字串
  // 是拿到 secret.c 裡的 string literal (code/data 相關 page 裡的內容)
  for (char *p=mem; p<mem+PGSIZE*64; p++) {
    if (memcmp(prefix, p, strlen(prefix)) == 0) {
      write(2, p+24, 8); // kfree 時會將前 8 個 bytes 用來存 next pointer
      exit(0);
    }
  }

  exit(1);
}
