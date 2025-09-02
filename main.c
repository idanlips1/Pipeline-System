#define _GNU_SOURCE
#include <dlfcn.h>
#include <link.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h> // Added for pthread_self()


typedef const char *(*plugin_init_func_t)(int);
typedef const char *(*plugin_fini_func_t)(void);
typedef const char *(*plugin_place_work_func_t)(const char *);
typedef void (*plugin_attach_func_t)(const char *(*)(const char *));
typedef const char *(*plugin_wait_finished_func_t)(void);

#define MAX_LINE_LENGTH 1025

typedef struct {
  plugin_init_func_t init;
  plugin_fini_func_t fini;
  plugin_place_work_func_t place_work;
  plugin_attach_func_t attach;
  plugin_wait_finished_func_t wait_finished;
  char *name;
  void *handle;
  bool initialized;
} plugin_handle_t;

void print_usage() {
  printf("Usage: ./analyzer <queue_size> <plugin1> <plugin2> ... <pluginN>\n");
  printf("Arguments:\n");
  printf("  queue_size     Maximum number of items in each plugin's queue\n");
  printf("  plugin1..N     Names of plugins to load (without .so extension)\n");
  printf("Available plugins:\n");
  printf("  logger         - Logs all strings that pass through\n");
  printf("  typewriter     - Simulates typewriter effect with delays\n");
  printf("  uppercaser     - Converts strings to uppercase\n");
  printf("  rotator        - Move every character to the right\n");
  printf("  flipper        - Reverses the order of characters\n");
  printf("  expander       - Expands each character with spaces\n");
  printf("Example:\n");
  printf("  ./analyzer 20 uppercaser rotator logger\n");
}
// helper function to clean up plugins
void clean_plugins(plugin_handle_t *plugins, int num_plugins) {
  for (int i = 0; i < num_plugins; i++) {
    if (plugins[i].initialized && plugins[i].fini)
      plugins[i].fini(); // only call fini if plugin was initialized
    if (plugins[i].handle)
      dlclose(plugins[i].handle);
    if (plugins[i].name)
      free(plugins[i].name);
  }
  free(plugins);
}

// main function
int main(int argc, char *argv[]) {
  // step 1: check arguments
  if (argc < 3) {
    fprintf(stderr, "Error: Missing arguments.\n");
    print_usage();
    return 1;
  }
  
  // get queue size
  int queue_size = atoi(argv[1]);
  if (queue_size <= 0) {
    fprintf(stderr, "Error: Invalid queue size: %s\n", argv[1]);
    print_usage();
    return 1;
  }

  int num_plugins = argc - 2;
  plugin_handle_t *plugins =
      calloc((size_t)num_plugins, sizeof(plugin_handle_t));
  if (!plugins) {
    fprintf(stderr, "Error: Out of memory\n");
    return 1;
  }
  // step 2: Load Plugin Shared Objects
  // Track plugin usage to support multiple instances
  int *plugin_usage_count = calloc(num_plugins, sizeof(int));
  if (!plugin_usage_count) {
    fprintf(stderr, "Error: Out of memory\n");
    free(plugins);
    return 1;
  }

  // Count how many times each plugin name appears
  for (int i = 0; i < num_plugins; i++) {
    for (int j = 0; j < i; j++) {
      if (strcmp(argv[i + 2], argv[j + 2]) == 0) {
        plugin_usage_count[i]++;
        break;
      }
    }
  }

  for (int i = 0; i < num_plugins; i++) {
    plugins[i].name = strdup(argv[i + 2]);
    if (!plugins[i].name) {
      fprintf(stderr, "Error: Out of memory\n");
      free(plugin_usage_count);
      clean_plugins(plugins, i);
      return 1;
    }

    char filename[256]; // max path length for plugin .so file
    snprintf(filename, sizeof(filename), "output/%s.so", plugins[i].name);

    // load shared object - use dlmopen for duplicate plugins to create isolated
    // instances
    if (plugin_usage_count[i] > 0) {
      plugins[i].handle = dlmopen(LM_ID_NEWLM, filename, RTLD_NOW | RTLD_LOCAL);
    } else {
      plugins[i].handle = dlopen(filename, RTLD_NOW | RTLD_LOCAL);
    }
    if (!plugins[i].handle) {
      fprintf(stderr, "Error: Failed to load plugin %s: %s\n", plugins[i].name,
              dlerror());
      free(plugin_usage_count);
      print_usage();
      clean_plugins(plugins, i);
      return 1;
    }

    plugins[i].init =
        (plugin_init_func_t)dlsym(plugins[i].handle, "plugin_init");
    plugins[i].fini =
        (plugin_fini_func_t)dlsym(plugins[i].handle, "plugin_fini");
    plugins[i].place_work =
        (plugin_place_work_func_t)dlsym(plugins[i].handle, "plugin_place_work");
    plugins[i].attach =
        (plugin_attach_func_t)dlsym(plugins[i].handle, "plugin_attach");
    plugins[i].wait_finished = (plugin_wait_finished_func_t)dlsym(
        plugins[i].handle, "plugin_wait_finished");

    if (!plugins[i].init || !plugins[i].fini || !plugins[i].place_work ||
        !plugins[i].attach || !plugins[i].wait_finished) {
      fprintf(stderr, "Error: Failed to load plugin %s: %s\n", plugins[i].name,
              dlerror());
      print_usage();
      free(plugin_usage_count);
      clean_plugins(plugins, i);
      return 1;
    }
  }
  // step 3: Initialize plugins
  for (int i = 0; i < num_plugins; i++) {
    const char *err = plugins[i].init(queue_size);
    if (err) {
      fprintf(stderr, "Error: Failed to initialize plugin '%s': %s\n",
              plugins[i].name, err);
      free(plugin_usage_count);
      clean_plugins(plugins, i);
      return 2;
    }
    plugins[i].initialized = true;
  }

  // step 4: Attach plugins together
  for (int j = 0; j < num_plugins - 1; j++) {
    plugins[j].attach(plugins[j + 1].place_work);
  }

  // step 5: Read input from stdin (Max 1024 characters)
  char line[MAX_LINE_LENGTH];
  ssize_t line_length;

  while (fgets(line, sizeof(line), stdin) != NULL) {
    // get line length
    line_length = strlen(line);
    
    // remove trailing newline if it exists
    if (line_length > 0 && line[line_length - 1] == '\n'){
        line[line_length - 1] = '\0';
        line_length--;
    }
    // Make a copy for the plugin
    char* line_copy = strdup(line);
    if (!line_copy) {
        fprintf(stderr, "Error: Out of memory\n");
        break;
    }
    
    // place work in first plugin
    const char *err = plugins[0].place_work(line_copy);
    
    // queue made its own copy of the line, so we can free the copy
    free(line_copy);
    if (err) {
      // print error and send end signal if not already sent
      fprintf(stderr, "Error: Failed to place work: %s\n", err);
      break;
    }

    if (strcmp(line, "<END>") == 0) {
      break;
    }
  }

  // step 6: Wait for all plugins to finish
  for (int i = 0; i < num_plugins; i++) {
    const char *err = plugins[i].wait_finished();
    if (err) {
      fprintf(stderr, "Error: Failed to wait for plugin '%s' to finish: %s\n",
              plugins[i].name, err);
      break;
    }
  }

  // step 7: Clean up
  clean_plugins(plugins, num_plugins);
  free(plugin_usage_count);

  // step 8: Print success message
  printf("Pipeline shutdown complete\n");
  return 0;
}
