#include "regex.h"
#include <stdio.h>

/*
 * Simple demo program to illustrate library usage
 */

int main(void) {
    Regex* r = R_MakeRegex("(h|c|f|r)at");

    size_t word_count = 9;
    const char* words[] = {
        "hat",
        "cat",
        "rat",
        "fat",
        "bat",
        "mat",
        "pat",
        "lat",
        "vat"
    };

    for (size_t i = 0; i < word_count; i++)
    {
        const char* word = words[i];
        if (R_IsMatch(r, word)) printf("%s\n", word);
    }

    R_DestroyRegex(r);
}