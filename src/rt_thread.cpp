
#include "rt_thread.h"

#ifdef _WIN32
int rt_thread::create_thread(const char *name, int priority) {
  id_ = std::thread(std::move(func_));
  return 0;
}

int rt_thread::attach_self(const char *name, int priority) {
  static int count = 0;
  char thread_name[16];
  snprintf(thread_name, sizeof(thread_name), "rt%u:%s:%d", count++, name,
           priority);
  return 0;
}

void rt_thread::join() { id_.joint(); }

bool rt_thread::joinable() { return id_.joinable(); }

void rt_thread::detach() { id_.detach(); }

#else

#include <pthread.h>
#include <string.h>
#include <sys/mman.h>

#ifndef NO_EVL_THREAD
#include <evl/evl.h>
#else
#include <stdio.h>
#include <unistd.h>
#endif

#define PTHREAD_STACK_DEFAULT 65536

#ifndef NO_EVL_THREAD

#undef PTHREAD_STACK_DEFAULT
#define PTHREAD_STACK_DEFAULT EVL_STACK_DEFAULT

namespace {
struct InitializeStruct {
  InitializeStruct() {
    int ret = evl_init();
    if (ret < 0) {
      fprintf(stderr, "evl_init failed: %d\n", ret);
    }
  }
};
} // namespace

int rt_thread::attach_self(const char *name, int priority) {
  static int count = 0;
  int ret = evl_attach_self("evl%u:%s:%d", ++count, name, priority);
  if (ret < 0) {
    fprintf(stderr, "evl_attach_self error %d\n", ret);
    return -1;
  }
  return 0;
}

#else
namespace {
struct InitializeStruct {
  InitializeStruct() {
    int ret = mlockall(MCL_CURRENT | MCL_FUTURE);
    if (ret < 0) {
      fprintf(stderr, "mlockall failed: %d\n", ret);
    }
  }
};
} // namespace

int rt_thread::attach_self(const char *name, int priority) {
  static int count = 0;
  char thread_name[16];
  snprintf(thread_name, sizeof(thread_name), "rt%u:%s:%d", count++, name,
           priority);
  int ret = pthread_setname_np(id_, thread_name);
  if (ret) {
    fprintf(stderr, "set pthread name failed %d\n", ret);
    return ret;
  }
  return 0;
}

#endif // NO_EVL_THREAD

namespace {
static void parse_cpu_list(const char *path, cpu_set_t *cpuset) {
  char *p, *range, *range_p = NULL, *id, *id_r;
  int start, end, cpu;
  char buf[BUFSIZ];
  FILE *fp;

  CPU_ZERO(cpuset);

  fp = fopen(path, "r");
  if (fp == NULL)
    return;

  if (!fgets(buf, sizeof(buf), fp))
    goto out;

  p = buf;
  while ((range = strtok_r(p, ",", &range_p)) != NULL) {
    if (*range == '\0' || *range == '\n')
      goto next;
    end = -1;
    id = strtok_r(range, "-", &id_r);
    if (id) {
      start = atoi(id);
      id = strtok_r(NULL, "-", &id_r);
      if (id)
        end = atoi(id);
      else if (end < 0)
        end = start;
      for (cpu = start; cpu <= end; cpu++)
        CPU_SET(cpu, cpuset);
    }
  next:
    p = NULL;
  }
out:
  fclose(fp);
}

struct CpuStruct {
  CpuStruct() { parse_cpu_list("/sys/devices/system/cpu/isolated", &cpu_list); }

  int get_next_cpu(pthread_attr_t &attr) {
    if (CPU_COUNT(&cpu_list)) {
      int ret = pthread_attr_setaffinity_np(&attr, sizeof(cpu_list), &cpu_list);
      if (ret) {
        fprintf(stderr, "pthread setaffinity failed %d\n", ret);
        return ret;
      }
    }
    return 0;
  }
  cpu_set_t cpu_list;
} global_cpu_list;

} // namespace
int rt_thread::create_thread(const char *name, int priority) {
  static InitializeStruct initialize;

  pthread_attr_t attr;
  /* Initialize pthread attributes (default values) */
  int ret = pthread_attr_init(&attr);
  if (ret) {
    fprintf(stderr, "init pthread attributes failed %d\n", ret);
    return ret;
  }

  /* Set a specific stack size  */
  ret = pthread_attr_setstacksize(
      &attr, PTHREAD_STACK_DEFAULT); // PTHREAD_STACK_MIN = 16k
  if (ret) {
    fprintf(stderr, "pthread setstacksize failed\n");
    return -1;
  }
  /* Set the cpu affinity */
  global_cpu_list.get_next_cpu(attr);

  /* Set scheduler policy and priority of pthread */
  ret = pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
  if (ret) {
    fprintf(stderr, "pthread setschedpolicy failed %d\n", ret);
    return ret;
  }
  sched_param param;
  param.sched_priority = priority; /* [1-99] */
  ret = pthread_attr_setschedparam(&attr, &param);
  if (ret) {
    fprintf(stderr, "pthread setschedparam failed %d\n", ret);
    return ret;
  }
  /* Use scheduling parameters of attr */
  ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
  if (ret) {
    fprintf(stderr, "pthread setinheritsched failed %d\n", ret);
    return ret;
  }
  /* Create a pthread with specified attributes */
  ret = pthread_create(&id_, &attr, func_ptr, this);
  pthread_attr_destroy(&attr);
  if (ret) {
    fprintf(stderr, "create pthread failed %d\n", ret);
    return ret;
  }
  return 0;
}

void rt_thread::join() { pthread_join(id_, NULL); }

bool rt_thread::joinable() { return id_ != 0; }

void rt_thread::detach() {
  pthread_detach(id_);
  id_ = 0;
}

void *rt_thread::func_ptr(void *self) {
  auto func = std::move(static_cast<rt_thread *>(self)->func_);
  if (func) {
    func();
  }
  return NULL;
}

#endif // _WIN32
