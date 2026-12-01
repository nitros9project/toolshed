/* TinyTest: A really really really tiny and simple no-hassle C unit-testing framework.
 *
 * Features:
 *   - No library dependencies. Not even itself. Just a header file.
 *   - Simple ANSI C. Should work with virtually every C or C++ compiler on
 *     virtually any platform.
 *   - Reports assertion failures, including expressions and line numbers.
 *   - Stops test on first failed assertion.
 *   - ANSI color output for maximum visibility.
 *   - Easy to embed in apps for runtime tests (e.g. environment tests).
 *
 * Example Usage:
 *
 *    #include "tinytest.h"
 *    #include "mylib.h"
 *
 *    void test_sheep()
 *    {
 *      ASSERT("Sheep are cool", are_sheep_cool());
 *      ASSERT_EQUALS(4, sheep.legs);
 *    }
 *
 *    void test_cheese()
 *    {
 *      ASSERT("Cheese is tangy", cheese.tanginess > 0);
 *      ASSERT_STRING_EQUALS("Wensleydale", cheese.name);
 *    }
 *
 *    int main()
 *    {
 *      RUN(test_sheep);
 *      RUN(test_cheese);
 *      return TEST_REPORT();
 *    }
 *
 * To run the tests, compile the tests as a binary and run it.
 *
 * Project home page: http://github.com/joewalnes/tinytest
 *
 * 2010, -Joe Walnes <joe@walnes.com> http://joewalnes.com
 */

#ifndef _TINYTEST_INCLUDED
#define _TINYTEST_INCLUDED

#include <stdio.h>
#include <stdlib.h>

/* Main assertion method */
#define ASSERTV(msg, value, expression) if (!tt_assert_v(__FILE__, __LINE__, (msg), value, (#expression), (expression) ? 1 : 0)) return
#define ASSERT(msg, expression) if (!tt_assert(__FILE__, __LINE__, (msg), (#expression), (expression) ? 1 : 0)) return

/* Convenient assertion methods */
/* TODO: Generate readable error messages for assert_equals or assert_str_equals */
#define ASSERT_EQUALS(expected, actual) ASSERTV((#actual), actual, (expected) == (actual))
#define ASSERT_NEQUALS(expected, actual) ASSERTV((#actual), actual, (expected) != (actual))
#define ASSERT_STRING_EQUALS(expected, actual) ASSERT((#actual), strcmp((expected),(actual)) == 0)
#define ASSERT_MEM_EQUALS(expected, actual, size) ASSERT((#actual), memcmp((expected),(actual),(size)) == 0)
/* Floating point values within tolerance of each other. actual is evaluated once. */
#define ASSERT_NEAR(expected, actual, tolerance) ASSERT((#actual), tt_near((expected), (actual), (tolerance)))

static inline int tt_near(double expected, double actual, double tolerance)
{
	double difference = expected - actual;

	return difference <= tolerance && -difference <= tolerance;
}

/* Run a test() function */
#define RUN(test_function) tt_execute((#test_function), (test_function))
#define TEST_REPORT() tt_report()

#define TT_COLOR_CODE 0x1B
#define TT_COLOR_RED "[1;31m"
#define TT_COLOR_GREEN "[1;32m"
#define TT_COLOR_RESET "[0m"

int tt_passes = 0;
int tt_fails = 0;
int tt_current_test_failed = 0;
const char* tt_current_msg = NULL;
long tt_current_value = 0;
const char* tt_current_expression = NULL;
const char* tt_current_file = NULL;
int tt_current_line = 0;

void tt_execute(const char* name, void (*test_function)())
{
  tt_current_test_failed = 0;
  test_function();
  if (tt_current_test_failed) {
    printf("failure: %s:%d: In test %s():\n    %s (%ld) (%s)\n",
      tt_current_file, tt_current_line, name, tt_current_msg, tt_current_value, tt_current_expression);
    tt_fails++;
  } else {
    tt_passes++;
  }
}

/* A failure stays failed, and the first one is what gets reported.  An assertion
   in a helper only returns from the helper, so the test goes on to assert more. */
int tt_assert(const char* file, int line, const char* msg, const char* expression, int pass)
{
  if (!tt_current_test_failed) {
    tt_current_msg = msg;
    tt_current_value = 0;
    tt_current_expression = expression;
    tt_current_file = file;
    tt_current_line = line;
    tt_current_test_failed = !pass;
  }
  return pass;
}

int tt_assert_v(const char* file, int line, const char* msg, long value, const char* expression, int pass)
{
  if (!tt_current_test_failed) {
    tt_current_msg = msg;
    tt_current_value = value;
    tt_current_expression = expression;
    tt_current_file = file;
    tt_current_line = line;
    tt_current_test_failed = !pass;
  }
  return pass;
}

int tt_report(void)
{
  if (tt_fails) {
    printf("%c%sFAILED%c%s [%s] (passed:%d, failed:%d, total:%d)\n",
      TT_COLOR_CODE, TT_COLOR_RED, TT_COLOR_CODE, TT_COLOR_RESET,
      tt_current_file, tt_passes, tt_fails, tt_passes + tt_fails);
    return -1;
  } else {
    printf("%c%sPASSED%c%s [%s] (total:%d)\n",
      TT_COLOR_CODE, TT_COLOR_GREEN, TT_COLOR_CODE, TT_COLOR_RESET,
      tt_current_file, tt_passes);
    return 0;
  }
}

#endif
