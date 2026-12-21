#pragma once
#include <stdbool.h>

/* A single owner transfers the result from the network task to LVGL.
 * Only display data and public model identifiers cross this boundary. */
typedef struct {
    char id[224], name[128], category[96];
    bool audio;
} pod_model_t;
typedef enum {
    MODELS_WAIT, MODELS_READY, MODELS_SAVED, MODELS_PAIR, MODELS_ERROR, MODELS_DEMO
} pod_result_t;
typedef struct {
    int count;
    bool key;
    pod_model_t items[];
} pod_models_t;

bool pod_models_request(const pod_model_t *choice);
pod_result_t pod_models_poll(pod_models_t **out);
