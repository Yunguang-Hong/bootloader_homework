#ifndef __UTILS_H
#define __UTILS_H

#include "binops.h"

#define ARR_SIZE(arr) sizeof(arr)/sizeof((arr)[0])

#define offset_of(type, member) ((size_t) &((type *)0)->member)


#endif /*__UTILS_H*/
