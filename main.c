#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

// rate at which the actor updates the producer's rate
// set too low --> interferes with producer's lock
// set too high --> control is too slow and buffer is empty or full
#define ACTOR_DELAY 1000 
#define CONSUMER_DELAY 100

#define CONSUMER_CAUCHY_MEDIAN 100
#define CONSUMER_CAUCHY_SCALE 100

pthread_mutex_t mutex;
pthread_cond_t is_space_left, is_data_left;

// shared buffer between producer and consumer
// is allocated dynamically in the main according to CLI argument
// to be able to test the effect of different buffer sizes
int *buffer;
int buffer_size; // read from argv

float producer_delay = 1;

// next item to read
int readIdx = 0;

// next item to insert
int writeIdx = 0;

/* Buffer empty condition corresponds to readIdx == writeIdx. Buffer full
   condition corresponds to (writeIdx + 1)%BUFFER_SIZE == readIdx */

// changes when signal handler is called in order to correctly terminate process
// flushing file buffer volatile is needed to avoid compiler optimizing this
// away
volatile int keep_running = 1;

void sig_handler(int signum) {
  printf("Signal %d recieved, flushing file buffer and shutting down\n",
         signum);
  keep_running = 0; // Set the flag to stop threads

  // Wake up any threads waiting on the conditions in order for them to exit
  pthread_mutex_lock(&mutex);
  pthread_cond_broadcast(&is_data_left);
  pthread_cond_broadcast(&is_space_left);
  pthread_mutex_unlock(&mutex);
}

double generate_cauchy_random(double location, double scale) {
  double u;
  do {
    u = (double)rand() / RAND_MAX;
  } while (u == 0.0 || u == 1.0); // Avoid issues with tan(pi/2) or tan(-pi/2)

  return location + scale * tan(M_PI * (u - 0.5));
}

static void *consumer(void *arg) {
  int item;
  while (keep_running) {

    pthread_mutex_lock(&mutex);

    // empty buffer --> wait for data
    while (readIdx == writeIdx && keep_running) {
      pthread_cond_wait(&is_data_left, &mutex);
    }

    if (!keep_running) {
      pthread_mutex_unlock(&mutex);
      break;
    }

    item = buffer[readIdx];
    readIdx = (readIdx + 1) % buffer_size;

    // wake up prod
    pthread_cond_signal(&is_space_left);
    pthread_mutex_unlock(&mutex);
#ifdef CAUCHY
    double cauchy_rv =
        generate_cauchy_random(CONSUMER_CAUCHY_MEDIAN, CONSUMER_CAUCHY_SCALE);
    cauchy_rv =
        cauchy_rv > 1e6 ? 1e6 : cauchy_rv; // CLIP DELAY TO BE AT MOST 10s
    int wait_time =
        (int)(cauchy_rv > 0 ? cauchy_rv : 0); // CLIP DELAY TO BE AT LEAST 0
                                              // printf("Cauchy def\n");
#else
    int wait_time = CONSUMER_DELAY; // fixed wait_time
#endif

    usleep(wait_time);
  }
  return NULL;
}

static void *producer(void *arg) {
  int item = 0;
  while (keep_running) {
    pthread_mutex_lock(&mutex);

    // wait if no room available
    while (((writeIdx + 1) % buffer_size == readIdx) && keep_running) {
      pthread_cond_wait(&is_space_left, &mutex);
    }
    if (!keep_running) {
      pthread_mutex_unlock(&mutex);
      break;
    }

    buffer[writeIdx] = item;
    writeIdx = (writeIdx + 1) % buffer_size;
    // wake up cons
    pthread_cond_signal(&is_data_left);

    // copy into local var to be able to access delay outside of the critical
    // section
    int local_delay = producer_delay;
    pthread_mutex_unlock(&mutex);
    usleep(local_delay); // dynamic delay of the producer, it's set by the actor
  }
  return NULL;
}

// implements simple control of buffer utilization
// it's based on simple thresholds, this control is
// similar to a bang-bang control in control theory
// but instead of two outputs it changes the rate by a fixed percentage
static void *naive_actor(void *arg) {
  FILE *fp = fopen("buff_util.csv", "w");
  if (fp == NULL) {
    perror("Error opening output file");
    exit(1);
  }
  fprintf(fp, "percent,delay\n");
  while (keep_running) {
    pthread_mutex_lock(&mutex);
    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    float percent = (float)count / (float)buffer_size;
    if (percent < 0.45) {
      producer_delay *= 0.8;
      producer_delay += 1; // to avoid having delay==0
    } else if (percent > 0.55) {
      producer_delay *= 1.2;
    }
    producer_delay =
        producer_delay > 1e6 ? 1e6 : producer_delay; // clip if above 1s
    int last_delay = (int)producer_delay;
    pthread_mutex_unlock(&mutex);

    fprintf(fp, "%.2f,%d\n", percent, last_delay);
    // Delay at which the control is carried out, if we set to run too often
    // it will disrupt the producer as it will often contend for the shared lock
    usleep(ACTOR_DELAY);
  }
  fflush(fp);
  fclose(fp);
  return NULL;
}

double get_time_in_useconds() {
  struct timeval t;
  gettimeofday(&t, NULL);
  return t.tv_sec * 1e6 + t.tv_usec;
}

// PID version of the controller, actually the integral part is not needed
// since the system does not show systematic error, the derivative is necessary
// to dampen oscillations, the constants are read from a file
static void *pid_actor(void *arg) {
  // float k_p=10000, k_i=0, k_d=10000;
  float k_p, k_i, k_d;
  FILE *file_pid_constants;
  file_pid_constants = fopen("pid_constants.txt", "r");
  if (file_pid_constants == NULL) {
    perror("Error opening pid_constants.txt");
    exit(1);
  }
  if (fscanf(file_pid_constants, "%f,%f,%f", &k_p, &k_i, &k_d) == 3) {
    printf("Successfully read PID constants:\n");
    printf("k_p = %f\n", k_p);
    printf("k_i = %f\n", k_i);
    printf("k_d = %f\n", k_d);
  } else {
    printf("Error reading PID constants from pid_constants.txt. Proper format "
           "is 'float,float,float'\n");
    exit(1);
  }
  fclose(file_pid_constants);
  FILE *fp = fopen("buff_util.csv", "w"); // "a" to append to the file

  if (fp == NULL) {
    perror("Error opening output file");
    exit(1);
  }
  fprintf(fp, "percent,delay\n");
  float prev_error = 0.0;
  float integral = 0.0;

  while (keep_running) {
    pthread_mutex_lock(&mutex);
    int count = (writeIdx - readIdx + buffer_size) % buffer_size;
    float percent = (float)count / (float)buffer_size;

    float error = 0.50 - percent;

    integral += error;
    float derivative = (error - prev_error);
    float output = k_p * error + k_d * derivative + k_i * integral;
    prev_error = error;

    producer_delay = producer_delay - (int)(output);
    producer_delay = producer_delay < 0 ? 0 : producer_delay; // clip if below 0

    int last_delay = producer_delay;
    pthread_mutex_unlock(&mutex);

    // write buffer utilization and producer delay rate
    fprintf(fp, "%.2f,%d\n", percent, last_delay);
    usleep(ACTOR_DELAY);
  }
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
  if (argc != 3) {
    printf("Usage: prod_cons <buffer_size> <mode>\n mode is either 0 for PID "
           "or 1 for naive\n");
    exit(1);
  }
  int mode;
  sscanf(args[1], "%d", &buffer_size);
  sscanf(args[2], "%d", &mode);

  buffer = calloc(buffer_size, sizeof(buffer[0]));

  pthread_mutex_init(&mutex, NULL);
  pthread_cond_init(&is_data_left, NULL);
  pthread_cond_init(&is_space_left, NULL);

  pthread_create(&thread_prod, NULL, producer, NULL);
  pthread_create(&thread_cons, NULL, consumer, NULL);
  pthread_create(&thread_actor, NULL, mode ? pid_actor : naive_actor, NULL);

  pthread_join(thread_actor, NULL);
  printf("joined actor\n");

  pthread_join(thread_prod, NULL);
  printf("joined prod\n");

  pthread_join(thread_cons, NULL);
  printf("joined cons\n");

  free(buffer);
  return 0;
}
