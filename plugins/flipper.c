#include "plugin_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Flipper plugin transformation function
 * Reverses the order of characters in the string
 * @param input The input string to reverse
 * @return A new string with characters reversed
 */

const char *plugin_transform(const char *input) {
  if (!input) {
    return NULL;
  }
  int length_of_input = strlen(input);
  if (length_of_input <= 1) {
    return strdup(input);
  }
  
  // Allocate memory for the reversed string
  char* result = malloc(length_of_input + 1);
  if (!result) return NULL;

  // flip the string
  for (int i = 0; i < length_of_input; i++) {
    result[i] = input[length_of_input - 1 - i];
  }
  result[length_of_input] = '\0'; // NUll terminate
  return result;
}

/**
 * Initialize the flipper plugin
 * @param queue_size Maximum number of items that can be queued
 * @return NULL on success, error message on failure
 */
__attribute__((visibility("default"))) const char *plugin_init(int queue_size) {
  return common_plugin_init(plugin_transform, "flipper", queue_size);
}