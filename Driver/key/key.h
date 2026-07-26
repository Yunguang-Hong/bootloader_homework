#ifndef __KEY_H_
#define __KEY_H_

#include "key_desc.h"

struct key_desc;

typedef struct key_desc* key_desc_t;

void key_init(key_desc_t key);
bool key_is_pressed(key_desc_t key);
bool key_is_released(key_desc_t key);


#endif/*__KEY_H_*/
