
#include "timer_rt_thread.h"

#include <stdint.h>
#include <time.h>

inline void timespec_add_us(timespec &t, uint64_t us) {
  t.tv_sec += (us / 1000000);
  t.tv_nsec += (us % 1000000) * 1000;
  int s = t.tv_nsec / 1000000000;
  if (s > 0) {
    t.tv_sec += s;
    t.tv_nsec %= 1000000000;
  }
}

inline void timespec_add_ms(timespec &t, uint64_t ms) {
  timespec_add_us(t, ms * 1000);
}

inline uint64_t timespec_diff_us(const timespec &now, const timespec &before) {
  return (now.tv_sec - before.tv_sec) * 1000000 +
         (now.tv_nsec - before.tv_nsec) / 1000;
}

inline uint64_t timespec_diff_ms(const timespec &now, const timespec &before) {
  return (now.tv_sec - before.tv_sec) * 1000 +
         (now.tv_nsec - before.tv_nsec) / 1000000;
}

inline void calc_state(RunState &state, const timespec &now,
                       const timespec &before) {
  state.current_us = timespec_diff_us(now, before);
  if (state.current_us == 0) {
    return;
  }
  if (state.min_us == 0) {
    state.min_us = state.max_us = state.current_us;
  } else {
    state.min_us = std::min(state.min_us, state.current_us);
    state.max_us = std::max(state.max_us, state.current_us);
  }
}

inline bool operator<(const timespec &lhs, const timespec &rhs) {
  if (lhs.tv_sec == rhs.tv_sec)
    return lhs.tv_nsec < rhs.tv_nsec;
  else
    return lhs.tv_sec < rhs.tv_sec;
}

inline timespec operator+(const timespec &lhs, const timespec &rhs) {
  timespec re;
  re.tv_sec = lhs.tv_sec + rhs.tv_sec;
  re.tv_nsec = lhs.tv_nsec + rhs.tv_nsec;
  while (re.tv_nsec >= 1000000000) {
    re.tv_sec++;
    re.tv_nsec -= 1000000000;
  }
  return re;
}

#ifndef NO_EVL_THREAD
#include <evl/clock.h>
#include <evl/proxy.h>
#include <evl/thread.h>
#include <evl/timer.h>

void timer_rt_thread::timer_loop(std::function<void(int)> f, int interval_us) {
  itimerspec value = {}, ovalue;

  /* Create a timer on the built-in monotonic clock. */
  auto tmfd = evl_new_timer(EVL_CLOCK_MONOTONIC);

  /* Set up a x Hz periodic timer. */
  int ret = evl_read_clock(EVL_CLOCK_MONOTONIC, &value.it_value);
  if (ret) {
    fprintf(stderr, "evl_read_clock error %d\n", ret);
  }
  /* EVL always uses absolute timeouts, add x to the current date */
  timespec_add_us(value.it_value, interval_us);
  timespec_add_us(value.it_interval, interval_us);
  ret = evl_set_timer(tmfd, &value, &ovalue);
  if (ret) {
    fprintf(stderr, "evl_set_timer error %d\n", ret);
  }

  // evl_printf("now: %lld.%09ld\n", value.it_interval.tv_sec,
  // value.it_interval.tv_nsec);
  timespec last = {};
  for (; running_;) {
    /* Wait for the next tick to be notified. */
    uint64_t ticks = 0;
    ret = oob_read(tmfd, &ticks, sizeof(ticks));
    {
      timespec before, now;
      evl_read_clock(EVL_CLOCK_MONOTONIC, &before);
      if (f)
        f(ticks);
      evl_read_clock(EVL_CLOCK_MONOTONIC, &now);

      calc_state(app_state_, now, before);
      if (!(last.tv_sec == 0 && last.tv_nsec == 0)) {
        calc_state(timer_state_, before, last);
        if (timer_state_.current_us < 100) {
          evl_usleep(100);
        }
      }
      last = before;
    }
  }

  /* Disable the timer (not required if closing). */
  value.it_interval.tv_sec = 0;
  value.it_interval.tv_nsec = 0;
  ret = evl_set_timer(tmfd, &value, NULL);
}

#else  // NO_EVL_THREAD
int wait_interval(itimerspec &t) {
  int ticks = 0;
  timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  while (t.it_value < now) {
    t.it_value = t.it_value + t.it_interval;
    ticks++;
  }

  clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t.it_value, NULL);
  return ticks;
}

void timer_rt_thread::timer_loop(std::function<void(int)> f, int interval_us) {
  itimerspec value = {};

  /* Set up a x Hz periodic timer. */
  clock_gettime(CLOCK_MONOTONIC, &value.it_value);
  timespec_add_us(value.it_value, interval_us);
  timespec_add_us(value.it_interval, interval_us);

  timespec last = {};
  for (; running_;) {
    /* Wait for the next tick to be notified. */
    int ticks = wait_interval(value);
    {
      timespec before, now;
      clock_gettime(CLOCK_MONOTONIC, &before);
      if (f)
        f(ticks);
      clock_gettime(CLOCK_MONOTONIC, &now);

      calc_state(app_state_, now, before);
      if (!(last.tv_sec == 0 && last.tv_nsec == 0)) {
        calc_state(timer_state_, before, last);
        if (timer_state_.current_us < 100) {
          // usleep(100);
        }
      }
      last = before;
    }
  }
}
#endif // NO_EVL_THREAD
