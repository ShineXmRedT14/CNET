#ifndef CNET_ENDIAN_H
#define CNET_ENDIAN_H

#include <cnet_platform.h>

#ifndef __LITTLE_ENDIAN
    #define __LITTLE_ENDIAN 1234
#endif

#ifndef __BIG_ENDIAN
    #define __BIG_ENDIAN 4321
#endif

#if defined(CNET_PLATFORM_WINDOWS)
    #ifndef __BYTE_ORDER
        #define __BYTE_ORDER __LITTLE_ENDIAN
    #endif
/*
#elif defined(CNET_PLATFORM_ESP32)
    #ifndef __BYTE_ORDER
        #define __BYTE_ORDER __BIG_ENDIAN // For BIG_ENDIAN Bye order
    #endif

    #pragma message("cnet_endian.h: ESP32 Byte order set from little to big.")
*/

#elif defined(CNET_PLATFORM_ESP32) && \
      defined(__BYTE_ORDER__) && \
      defined(__ORDER_LITTLE_ENDIAN__) && \
      defined(__ORDER_BIG_ENDIAN__)
    
    #ifndef __BYTE_ORDER
        #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            #define __BYTE_ORDER __LITTLE_ENDIAN
        #elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
            #define __BYTE_ORDER __BIG_ENDIAN
        #endif
    #endif

#elif defined(CNET_PLATFORM_ESP32)
    #warning "cnet_endian.h: your platform is ESP32, but architecture is undefined for program, so automatically __LITTLE_ENDIAN Byte-order. If is not needed Byte-order, set it by yourself in the cnet_endian.h file, just remove comments (/**/)."

    #ifndef __BYTE_ORDER
        #define __BYTE_ORDER __LITTLE_ENDIAN
    #endif

#elif !defined(CNET_PLATFORM_LINUX)
#error "cnet_endian.h: platform error."
#endif

#endif