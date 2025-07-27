#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>


pthread_mutex_t mutex;
pthread_cond_t is_space_left, is_data_left;

// shared buffer between producer and consumer
// is allocated dynamically in the main according to CLI argument
//to be able to test the effect of different buffer sizes
int *buffer;
int buffer_size;
float producer_delay = 10;



/* readIdx is the index in the buffer of the next item to be retrieved */
int readIdx = 0;
/* writeIdx is the index in the buffer of the next item to be inserted */
int writeIdx = 0;
/* Buffer empty condition corresponds to readIdx == writeIdx. Buffer full
   condition corresponds to (writeIdx + 1)%BUFFER_SIZE == readIdx */

// changes when signal handler is called
volatile int keep_running = 1;

void sig_handler(int signum) {
  printf("Received signal %d, initiating graceful shutdown...\n", signum);
  keep_running = 0; // Set the flag to stop threads
}

/* Consumer Code: the passed argument is not used */
static void *consumer(void *arg) {
  int item;

  while (keep_running) {
    /* Enter critical section */
    pthread_mutex_lock(&mutex);

    /* If the buffer is empty, wait for new data */
    while (readIdx == writeIdx) {
      pthread_cond_wait(&is_data_left, &mutex);
    }
    /* At this point data are available
       Get the item from the buffer */
    item = buffer[readIdx];
    readIdx = (readIdx + 1) % buffer_size;
    /* Signal availability of room in the buffer */
    pthread_cond_signal(&is_space_left);
    /* Exit critical section */
    pthread_mutex_unlock(&mutex);
    usleep(100);
  }
  /* Consume the item and take actions (e.g. return)*/
  // ...
  return NULL;
}

/* Producer code. Passed argument is not used */
static void *producer(void *arg) {
  int item = 0;
  while (keep_running) {
    /* Produce a new item and take actions (e.g. return) */
    //  ...
    /* Enter critical section */
    pthread_mutex_lock(&mutex);
    /* Wait for room availability */
    while ((writeIdx + 1) % buffer_size == readIdx) {
      pthread_cond_wait(&is_space_left, &mutex);
    }
    /* At this point room is available
       Put the item in the buffer */
    buffer[writeIdx] = item;
    writeIdx = (writeIdx + 1) % buffer_size;
    /* Signal data avilability */
    pthread_cond_signal(&is_data_left);
    /* Exit critical section */

    int local_delay = producer_delay;
    pthread_mutex_unlock(&mutex);
    usleep(local_delay);
  }

  return NULL;
}

static void *naive_actor(void *arg) {
  FILE *fp = fopen("buff_util.csv", "w"); // "a" to append to the file
  // TODO: aggiungi controllo se file si apre
  fprintf(fp, "percent,delay\n");
  while (keep_running) {
    pthread_mutex_lock(&mutex);
    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    float percent = (float) count / (float) buffer_size;
    if (percent < 0.45) {
      producer_delay *= 0.8;
      producer_delay += 1;
    } else if (percent > 0.55) {
      producer_delay *= 1.2;
    }
    int last_delay = producer_delay;
    pthread_mutex_unlock(&mutex);

    fprintf(fp, "%.2f,%d\n", percent, last_delay);
    usleep(5000);
  }
  //TODO FILE Ops
  fclose(fp);
  return NULL;
}

double get_time_in_useconds() {
  struct timeval t;
  gettimeofday(&t, NULL);
  return t.tv_sec*1e6 + t.tv_usec;
}

static void *pid_actor(void *arg) {
  float k_p=10000, k_i=0, k_d=10000;
  FILE *fp = fopen("buff_util.csv", "w"); // "a" to append to the file
  // TODO: aggiungi controllo se file si apre
  fprintf(fp, "percent,delay\n");
  float prev_error = 0.0;
  float integral = 0.0;
  double last_time = get_time_in_useconds();

  while (keep_running) {
    pthread_mutex_lock(&mutex);
    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    float percent = (float) count / (float) buffer_size;

    float error = 0.50 - percent;

    integral += error;
    float derivative = (error - prev_error);
    float output = k_p * error + k_d * derivative + k_i * integral ;// + k_i * integral + k_d * derivative  ;
    prev_error = error;

    producer_delay = producer_delay - (int)(output);
    producer_delay = producer_delay<0 ? 0 : producer_delay;//clip if below 0
    int last_delay = producer_delay;


    pthread_mutex_unlock(&mutex);
    //printf("%f\n",derivative);
    fprintf(fp, "%.2f,%d\n", percent, last_delay);
    usleep(5000);
  }
  //TODO FILE Ops
  fflush(fp);
  fclose(fp);
  return NULL;
}

int main(int argc, char *args[]) {
  pthread_t thread_prod;
  pthread_t thread_cons;
  pthread_t thread_actor; // to adjust rate

  signal(SIGINT, sig_handler);
  signal(SIGTERM, sig_handler);

  // The buffer length is passed as argument in order to be able
  // to test the effect of different buffer sizes
  if (argc != 2) {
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
  pthread_create(&thread_actor, NULL, pid_actor, NULL);

  pthread_join(thread_prod, NULL);
  pthread_join(thread_cons, NULL);
  pthread_join(thread_actor, NULL);

  free(buffer);
  return 0;
}
