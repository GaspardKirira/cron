#include <cron/cron.hpp>
#include <iostream>
#include <chrono>

static std::chrono::system_clock::time_point now_time()
{
  return std::chrono::system_clock::now();
}

static void run_example()
{
  // Every day at 02:30
  cron::Expression expr("30 2 * * *");

  auto now = now_time();
  auto next = expr.next(now);

  std::time_t t = std::chrono::system_clock::to_time_t(next);
  std::tm tm = *std::localtime(&t);

  std::cout << "Next daily run at 02:30:\n";
  std::cout << (tm.tm_year + 1900) << "-"
            << (tm.tm_mon + 1) << "-"
            << tm.tm_mday << " "
            << tm.tm_hour << ":"
            << tm.tm_min << "\n";
}

int main()
{
  run_example();
  return 0;
}
