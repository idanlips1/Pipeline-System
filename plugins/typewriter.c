#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DELAY_MS 100

/**
 * Typewriter plugin transformation function
 * Prints each character with a 100ms delay to simulate typewriter effect
 * @param input The input string to print
 * @return The same string (no transformation, just printing effect)
 */

 const char* plugin_transform(const char* input) {
    if (!input) {
        return NULL;
    }
    // Print prefix in delay
    const char* prefix = "[typewriter] ";
    for (size_t i = 0; i < strlen(prefix); i++) {
        printf("%c", prefix[i]);
        fflush(stdout);
        usleep(DELAY_MS * 1000);
    }
    // Print input in delay
    for (size_t i = 0; i < strlen(input); i++) {
        printf("%c", input[i]);
        fflush(stdout);
        usleep(DELAY_MS * 1000); // 100ms delay
    }
    printf("\n");
    fflush(stdout);
    return strdup(input);
}

/**
 * Initialize the typewriter plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
__attribute__((visibility("default")))
const char* plugin_init(int queue_size) {
    return common_plugin_init(plugin_transform, "typewriter", queue_size);
}