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

static void print_time(std::chrono::system_clock::time_point tp)
{
  std::time_t t = std::chrono::system_clock::to_time_t(tp);
  std::tm tm = *std::localtime(&t);

  std::cout << (tm.tm_year + 1900) << "-"
            << (tm.tm_mon + 1) << "-"
            << tm.tm_mday << " "
            << tm.tm_hour << ":"
            << tm.tm_min << "\n";
}

static void run_example()
{
  cron::Expression expr("*/15 * * * *"); // every 15 minutes

  auto now = make_time(2024, 1, 1, 10, 7);

  auto next = expr.next(now);

  std::cout << "Next run:\n";
  print_time(next);
}

int main()
{
  run_example();
  return 0;
}
