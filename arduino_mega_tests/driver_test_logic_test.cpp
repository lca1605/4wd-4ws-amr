#include <cassert>

#include "driver_test_logic.hpp"

int main()
{
  assert(driver_test_logic::dutyPermilleToCompare(0, 99) == 0);
  assert(driver_test_logic::dutyPermilleToCompare(50, 99) == 5);
  assert(driver_test_logic::dutyPermilleToCompare(300, 99) == 30);
  assert(driver_test_logic::dutyPermilleToCompare(1000, 99) == 99);
  assert(driver_test_logic::dutyPermilleToCompare(500, 249) == 125);
  assert(driver_test_logic::rampToward(0, 30, 10) == 10);
  assert(driver_test_logic::rampToward(25, 30, 10) == 30);
  assert(driver_test_logic::rampToward(30, 0, 10) == 20);
  assert(driver_test_logic::rampToward(5, 0, 10) == 0);
  assert(driver_test_logic::rampToward(498, 500, 2) == 500);
  return 0;
}
