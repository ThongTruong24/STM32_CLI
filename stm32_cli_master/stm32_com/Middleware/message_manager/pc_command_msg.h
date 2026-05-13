#ifndef PC_COMMAND_MSG_H
#define PC_COMMAND_MSG_H

#include <stdint.h>
#include "topic_id.h"

#define PC_COMMAND_MAX_ARGS 4
#define PC_COMMAND_ARG_LEN 16

typedef struct {
    topic_id_t topic;
    uint8_t argc;
    char argv[PC_COMMAND_MAX_ARGS][PC_COMMAND_ARG_LEN];
} pc_command_msg_t;

#endif
