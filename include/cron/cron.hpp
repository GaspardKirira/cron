#ifndef CRON_CRON_HPP
#define CRON_CRON_HPP

/**
 * @file cron.hpp
 * @brief Minimal cron expression parser and next-run scheduler.
 *
 * This header provides a small, deterministic cron parser for the classic
 * 5-field format (no seconds):
 *
 * @code
 * minute hour day_of_month month day_of_week
 * @endcode
 */

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace cron
{
  namespace detail
  {
    /**
     * @brief Split a string_view by a delimiter.
     *
     * This helper is deterministic and intentionally minimal.
     * It ignores empty tokens so consecutive delimiters do not create empty
     * fields (useful for parsing expressions with multiple spaces).
     *
     * @param s Input string (view).
     * @param delim Delimiter character.
     * @return Vector of tokens (non-empty).
     */
    inline std::vector<std::string> split(std::string_view s, char delim)
    {
      std::vector<std::string> out;

      // Avoid "most vexing parse" by using braces.
      std::stringstream ss{std::string(s)};
      std::string item;

      while (std::getline(ss, item, delim))
      {
        if (!item.empty())
          out.push_back(item);
      }

      return out;
    }

    /**
     * @brief Parse an integer or throw a cron-specific error.
     * @param s Integer string.
     * @return Parsed integer.
     * @throws std::runtime_error on invalid integer.
     */
    inline int to_int(const std::string &s)
    {
      try
      {
        std::size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size())
          throw std::runtime_error("cron: invalid integer");
        return v;
      }
      catch (...)
      {
        throw std::runtime_error("cron: invalid integer");
      }
    }

    /**
     * @brief Represents one cron field as a bitset of allowed values.
     *
     * The storage is fixed-size for simplicity and determinism.
     * The array size is 60, which covers minute/hour, and is also enough for
     * day-of-month (<=31), month (<=12), and day-of-week (<=6).
     */
    struct Field
    {
      int min;
      int max;
      std::array<bool, 60> values{};

      /**
       * @brief Construct a field with a min/max inclusive range.
       * @param min_v Minimum allowed value.
       * @param max_v Maximum allowed value.
       */
      Field(int min_v, int max_v)
          : min(min_v), max(max_v)
      {
        values.fill(false);
      }

      /**
       * @brief Check whether a value matches this field.
       * @param v Value to test.
       * @return true if allowed, false otherwise.
       */
      bool match(int v) const
      {
        if (v < min || v > max)
          return false;
        return values[static_cast<std::size_t>(v)];
      }

      /**
       * @brief Allow all values in [min, max].
       */
      void set_all()
      {
        for (int i = min; i <= max; ++i)
          values[static_cast<std::size_t>(i)] = true;
      }

      /**
       * @brief Allow a single value.
       * @param v Value to allow.
       * @throws std::runtime_error if out of range.
       */
      void set(int v)
      {
        if (v < min || v > max)
          throw std::runtime_error("cron: value out of range");
        values[static_cast<std::size_t>(v)] = true;
      }

      /**
       * @brief Allow a range [a, b] with a step.
       * @param a Range start (inclusive).
       * @param b Range end (inclusive).
       * @param step Step (>= 1).
       * @throws std::runtime_error on invalid range.
       */
      void set_range(int a, int b, int step)
      {
        if (step <= 0)
          throw std::runtime_error("cron: invalid step");
        if (a > b)
          throw std::runtime_error("cron: invalid range");

        for (int i = a; i <= b; i += step)
          set(i);
      }
    };

    /**
     * @brief Parse a single cron field token into a Field.
     *
     */
    inline void parse_field(const std::string &token, Field &field)
    {
      if (token == "*")
      {
        field.set_all();
        return;
      }

      auto parts = split(token, ',');

      for (const auto &part : parts)
      {
        auto slash = part.find('/');
        std::string base = part;
        int step = 1;

        if (slash != std::string::npos)
        {
          base = part.substr(0, slash);
          step = to_int(part.substr(slash + 1));
          if (step <= 0)
            throw std::runtime_error("cron: invalid step");
        }

        if (base == "*")
        {
          field.set_range(field.min, field.max, step);
          continue;
        }

        auto dash = base.find('-');
        if (dash != std::string::npos)
        {
          int a = to_int(base.substr(0, dash));
          int b = to_int(base.substr(dash + 1));
          field.set_range(a, b, step);
        }
        else
        {
          int v = to_int(base);
          field.set_range(v, v, step);
        }
      }
    }

    /**
     * @brief Split an expression into exactly 5 cron fields.
     *
     * This ignores repeated spaces and trims empty segments.
     *
     * @param expr Cron expression (5-field).
     * @return Vector of 5 tokens.
     * @throws std::runtime_error if token count is not 5.
     */
    inline std::vector<std::string> split_5_fields(std::string_view expr)
    {
      // First split by space, then filter empties (already done by split()).
      auto tokens = split(expr, ' ');
      if (tokens.size() != 5)
        throw std::runtime_error("cron: expression must have 5 fields");
      return tokens;
    }

  } // namespace detail

  /**
   * @brief Parsed cron expression (5-field) with matching and next-run search.
   */
  class Expression
  {
  public:
    /**
     * @brief Parse a cron expression.
     *
     * Expression format:
     * @code
     * minute hour day_of_month month day_of_week
     * @endcode
     *
     * Ranges:
     * - minute: 0-59
     * - hour: 0-23
     * - day_of_month: 1-31
     * - month: 1-12
     * - day_of_week: 0-6 (0=Sunday)
     *
     * @param expr Cron expression.
     * @throws std::runtime_error on invalid syntax or invalid values.
     */
    explicit Expression(std::string_view expr)
        : minute_(0, 59),
          hour_(0, 23),
          dom_(1, 31),
          month_(1, 12),
          dow_(0, 6)
    {
      auto tokens = detail::split_5_fields(expr);

      detail::parse_field(tokens[0], minute_);
      detail::parse_field(tokens[1], hour_);
      detail::parse_field(tokens[2], dom_);
      detail::parse_field(tokens[3], month_);
      detail::parse_field(tokens[4], dow_);
    }

    /**
     * @brief Check whether this expression matches a given time point.
     *
     * Uses local time conversion (`std::localtime`).
     *
     * @param tp Time point to test.
     * @return true if matches, false otherwise.
     */
    bool matches(std::chrono::system_clock::time_point tp) const
    {
      std::time_t t = std::chrono::system_clock::to_time_t(tp);
      std::tm tm = *std::localtime(&t);

      return minute_.match(tm.tm_min) &&
             hour_.match(tm.tm_hour) &&
             dom_.match(tm.tm_mday) &&
             month_.match(tm.tm_mon + 1) &&
             dow_.match(tm.tm_wday);
    }

    /**
     * @brief Compute the next time point that matches the expression.
     *
     * Starts at `from + 1 minute` and scans forward minute-by-minute, up to
     * a maximum of 1 year (525600 minutes).
     *
     * @param from Starting time point (exclusive).
     * @return Next matching time point.
     * @throws std::runtime_error if no match found within 1 year.
     */
    std::chrono::system_clock::time_point next(
        std::chrono::system_clock::time_point from) const
    {
      using namespace std::chrono;

      auto tp = from + minutes(1);

      for (int i = 0; i < 525600; ++i)
      {
        if (matches(tp))
          return tp;

        tp += minutes(1);
      }

      throw std::runtime_error("cron: no next run found within 1 year");
    }

  private:
    detail::Field minute_;
    detail::Field hour_;
    detail::Field dom_;
    detail::Field month_;
    detail::Field dow_;
  };

} // namespace cron

#endif // CRON_CRON_HPP
