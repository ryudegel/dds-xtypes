#pragma once
#if defined(_WIN32)
# ifdef DDS_XTYPES_BUILD
#  define DDS_XTYPES_API __declspec(dllexport)
# else
#  define DDS_XTYPES_API __declspec(dllimport)
# endif
#else
# define DDS_XTYPES_API __attribute__((visibility("default")))
#endif
