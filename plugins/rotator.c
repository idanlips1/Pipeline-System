#include "plugin_common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/**
 * Rotator plugin transformation function
 * Moves every character one position to the right, last character wraps to front
 * @param input The input string to rotate
 * @return A new string with characters rotated
 */

 const char* plugin_transform(const char* input) {
    if (!input) {
        return NULL;
    }
    int length_of_input = strlen(input);
    if (length_of_input <= 1) {

        return strdup(input);
    }
    
    char* result = strdup(input);
    if (!result) {
        return NULL;
    }
    // Rotate the string 
    char last_char = input[length_of_input - 1];

    for (int i = length_of_input - 1; i > 0; i--){
        result[i] = input[i-1];
    }
    result[0] = last_char;
    
    return result;
}


/**
 * Initialize the rotator plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
 __attribute__((visibility("default")))
 const char* plugin_init(int queue_size) {
     return common_plugin_init(plugin_transform, "rotator", queue_size);
 }