#ifndef SIGN_H
#define SIGN_H

typedef enum {
  SI_JMP = 1,   // jump instruction sign
  SI_WJMP = 2,  // wall jump instruction sign
  SI_CJUMP = 3, // coyote jump instruction sign
} sign_t;
typedef struct {
  sign_t type;
  const char *text;
} Sign;
#endif
