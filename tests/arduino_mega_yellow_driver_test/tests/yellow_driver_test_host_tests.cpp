#include <cassert>
#include "yellow_driver_test_logic.hpp"

int main()
{
  using namespace yellow_driver_test;
  uint16_t duty = 0U;
  assert(parsePercent("20.5", duty) && duty == 205U);
  assert(parsePercent("50", duty) && duty == 500U);
  assert(!parsePercent("50.1", duty));
  assert(!parsePercent("20.55", duty));
  assert(isDutyValid(500U));
  assert(!isDutyValid(501U));
  assert(dutyToCompare(0U) == 0U);
  assert(dutyToCompare(500U) == 124U);
  return 0;
}
