#pragma once

// Optional build-system visibility annotation. Standalone C++17 has no UE dependency.
#ifndef SNOOKER_CORE_API
#if defined(SNOOKER_CORE_SHARED) && SNOOKER_CORE_SHARED
#if defined(_WIN32)
#if defined(SNOOKER_CORE_BUILD) && SNOOKER_CORE_BUILD
#define SNOOKER_CORE_API __declspec(dllexport)
#else
#define SNOOKER_CORE_API __declspec(dllimport)
#endif
#else
#define SNOOKER_CORE_API __attribute__((visibility("default")))
#endif
#else
#define SNOOKER_CORE_API
#endif
#endif
