/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_framework.h
 * Description: Minimal header-only test framework: per-file case tables,
 *              longjmp-based test abort on failure, hex-diff output.
 *              Usage (each test module exposes run_<mod>_tests()):
 *                static const tf_case cases[] = {{"name", fn}, ...};
 *                int run_x_tests(void) { TF_RUN(cases); return TF_SUMMARY(); }
 *-----------------------------------------------------------------------------
 */

#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <string.h>
#include <setjmp.h>

typedef void (*tf_test_fn)(void);

typedef struct
{
    const char* name;
    tf_test_fn  fn;
} tf_case;

static jmp_buf tf_jmp;
static int     tf_failures;
static int     tf_tests;
static const char* tf_current;

/*abort the current test; the rest of the suite keeps running*/
#define TF_FAIL(fmt, ...)                                                    \
    do {                                                                     \
        printf("      FAIL %s:%d: " fmt "\n", __FILE__, __LINE__,            \
               ##__VA_ARGS__);                                               \
        longjmp(tf_jmp, 1);                                                  \
    } while(0)

#define TF_ASSERT_TRUE(cond)                                                 \
    do {                                                                     \
        if((cond) == 0) { TF_FAIL("%s is false", #cond); }                   \
    } while(0)

#define TF_ASSERT_EQ(a, b)                                                   \
    do {                                                                     \
        long _a = (long)(a);                                                 \
        long _b = (long)(b);                                                 \
        if(_a != _b) { TF_FAIL("%s == %s -> %ld != %ld", #a, #b, _a, _b); }  \
    } while(0)

#define TF_ASSERT_MEM(got, exp, len)                                         \
    do {                                                                     \
        const unsigned char* _g = (const unsigned char*)(got);               \
        const unsigned char* _e = (const unsigned char*)(exp);               \
        size_t _n = (size_t)(len);                                           \
        size_t _i;                                                           \
        if(memcmp(_g, _e, _n) != 0)                                          \
        {                                                                    \
            printf("      FAIL %s:%d: memory differs\n", __FILE__, __LINE__);\
            printf("        got:");                                          \
            for(_i = 0U; _i < _n; _i++) { printf(" %02X", _g[_i]); }         \
            printf("\n        exp:");                                        \
            for(_i = 0U; _i < _n; _i++) { printf(" %02X", _e[_i]); }         \
            printf("\n");                                                    \
            longjmp(tf_jmp, 1);                                              \
        }                                                                    \
    } while(0)

#define TF_RUN(cases)                                                        \
    do {                                                                     \
        size_t _i;                                                           \
        for(_i = 0U; _i < (sizeof(cases) / sizeof(cases[0U])); _i++)         \
        {                                                                    \
            tf_current = cases[_i].name;                                     \
            tf_tests++;                                                      \
            printf("[RUN ] %s\n", tf_current);                               \
            if(setjmp(tf_jmp) == 0)                                          \
            {                                                                \
                cases[_i].fn();                                              \
                printf("[PASS] %s\n", tf_current);                           \
            }                                                                \
            else                                                             \
            {                                                                \
                tf_failures++;                                               \
            }                                                                \
        }                                                                    \
    } while(0)

#define TF_SUMMARY()                                                         \
    (printf("%d tests, %d failures\n", tf_tests, tf_failures), tf_failures)

#endif /* TEST_FRAMEWORK_H */
