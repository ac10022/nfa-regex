#include <stdio.h>
#include <stdbool.h>
#include <assert.h>

#include "regex.h"

/*
 * NOTE: this test suite was generated, to source tests which would benefit the development of my library including regular, more difficult and boundary use cases.
 */

void RunTest(Regex* r, const char* expr, const char* str, bool expected) {
    printf("Testing '%s' on %s, should %s... ", str, expr, expected ? "MATCH" : "NOT MATCH");
    bool match = R_IsMatch(r, str);
    assert(match == expected);
    printf("Passed!\n");
}

int main(void) {
    const char* expr;
    Regex* r;

    printf("NORMAL REGEX:\n");

    // 1. Single literal
    expr = "a";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "", false);
    RunTest(r, expr, "b", false);
    RunTest(r, expr, "aa", false);
    RunTest(r, expr, "ab", false);
    R_DestroyRegex(r);

    // 2. Simple Concatenation
    expr = "abc";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "abc", true);
    RunTest(r, expr, "ab", false);
    RunTest(r, expr, "abcd", false);
    RunTest(r, expr, "", false);
    RunTest(r, expr, "a", false);
    R_DestroyRegex(r);

    // 3. Simple Kleene Star
    expr = "a*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "aaaa", true);
    RunTest(r, expr, "b", false);
    RunTest(r, expr, "aaab", false);
    R_DestroyRegex(r);

    // 4. Simple Alternation
    expr = "a|b";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "b", true);
    RunTest(r, expr, "", false);
    RunTest(r, expr, "c", false);
    RunTest(r, expr, "ab", false);
    R_DestroyRegex(r);

    // 5. Mixed Concat and Star
    expr = "ab*c";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "ac", true);
    RunTest(r, expr, "abc", true);
    RunTest(r, expr, "abbbc", true);
    RunTest(r, expr, "ab", false);
    RunTest(r, expr, "a", false);
    R_DestroyRegex(r);

    // 6. Grouped Star
    expr = "(ab)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "ab", true);
    RunTest(r, expr, "abab", true);
    RunTest(r, expr, "a", false);
    RunTest(r, expr, "aba", false);
    R_DestroyRegex(r);

    // 7. Grouped Alternation 
    expr = "a(b|c)d";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "abd", true);
    RunTest(r, expr, "acd", true);
    RunTest(r, expr, "ad", false);
    RunTest(r, expr, "abcd", false);
    RunTest(r, expr, "a", false);
    R_DestroyRegex(r);


    printf("HARDER REGEX:\n");

    // 8. The original test
    expr = "(a|b)*abb";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "abb", true);
    RunTest(r, expr, "aabb", true);
    RunTest(r, expr, "bababb", true);
    RunTest(r, expr, "ab", false);
    RunTest(r, expr, "abba", false);
    R_DestroyRegex(r);

    // 9. Multiple Alternations
    expr = "a|b|c";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "b", true);
    RunTest(r, expr, "c", true);
    RunTest(r, expr, "", false);
    RunTest(r, expr, "ab", false);
    R_DestroyRegex(r);

    // 10. Sequential Stars
    expr = "a*b*c*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "aabbbc", true);
    RunTest(r, expr, "ac", true);
    RunTest(r, expr, "ba", false);
    R_DestroyRegex(r);

    // 11. Multi-Group Alternation
    expr = "(a|b)(c|d)";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "ac", true);
    RunTest(r, expr, "ad", true);
    RunTest(r, expr, "bd", true);
    RunTest(r, expr, "abcd", false);
    RunTest(r, expr, "a", false);
    R_DestroyRegex(r);

    // 12. Grouped Multi-Character Alternation
    expr = "(ab|cd)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "ab", true);
    RunTest(r, expr, "cdabcd", true);
    RunTest(r, expr, "ac", false);
    RunTest(r, expr, "abcdabcdc", false);
    R_DestroyRegex(r);

    // 13. Complex nesting
    expr = "a(b|c)*d";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "ad", true);
    RunTest(r, expr, "abd", true);
    RunTest(r, expr, "acbcd", true);
    RunTest(r, expr, "a", false);
    RunTest(r, expr, "d", false);
    R_DestroyRegex(r);

    // 14. Nested Stars
    expr = "((a|b)*)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "ababa", true);
    RunTest(r, expr, "c", false);
    RunTest(r, expr, "abc", false);
    R_DestroyRegex(r);


    printf("BOUNDARY CASES:\n");

    // 15. Deep sequential nesting (stress testing recursive splits)
    expr = "a(b(c)*)*d";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "ad", true);
    RunTest(r, expr, "abd", true);
    RunTest(r, expr, "abccd", true);
    RunTest(r, expr, "abcbcd", true);
    RunTest(r, expr, "acd", false);
    R_DestroyRegex(r);

    // 16. Extremely wide trees
    expr = "(a|b|c|d|e)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "abcde", true);
    RunTest(r, expr, "edcba", true);
    RunTest(r, expr, "aabce", true);
    RunTest(r, expr, "f", false);
    R_DestroyRegex(r);

    // 17. Epsilon recursion traps
    expr = "(a*)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "aaaa", true);
    RunTest(r, expr, "b", false);
    RunTest(r, expr, "ab", false);
    R_DestroyRegex(r);

    // 18. Split over Epsilon branches
    expr = "a*|b*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "bb", true);
    RunTest(r, expr, "ab", false);
    RunTest(r, expr, "ba", false);
    R_DestroyRegex(r);

    // 19. Combinations of optional endings and middle bounds
    expr = "(a|b)*c(d|e)*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "c", true);
    RunTest(r, expr, "ac", true);
    RunTest(r, expr, "bce", true);
    RunTest(r, expr, "abcde", true);
    RunTest(r, expr, "", false);
    R_DestroyRegex(r);

    // 20. Excessive un-grouped Stars (NFA state tracker explosion test)
    expr = "a*a*a*";
    r = R_MakeRegex(expr);
    RunTest(r, expr, "", true);
    RunTest(r, expr, "a", true);
    RunTest(r, expr, "aaa", true);
    RunTest(r, expr, "aaaaaa", true);
    RunTest(r, expr, "b", false);
    R_DestroyRegex(r);

    printf("\nAll tests completed successfully.\n");
    return 0;
}