
#ifndef RT_THREAD_H
#define RT_THREAD_H

#include <functional>
#include <thread>

class rt_thread {
public:
  rt_thread(const rt_thread &) = delete;
  rt_thread &operator=(const rt_thread &) = delete;

  template <typename Callable, typename... Args>
  constexpr explicit rt_thread(const char *thread_name, int priority,
                               Callable &&f, Args &&... args)
      : func_([this, thread_name, priority,
               func = std::bind(std::forward<Callable>(f),
                                std::forward<Args>(args)...)]() {
          attach_self(thread_name, priority);
          std::invoke(func);
        }) {
    create_thread(thread_name, priority);
  }

  template <typename Callable, typename... Args>
  constexpr explicit rt_thread(const char *thread_name, Callable &&f,
                               Args &&... args)
      : rt_thread(thread_name, 50, std::forward<Callable>(f),
                  std::forward<Args>(args)...) {}

  ~rt_thread() {
    if (joinable()) {
      join();
    }
  }

  void join();
  bool joinable();
  void detach();

private:
  int create_thread(const char *name, int priority);
  int attach_self(const char *name, int priority);

#ifdef _WIN32
  std::thread id_;
#else
  static void *func_ptr(void *);
  pthread_t id_ = 0;
#endif
  std::function<void()> func_;
};

#endif /* RT_THREAD_H */
