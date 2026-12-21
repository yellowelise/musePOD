/* One daemon page, requested with limit=1. Never show raw payloads. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef struct {
    bool user;
    int64_t at;
    uint32_t picture;
    char provider[48];
    char text[4096];
} pod_message_t;

#define POD_SAVED_ROWS 28
#ifndef POD_MESSAGES_ONLY
#include "cJSON.h"
typedef enum { PAGE_ERROR, PAGE_END, PAGE_SKIP, PAGE_MESSAGE } pod_page_t;

static bool field_is(const cJSON *item, const char *key, const char *expected)
{
    const char *s = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(item, key));
    return s && !strcmp(s, expected);
}

static pod_page_t parse_page(const char *data, size_t length, int64_t *cursor,
                             bool *more, pod_message_t *message)
{
    pod_page_t outcome = PAGE_ERROR;
    cJSON *root = cJSON_ParseWithLengthOpts(data, length + 1, NULL, true);
    const cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
    const cJSON *rows = cJSON_GetObjectItemCaseSensitive(result, "chat_events");
    if (!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(root, "ok")) || !cJSON_IsArray(rows)) goto done;
    if (!rows->child) {
        *more = false;
        outcome = PAGE_END;
        goto done;
    }
    const cJSON *row = rows->child;
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(row, "seq");
    if (row->next || !cJSON_IsNumber(id) || !(id->valuedouble >= 1 && id->valuedouble <= 9007199254740991.0))
        goto done;
    int64_t seq = (int64_t)id->valuedouble;
    if (seq != id->valuedouble || (*cursor && seq >= *cursor)) goto done;
    *cursor = seq;
    *more = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(result, "has_more"));
    const cJSON *payload = cJSON_GetObjectItemCaseSensitive(row, "payload");
    bool user = field_is(row, "role", "user");
    if (!field_is(row, "visibility", "public") ||
        (!user && !field_is(row, "role", "assistant")) ||
        !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(payload, "is_thread"))) {
        outcome = *more ? PAGE_SKIP : PAGE_END;
        goto done;
    }
    message->user = user;
    const cJSON *at = cJSON_GetObjectItemCaseSensitive(row, "occurred_at_ms");
    message->at = cJSON_IsNumber(at) && at->valuedouble > 0 && at->valuedouble < 8640000000000000.0
        ? (int64_t)at->valuedouble : 0;
    message->picture = 0;
    strcpy(message->provider, "Muse");
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(row, "display_text"));
    if (cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(row, "display_text_ready")))
        text = "Messaggio in elaborazione...";
    else if (!text || !text[strspn(text, " \t\r\n")])
        text = "Messaggio senza testo";
    size_t n = strlen(text);
    if (n >= sizeof(message->text)) {
        n = sizeof(message->text) - 4;
        while (n && ((unsigned char)text[n] & 0xc0) == 0x80) --n;
        memcpy(message->text, text, n);
        memcpy(message->text + n, "...", 4);
    } else {
        memcpy(message->text, text, n + 1);
    }
    outcome = PAGE_MESSAGE;
done:
    cJSON_Delete(root);
    return outcome;
}
#endif
