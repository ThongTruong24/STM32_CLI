#ifndef PARAM_UPDATE_MSG_H
#define PARAM_UPDATE_MSG_H

#include <stdint.h>

#define PARAM_NAME_LEN 16

typedef struct {
    char name[PARAM_NAME_LEN];
    int32_t value;
} param_update_msg_t;

#endif
