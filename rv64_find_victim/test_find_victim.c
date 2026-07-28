#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

extern uint64_t find_victim(const uint64_t *timestamp,
                            uint64_t number_of_ways,
                            uint64_t last_way);

struct test_case {
  const char *name;
  uint64_t timestamp[8];
  uint64_t number_of_ways;
  uint64_t last_way;
  uint64_t expected;
};

int main(void) {
  const struct test_case tests[] = {
      {
          "PDF example: nearest of ways 1 and 6",
          {850, 100, 640, 720, 910, 980, 120, 770},
          8,
          5,
          6,
      },
      {
          "oldest wins when it is closer",
          {900, 100, 640, 720, 910, 980, 120, 770},
          8,
          3,
          1,
      },
      {
          "older candidate wins an equal-distance tie",
          {900, 100, 640, 720, 910, 120, 200, 770},
          8,
          3,
          1,
      },
      {
          "scan keeps the two smallest timestamps",
          {50, 40, 30, 20, 900, 800, 700, 600},
          8,
          0,
          2,
      },
      {
          "two-way set",
          {100, 50, 0, 0, 0, 0, 0, 0},
          2,
          1,
          1,
      },
      {
          "one-way defensive case",
          {7, 0, 0, 0, 0, 0, 0, 0},
          1,
          0,
          0,
      },
      {
          "zero-way defensive case",
          {0, 0, 0, 0, 0, 0, 0, 0},
          0,
          0,
          0,
      },
  };

  unsigned failures = 0;
  for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
    uint64_t actual = find_victim(tests[i].timestamp, tests[i].number_of_ways,
                                  tests[i].last_way);
    int pass = actual == tests[i].expected;
    printf("[%s] %-42s expected=%" PRIu64 " actual=%" PRIu64 "\n",
           pass ? "PASS" : "FAIL", tests[i].name, tests[i].expected, actual);
    failures += !pass;
  }

  printf("\n%u/%zu tests passed\n", (unsigned)(sizeof(tests) / sizeof(tests[0]) -
                                                failures),
         sizeof(tests) / sizeof(tests[0]));
  return failures == 0 ? 0 : 1;
}
