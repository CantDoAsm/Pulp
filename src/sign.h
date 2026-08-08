#ifndef SIGN_H
#define SIGN_H

typedef enum {
    SI_JMP = 1,
    SI_WJMP = 2
} sign_t;
typedef struct {
    sign_t type;
    const char *text;
} Sign;
#endif