#include "plugin_common.h"
#include <string.h>


const char* plugin_transform(const char* input) {
    if (!input) {
        return NULL;
    }
    // Allocate memory for the result
    char* result = strdup(input);
    if (!result) {
        return NULL;
    }

    int length_of_result = strlen(result);

    // Convert the string to uppercase
    for (int i = 0; i < length_of_result; i++) {
        if (result[i] >= 'a' && result[i] <= 'z') {
            result[i] = result[i] - 'a' + 'A';
        }
    }
    return result;
}   

/**
 * Initialize the uppercase plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
 __attribute__((visibility("default")))
 const char* plugin_init(int queue_size) {
     return common_plugin_init(plugin_transform, "uppercaser", queue_size);
 } 
