# cron

Minimal cron expression parser and next-run scheduler for modern C++.

`cron` provides deterministic parsing of standard 5-field cron expressions and computation of the next scheduled execution time.

Header-only. Zero external dependencies.

## Download

https://vixcpp.com/registry/pkg/gaspardkirira/cron

## Why cron?

Task scheduling appears everywhere:

- Background jobs
- Maintenance tasks
- Log rotation
- Data aggregation
- Email dispatch
- Monitoring systems
- Internal schedulers

Relying on system cron is not always possible:

- Embedded systems
- Windows services
- Cross-platform libraries
- Cloud-native runtimes
- Custom job schedulers

This library provides:

- 5-field cron parsing
- Expression validation
- Time matching
- Next-run calculation
- Deterministic behavior

No external runtime dependency.

No system calls beyond standard time APIs.
No threading.
No background scheduler.

Just explicit cron evaluation primitives.

## Supported format

Standard 5-field format:

```
minute hour day_of_month month day_of_week
```

Examples:

```
* * * * *
*/5 * * * *
30 2 * * *
0 0 1 * *
```

## Supported syntax

- `*`
- `*/n`
- `a`
- `a,b,c`
- `a-b`
- `a-b/n`

### Ranges

| Field         | Min | Max |
|--------------|-----|-----|
| Minute       | 0   | 59  |
| Hour         | 0   | 23  |
| Day of month | 1   | 31  |
| Month        | 1   | 12  |
| Day of week  | 0   | 6   |

## Installation

### Using Vix Registry

```bash
vix add gaspardkirira/cron
vix deps
```

### Manual

```bash
git clone https://github.com/GaspardKirira/cron.git
```

Add the `include/` directory to your project.

### Dependency

Requires C++17 or newer. No external dependencies.

## Quick examples

### Match time

```cpp
#include <cron/cron.hpp>
#include <chrono>
#include <iostream>

int main()
{
    cron::Expression expr("5 * * * *");

    auto now = std::chrono::system_clock::now();

    if (expr.matches(now))
        std::cout << "Runs now\n";
}
```

### Compute next run

```cpp
#include <cron/cron.hpp>
#include <chrono>
#include <iostream>

int main()
{
    cron::Expression expr("*/15 * * * *");

    auto now = std::chrono::system_clock::now();
    auto next = expr.next(now);

    std::time_t t = std::chrono::system_clock::to_time_t(next);
    std::cout << std::ctime(&t);
}
```

### Daily schedule

```cpp
#include <cron/cron.hpp>
#include <chrono>

int main()
{
    cron::Expression expr("30 2 * * *"); // 02:30 every day
    auto next = expr.next(std::chrono::system_clock::now());
}
```

## API overview

- `cron::Expression(expr_string)`
- `Expression::matches(time_point)`
- `Expression::next(time_point)`

## Semantics

- Time resolution: minutes.
- Uses local time (`std::localtime`).
- `next()` searches forward minute-by-minute.
- Maximum search window: 1 year.
- Throws if expression is invalid.
- Throws if no execution time found within 1 year.
- AND semantics across all fields.

## Complexity

| Operation         | Time complexity |
|------------------|-----------------|
| Parse expression  | O(1)            |
| Match time        | O(1)            |
| Next run          | O(N)            |

Where `N` is the number of minutes scanned (bounded to one year).

## Design principles

- Deterministic behavior
- Minimal implementation
- No runtime scheduler
- No background threads
- Header-only simplicity
- Predictable performance

This library provides evaluation primitives only.

If you need:

- Persistent job storage
- Thread pool execution
- Distributed scheduling
- Cron daemon replacement
- Time zone management

Build them on top of this layer.

## Tests

Run:

```bash
vix build
vix test
```

Tests verify:

- Expression parsing
- Field matching
- Step handling
- Range handling
- Next-run calculation
- Invalid expression detection

## License

MIT License\
Copyright (c) Gaspard Kirira

