
#include "gtest/gtest.h"

#include "timer_rt_thread.h"

TEST(TestSuitName, TestName) {
  int count1 = 0;
  timer_rt_thread t =
      timer_rt_thread("test", 1000000, [&t, &count1](int ticks) {
        auto &count = count1;
        if (ticks > 1) {
          fprintf(stdout, "timer overrun! %d ticks late\n", ticks - 1);
        }
        printf("timer_state us: %07dus, min: %07dus, max %07dus; ",
               t.timer_state().current_us, t.timer_state().min_us,
               t.timer_state().max_us);
        printf("current us: %dus, min: %dus, max %dus\n",
               t.app_state().current_us, t.app_state().min_us,
               t.app_state().max_us);
        if (count++ > 10) {
          t.exit();
        }
      });

  int count2 = 0;
  timer_rt_thread tt =
      timer_rt_thread("test", 1000000, [&tt, &count2](int ticks) {
        auto &t = tt;
        auto &count = count2;
        if (ticks > 1) {
          fprintf(stdout, "timer overrun! %d ticks late\n", ticks - 1);
        }
        printf("1timer_state us: %07dus, min: %07dus, max %07dus; ",
               t.timer_state().current_us, t.timer_state().min_us,
               t.timer_state().max_us);
        printf("1current us: %dus, min: %dus, max %dus\n",
               t.app_state().current_us, t.app_state().min_us,
               t.app_state().max_us);
        if (count++ > 10) {
          t.exit();
        }
      });
  tt.thread().join();
  t.thread().join();
  return 0;
}