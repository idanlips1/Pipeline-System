#include "consumer_producer.h"
#include "monitor.h"
#include <stdlib.h>
#include <string.h>

#include <pthread.h>

const char *consumer_producer_init(consumer_producer_t *queue, int capacity) {
  if (!queue || capacity <= 0)
    return "Invalid arguments";

  
  queue->items = (char **)malloc(sizeof(char *) * capacity);
  if (!queue->items)
    return "Failed to allocate queue items array";

  queue->capacity = capacity;
  queue->count = 0;
  queue->head = 0;
  queue->tail = 0;

  // Initialize queue mutex
  if (pthread_mutex_init(&queue->queue_mutex, NULL) != 0) {
    free(queue->items);
    return "Failed to initialize queue_mutex";
  }



  // Initialize monitors
  if (monitor_init(&queue->not_full_monitor) != 0) {
    pthread_mutex_destroy(&queue->queue_mutex);
    free(queue->items);
    return "Failed to initialize not_full_monitor";
  }

  if (monitor_init(&queue->not_empty_monitor) != 0) {
    pthread_mutex_destroy(&queue->queue_mutex);
    monitor_destroy(&queue->not_full_monitor);
    free(queue->items);
    return "Failed to initialize not_empty_monitor";
  }

  if (monitor_init(&queue->finished_monitor) != 0) {
    pthread_mutex_destroy(&queue->queue_mutex);
    monitor_destroy(&queue->not_full_monitor);
    monitor_destroy(&queue->not_empty_monitor);
    free(queue->items);
    return "Failed to initialize finished_monitor";
  }

  // Initialize monitor states correctly
  queue->not_empty_monitor.signaled = 0;  // empty initially
  queue->not_full_monitor.signaled = 1;   // not full initially
  queue->finished = 0;                    // not finished initially

 

  return NULL; // success
}

/**
 * Destroy a consumer-producer queue and free its resources
 * @param queue Pointer to queue structure
 */
 void consumer_producer_destroy(consumer_producer_t* queue) {
    if (!queue) {
        return;
    }
    
    // Free all remaining items
    for (int i = 0; i < queue->count; i++) {
        int index = (queue->head + i) % queue->capacity;
        free(queue->items[index]);
        queue->items[index] = NULL; // set to NULL to avoid dangling pointer
    }
    
    free(queue->items);
    queue->items = NULL; // set to NULL to avoid dangling pointer
    
    // Destroy mutex
    pthread_mutex_destroy(&queue->queue_mutex);
    
    // Destroy monitors
    monitor_destroy(&queue->not_empty_monitor);
    monitor_destroy(&queue->not_full_monitor);
    monitor_destroy(&queue->finished_monitor);
    
   
}

/**
 * Add an item to the queue (producer).
 * Blocks if queue is full.
 * @param queue Pointer to queue structure
 * @param item String to add (queue takes ownership)
 * @return NULL on success, error message on failure
 */
 const char* consumer_producer_put(consumer_producer_t* queue, const char* item) {
    if (!queue || !item) return "Invalid arguments";
    
  
    
    // Lock the queue

    pthread_mutex_lock(&queue->queue_mutex);


    // Wait for space to become available
    while (queue->count == queue->capacity && !queue->finished) {

        pthread_mutex_unlock(&queue->queue_mutex);
        monitor_wait(&queue->not_full_monitor); // wait for space (NO reset after wait!)
        pthread_mutex_lock(&queue->queue_mutex);
    }
    
    // Check if we're finished
    if (queue->finished) {

        pthread_mutex_unlock(&queue->queue_mutex);
        return "Queue is finished";
    }
    
    // Allocate memory for the string and copy it
    char* item_copy = strdup(item);
    if (item_copy == NULL) {

        pthread_mutex_unlock(&queue->queue_mutex);
        return "Failed to allocate memory for item";
    }
    
    // Check if we're going from empty to not-empty
    int was_empty = (queue->count == 0);
    
    // Add item to queue
    queue->items[queue->tail] = item_copy;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->count++;

    // Debug: print enqueue event and state

    
    // Check if we're going from almost-full to full
    int was_almost_full = (queue->count == queue->capacity);

    // Signal/reset monitors WHILE HOLDING MUTEX (prevents race condition)
    if (was_empty) {

        monitor_signal(&queue->not_empty_monitor);
    }
    
    if (was_almost_full) {

        monitor_reset(&queue->not_full_monitor);
    }
    
    // Now release the mutex

    pthread_mutex_unlock(&queue->queue_mutex);
    

    
    return NULL; // Success
 }

 /**
  * Remove an item from the queue (consumer) and returns it.
  * Blocks if queue is empty.
  * @param queue Pointer to queue structure
  * @return String item or NULL if queue is empty
  */
 char* consumer_producer_get(consumer_producer_t* queue) {
    if (!queue) {
        return NULL;
    }
    

    
    // Lock the queue

    pthread_mutex_lock(&queue->queue_mutex);

    
    // Wait for item to become available
    while (queue->count == 0 && !queue->finished) {

        pthread_mutex_unlock(&queue->queue_mutex);
        monitor_wait(&queue->not_empty_monitor); // wait for items (NO reset after wait!)

        pthread_mutex_lock(&queue->queue_mutex);
    }
    
    // Check if we're finished and queue is empty
    if (queue->count == 0 && queue->finished) {

        pthread_mutex_unlock(&queue->queue_mutex);
        return NULL; // Signal shutdown
    }
    
    // Check if we're going from full to not-full
    int was_full = (queue->count == queue->capacity);
    
    // At this point, we know count > 0, so we can safely get an item
    char* item = queue->items[queue->head];
    queue->items[queue->head] = NULL; // Clear the pointer
    queue->head = (queue->head + 1) % queue->capacity;
    queue->count--;
  
    // Check if we're going from one-item to empty
    int now_empty = (queue->count == 0);
    // Check if we went from full to not-full
    int now_not_full = was_full && (queue->count == queue->capacity - 1);
    
    // Signal/reset monitors WHILE HOLDING MUTEX (prevents race condition)
    if (now_not_full) {

        monitor_signal(&queue->not_full_monitor);
    }
    
    if (now_empty) {

        monitor_reset(&queue->not_empty_monitor);
    }
    
    // Now release the mutex

    pthread_mutex_unlock(&queue->queue_mutex);
    
    return item;
 }

 /**
* Signal that processing is finished
* @param queue Pointer to queue structure
*/
void consumer_producer_signal_finished(consumer_producer_t* queue){
  if (!queue) {
    return;
  }

  // Set the finished flag
  pthread_mutex_lock(&queue->queue_mutex);
  
  // Guard against double finish calls
  if (queue->finished) {
    
      pthread_mutex_unlock(&queue->queue_mutex);
      return;
  }
  
  queue->finished = 1;

  pthread_mutex_unlock(&queue->queue_mutex);

  // Wake up ALL waiting threads

  monitor_signal(&queue->not_empty_monitor);   // Wake up consumers waiting for items
  monitor_signal(&queue->not_full_monitor);    // Wake up producers waiting for space
  monitor_signal(&queue->finished_monitor);    // Wake up threads waiting for finished signal
  
}

/**
 * Wait for processing to be finished
 * @param queue Pointer to queue structure
 * @return 0 on success, -1 on error
 */
 int consumer_producer_wait_finished(consumer_producer_t* queue){
  if (!queue) {
    return -1;
  }
  // Wait for processing to be finished
  int result = monitor_wait(&queue->finished_monitor); 
  return result;
 }