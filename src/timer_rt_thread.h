
#ifndef TIMER_RT_THREAD_H
#define TIMER_RT_THREAD_H

#include "rt_thread.h"

struct RunState {
  int min_us;
  int max_us;
  int current_us;
};

class timer_rt_thread {
public:
  using loop_func = std::function<void(int)>;
  template <typename Call, typename... Args>
  constexpr explicit timer_rt_thread(const char *thread_name, int interval_us,
                                     int priority, Call &&f, Args &&... args)
      : thread_(thread_name, priority, &timer_rt_thread::timer_loop, this,
                loop_func(std::forward<Call>(f), std::forward<Args>(args)...),
                interval_us) {}

  template <typename Call, typename... Args>
  constexpr explicit timer_rt_thread(const char *thread_name, int interval_us,
                                     Call &&f, Args &&... args)
      : thread_(thread_name, &timer_rt_thread::timer_loop, this,
                loop_func(std::forward<Call>(f), std::forward<Args>(args)...),
                interval_us) {}

  ~timer_rt_thread() { exit(); }

  timer_rt_thread(timer_rt_thread &) = delete;
  timer_rt_thread &operator=(timer_rt_thread &) = delete;

  void exit() { running_ = false; }
  rt_thread &thread() { return thread_; }

  const RunState &app_state() const { return app_state_; }
  const RunState &timer_state() const { return timer_state_; }

private:
  void timer_loop(loop_func f, int interval_us);
  rt_thread thread_;
  bool running_ = true;
  RunState app_state_ = {};
  RunState timer_state_ = {};
};

#endif /* TIMER_RT_THREAD_H */
