#ifndef REGEX_H
#define REGEX_H

#include <stdbool.h>

typedef struct Regex Regex;

Regex* R_MakeRegex(const char* expr);
void R_DestroyRegex(Regex* regex);
bool R_IsMatch(Regex* regex, const char* str);

#endif