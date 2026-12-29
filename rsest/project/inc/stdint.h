/* stdint.h -- freestanding replacement for the rebuild.  The original used the Keil C library header,
   whose typedefs sit on lines 58, 59 and 71; the same lines are kept here so that the debug information matches. */
#ifndef _REBUILD_STDINT_H_
#define _REBUILD_STDINT_H_





















































typedef int int32_t;
typedef long long int64_t;
#define INT32_MAX 0x7fffffff
#define INT32_MIN (-2147483647-1)
typedef unsigned short uint16_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;






typedef signed char int_least8_t;
typedef unsigned char uint_least8_t;
typedef unsigned char uint8_t;
typedef signed char int8_t;
#endif
