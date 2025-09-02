#include "plugin_common.h"
#include "sync/consumer_producer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

static plugin_context_t g_context = {0};

void* plugin_consumer_thread(void* arg) {
    plugin_context_t* context = (plugin_context_t*)arg;
    while (!context->finished) {
        char* item = consumer_producer_get(context->queue);
        if (item == NULL) {
            break;
        }
        if (strcmp(item, "<END>") == 0) {
            if (context->next_place_work) {
                const char* err = context->next_place_work("<END>");
                if (err){
                    fprintf(stderr,"Error: %s\n", err);

                }
            }
            consumer_producer_signal_finished(context->queue);
            free(item);
            break;
        }
        const char* result = context->process_function(item);
        if (context->next_place_work && result) {
            const char* err = context->next_place_work(result);
            if (err){
                fprintf(stderr, "Error: %s\n", err);
            }
            free((void*)result);
        } else if (result) {
            free((void*)result);
        }
        free(item);
    }
    return NULL;
}

__attribute__((visibility("default")))
const char* plugin_get_name(void) {
    return g_context.name;
}

const char* common_plugin_init(const char* (*process_function)(const char*),
                              const char* name, int queue_size) {
    if (!process_function || !name || queue_size <= 0) {
        return "Invalid arguments to common_plugin_init";
    }
    memset(&g_context, 0, sizeof(g_context));
    g_context.name = name;
    g_context.process_function = process_function;
    g_context.initialized = 0;
    g_context.finished = 0;
    g_context.next_place_work = NULL;
    g_context.queue = NULL;
    g_context.queue = malloc(sizeof(consumer_producer_t));
    if (!g_context.queue) {
        return "Failed to allocate memory for queue";
    }
    const char* queue_err = consumer_producer_init(g_context.queue, queue_size);
    if (queue_err) {
        free(g_context.queue);
        g_context.queue = NULL;
        return queue_err;
    }
    if (pthread_create(&g_context.consumer_thread, NULL, plugin_consumer_thread, &g_context) != 0) {
        consumer_producer_destroy(g_context.queue);
        free(g_context.queue);
        g_context.queue = NULL;
        return "Failed to create consumer thread";
    }
    
    g_context.initialized = 1;
    return NULL;
}

__attribute__((visibility("default")))
const char* plugin_fini(void) {
    if (!g_context.initialized) {
        return "Plugin not initialized";
    }
    g_context.finished = 1;
    consumer_producer_signal_finished(g_context.queue);
    if (pthread_join(g_context.consumer_thread, NULL) != 0) {
        // fprintf(stderr, "[PLUGIN][FINI] Plugin: %s failed to join consumer thread\n", g_context.name);
        return "Failed to join consumer thread";
    }
    
    if (g_context.queue) {
        consumer_producer_destroy(g_context.queue);
        free(g_context.queue);
        g_context.queue = NULL;
    }
    g_context.initialized = 0;
    return NULL;
}

__attribute__((visibility("default")))
const char* plugin_place_work(const char* str) {
    if (!g_context.initialized) {
        return "Plugin not initialized";
    }
    if (!str) {
        return "Invalid string pointer";
    }
    const char* result = consumer_producer_put(g_context.queue, str);
    return result;
}

__attribute__((visibility("default")))
void plugin_attach(const char* (*next_place_work)(const char*)) {
    g_context.next_place_work = next_place_work;
}

__attribute__((visibility("default")))
const char* plugin_wait_finished(void) {
    if (!g_context.initialized) {
        return "Plugin not initialized";
    }
    int result = consumer_producer_wait_finished(g_context.queue);
    if (result == 0) {
        return NULL;
    } else {
        return "Wait for plugin to finish failed";
    }
}