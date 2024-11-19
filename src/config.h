#ifndef CONFIG_H
#define CONFIG_H

#if defined _WIN32
#define USE_STD_THREAD
#elif defined NO_EVL_THREAD
#define USE_PTHREAD
#else
#define USE_STD_THREAD
#endif

#endif /* CONFIG_H */
