#include "plugin_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Expander plugin transformation function
 * Inserts a single white space between each character in the string
 * @param input The input string to expand
 * @return A new string with spaces inserted between characters
 */

const char* plugin_transform(const char* input) {
    if (!input) {
        return NULL;
    }
    int length_of_input = strlen(input);
    if (length_of_input <= 1){
        return strdup(input);
    }
    // Calculate length of expanded string: original length + (length-1) spaces
    int length_of_expanded_string = length_of_input + length_of_input - 1;
    
   
    char* result = malloc(length_of_expanded_string + 1);
    if (!result){
        return NULL;
    }
    
    // Build the expanded string with spaces between characters
    int j = 0;
    for (int i = 0; i < length_of_expanded_string; i++){
        if (i % 2 == 0){
            result[i] = input[j];
            j++;
        }
        else {
            result[i] = ' ';
        }
    }
    
    result[length_of_expanded_string] = '\0'; // Null terminate
    return result;
}

/**
 * Initialize the expander plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
 __attribute__((visibility("default")))
 const char* plugin_init(int queue_size) {
     return common_plugin_init(plugin_transform, "expander", queue_size);
 }