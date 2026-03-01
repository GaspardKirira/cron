#include <cron/cron.hpp>
#include <cassert>
#include <iostream>

static std::chrono::system_clock::time_point make_time(
    int year, int mon, int day, int hour, int min)
{
  std::tm tm{};
  tm.tm_year = year - 1900;
  tm.tm_mon = mon - 1;
  tm.tm_mday = day;
  tm.tm_hour = hour;
  tm.tm_min = min;
  tm.tm_sec = 0;
  return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

static void test_simple_match()
{
  cron::Expression expr("* * * * *");

  auto tp = make_time(2024, 1, 1, 10, 5);
  assert(expr.matches(tp));
}

static void test_specific_minute()
{
  cron::Expression expr("5 * * * *");

  auto tp1 = make_time(2024, 1, 1, 10, 5);
  auto tp2 = make_time(2024, 1, 1, 10, 6);

  assert(expr.matches(tp1));
  assert(!expr.matches(tp2));
}

static void test_next_run()
{
  cron::Expression expr("*/10 * * * *");

  auto tp = make_time(2024, 1, 1, 10, 3);
  auto next = expr.next(tp);

  std::time_t t = std::chrono::system_clock::to_time_t(next);
  std::tm tm = *std::localtime(&t);

  assert(tm.tm_min == 10);
}

int main()
{
  test_simple_match();
  test_specific_minute();
  test_next_run();

  std::cout << "cron: all tests passed\n";
  return 0;
}
