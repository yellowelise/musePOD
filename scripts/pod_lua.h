#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "pod_store.h"

typedef struct {
    char title[32], value[32], note[64], left[24], right[24];
    int progress,action,param;
} pod_lua_view_t;

void pod_lua_open(const listing_t *app,uint16_t *spare);
void pod_lua_close(void);
void pod_lua_press(int event,int x,int y);
bool pod_lua_poll(pod_lua_view_t *view,uint16_t **front);
int pod_lua_usb(const char *command);
void pod_lua_forget(void);
