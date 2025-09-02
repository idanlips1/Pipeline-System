#include "plugin_common.h"
#include <stdio.h>
#include <string.h>


/**
 * Logger plugin transformation function
 * Simply logs the input string and returns it unchanged
 * @param input The input string to log
 * @return The same string (no transformation)
 */
const char* plugin_transform(const char* input) {
    if (!input) {
        return NULL;
    }
    // Log the string to stdout
    printf("[logger] %s\n", input);
    fflush(stdout); // make sure the log is printed immediately
    return strdup(input);
}

/**
 * Initialize the logger plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
__attribute__((visibility("default")))
const char* plugin_init(int queue_size) {
    return common_plugin_init(plugin_transform, "logger", queue_size);
} 