#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

// Use fork and exec to invoke the command on each line of input. Use wait in the parent to wait 
// for the child to complete the command.
// To read individual lines of input, read a character at a time until a newline ('\n') appears.
// kernel/param.h declares MAXARG, which may be useful if you need to declare an argv array.
// Add the program to UPROGS in Makefile.
// Changes to the file system persist across runs of qemu; to get a clean file system run make clean and then make qemu.


int
main(int argc, char *argv[])
{
  if(argc < 2){
    fprintf(2, "usage: xargs command [args...]\n");
    exit(1);
  }
  if(argc >= MAXARG){
    fprintf(2, "xargs: too many arguments\n");
    exit(1);
  }

  char c;
  char buf[512];
  int n = 0;

  char *xargvs[MAXARG];
  for (int i=1; i<argc; i++) {
    xargvs[i-1] = argv[i];
  }

  while (read(0, &c, 1) == 1) { // 一次讀一個 byte
    if (c == '\n') { // 遇到換行符號
      if(n == 0) // 遇到空行
        continue;
      buf[n] = 0;

      if (fork() == 0) {
        xargvs[argc-1] = buf;
        xargvs[argc] = 0;
        exec(xargvs[0], xargvs);
        fprintf(2, "xargs: exec %s failed\n", xargvs[0]);
        exit(1);
      } else {
        wait(0);
      }

      n = 0;
    } else {
      if(n >= sizeof(buf) - 1){
        fprintf(2, "xargs: input line too long\n");
        exit(1);
      }
      buf[n++] = c;
    }
  }

  exit(0);
}
