#ifndef _LOGGER_H_
#define _LOGGER_H_

#include <iostream>

// Níveis disponíveis para log de terminal
#define LOG_LEVEL_OFF   0
#define LOG_LEVEL_ERROR 1
#define LOG_LEVEL_WARN  2
#define LOG_LEVEL_INFO  3
#define LOG_LEVEL_DEBUG 4
#define LOG_LEVEL_TRACE 5

// Nível padrão caso não definido previamente em commonDefs.h ou via -DLOG_LEVEL=...
#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_INFO
#endif

#if LOG_LEVEL >= LOG_LEVEL_ERROR
#define LOG_ERROR(msg) do { std::cerr << "[ERROR] " << msg << std::endl; } while (0)
#else
#define LOG_ERROR(msg) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_WARN
#define LOG_WARN(msg) do { std::cout << "[WARN] " << msg << std::endl; } while (0)
#else
#define LOG_WARN(msg) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#define LOG_INFO(msg) do { std::cout << "[INFO] " << msg << std::endl; } while (0)
#else
#define LOG_INFO(msg) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#define LOG_DEBUG(msg) do { std::cout << "[DEBUG] " << msg << std::endl; } while (0)
#else
#define LOG_DEBUG(msg) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_TRACE
#define LOG_TRACE(msg) do { std::cout << "[TRACE] " << msg << std::endl; } while (0)
#else
#define LOG_TRACE(msg) ((void)0)
#endif

#endif
