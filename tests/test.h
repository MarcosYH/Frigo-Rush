#ifndef FR_TEST_H
#define FR_TEST_H

/* Mini framework de tests : CHECK enregistre l'échec sans arrêter le test. */

#include <stdio.h>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        g_checks++;                                                          \
        if (!(cond)) {                                                       \
            g_failures++;                                                    \
            fprintf(stderr, "    ECHEC %s:%d : %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

#define RUN(test_fn)                                                         \
    do {                                                                     \
        int before_ = g_failures;                                            \
        test_fn();                                                           \
        printf("  %s %s\n", g_failures == before_ ? "ok  " : "FAIL", #test_fn); \
    } while (0)

#define TEST_SUMMARY(suite)                                                  \
    (printf("%s : %d verifications, %d echec(s)\n\n", suite, g_checks, g_failures), \
     g_failures == 0 ? 0 : 1)

#endif
