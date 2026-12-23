// Functions of the library that a program declares by hand.
#pragma once

#include <stdio.h>

typedef struct Token Token;
typedef struct Type Type;

void learn_known_functions(void);
void forget_own_functions(FILE *fp);  // Those that the program defines itself.
Type *known_function(Type *type, const Token *ident);
