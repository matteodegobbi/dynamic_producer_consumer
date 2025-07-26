#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>


pthread_mutex_t mutex;
pthread_cond_t is_space_left, is_data_left;

// shared buffer between producer and consumer
// is allocated dynamically in the main according to CLI argument
//to be able to test the effect of different buffer sizes
int* buffer;
int buffer_size;
float producer_delay = 10;


/* readIdx is the index in the buffer of the next item to be retrieved */
int readIdx = 0;
/* writeIdx is the index in the buffer of the next item to be inserted */
int writeIdx = 0;
/* Buffer empty condition corresponds to readIdx == writeIdx. Buffer full
   condition corresponds to (writeIdx + 1)%BUFFER_SIZE == readIdx */

/* Consumer Code: the passed argument is not used */
static void *consumer(void *arg)
{
  int item;

  while(1)
  {
/* Enter critical section */
    pthread_mutex_lock(&mutex);

/* If the buffer is empty, wait for new data */
    while(readIdx == writeIdx)
    {
      pthread_cond_wait(&is_data_left, &mutex);
    }
/* At this point data are available
   Get the item from the buffer */
    item = buffer[readIdx];
    readIdx = (readIdx + 1)%buffer_size;
/* Signal availability of room in the buffer */
    pthread_cond_signal(&is_space_left);
/* Exit critical section */

    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    pthread_mutex_unlock(&mutex);
    usleep(100);
    }
 /* Consume the item and take actions (e.g. return)*/
   // ...
  return NULL;
}
/* Producer code. Passed argument is not used */
static void *producer(void *arg)
{
  int item = 0;
  while(1)
  {
/* Produce a new item and take actions (e.g. return) */
    //  ...
/* Enter critical section */
    pthread_mutex_lock(&mutex);
/* Wait for room availability */
    while((writeIdx + 1)%buffer_size == readIdx)
    {
      pthread_cond_wait(&is_space_left, &mutex);
    }
/* At this point room is available
   Put the item in the buffer */
    buffer[writeIdx] = item;
    writeIdx = (writeIdx + 1)%buffer_size;
/* Signal data avilability */
    pthread_cond_signal(&is_data_left);
/* Exit critical section */

    int local_delay = producer_delay;
    pthread_mutex_unlock(&mutex);
    usleep(local_delay);
  }

  return NULL;
}

static void *actor(void *arg) {
  FILE *fp = fopen("buff_util.csv", "w"); // "a" to append to the file
  // TODO: aggiungi controllo se file si apre
  fprintf(fp, "percent,delay\n");
  while (1) {
    pthread_mutex_lock(&mutex);
    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    float percent = (float)count / (float)buffer_size;
    if (percent < 0.45) {
      producer_delay *= 0.8;
      producer_delay += 1;
    } else if (percent > 0.55) {
      producer_delay *= 1.2;
    }
    int last_delay = producer_delay;
    pthread_mutex_unlock(&mutex);

    fprintf(fp, "%.2f,%.8f\n", percent,last_delay);
    usleep(5000);
  }
  fclose(fp);
  return NULL;
}

int main(int argc, char *args[])
{
  pthread_t thread_prod;
  pthread_t thread_cons;
  pthread_t thread_actor; // to adjust rate

  // The buffer length is passed as argument in order to be able
  // to test the effect of different buffer sizes
  if(argc != 2)
  {
    printf("Usage: prod_cons <buffer_size>\n");
    exit(1);
  }
  sscanf(args[1], "%d", &buffer_size);

  buffer = calloc(buffer_size, sizeof(buffer[0]));


  pthread_mutex_init(&mutex, NULL);
  pthread_cond_init(&is_data_left, NULL);
  pthread_cond_init(&is_space_left, NULL);

  pthread_create(&thread_prod, NULL, producer, NULL);
  pthread_create(&thread_cons, NULL, consumer, NULL);
  pthread_create(&thread_actor, NULL, actor, NULL);

  pthread_join(thread_prod, NULL);
  pthread_join(thread_cons, NULL);

  free(buffer);
  return 0;
}
