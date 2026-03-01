#include <cron/cron.hpp>
#include <iostream>
#include <chrono>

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

static void run_example()
{
  cron::Expression expr("5 * * * *"); // minute 5 of every hour

  auto tp = make_time(2024, 1, 1, 10, 5);
  auto tp2 = make_time(2024, 1, 1, 10, 6);

  std::cout << "Matches 10:05 ? "
            << (expr.matches(tp) ? "yes" : "no") << "\n";

  std::cout << "Matches 10:06 ? "
            << (expr.matches(tp2) ? "yes" : "no") << "\n";
}

int main()
{
  run_example();
  return 0;
}
