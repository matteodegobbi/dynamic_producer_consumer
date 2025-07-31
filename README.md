# dynamic_producer_consumer
Implementation of the producer consumer problem with dynamic rate adjustment

The consumer is a thread that consumes messages at a given fixed rate, that is, with a given delay simulating the consumed message usage.
The producer is a thread that creates messages and writes them to a shared buffer, the rate of the producer is controlled by another thread called the actor.

An actor separate from producer and consumer periodically checks the message queue length and if the length is below a given threshold, it will increase the production rate. Otherwise (i.e. the message length is above the given threshold), it will decrease the production rate.

---

The main idea is to try to keep the buffer always half-full.
Meaning the objective is to have buffer utilization always close to 50%, this leaves room in both ways:
if the consumer is delayed we have still room for inserting new data, and if the producer is delayed we still have data to consume for a while.
This way I maximize the production rate unless the buffer utilization goes over 50%. Any other threshold could be chosen and the program still works.

I tried two approaches, both inspired by control systems, the control is carried out by changing a delay in the producer thread, this will dynamically adjust the rate of the producer to try to keep the buffer utilization at 50%.
1. A simple threshold based control system
2. A PID controller

Both systems share the code for the producer and the consumer.
The actor that carries out the control is different in the two solutions.
In both cases the actor runs at a fixed rate (e.g. every 1ms or 0.5ms etc.) and it checks the current buffer utilization, it then uses this information to adjust the producer's rate.
More information about the two methods will be given below.

It's important to have the actor's rate not too high or too low.
If the delay is too high then the actor does not have time to react to changes in buffer utilization, leading to oscillations between the buffer being too full and too empty.
Inversely if the delay is too small the actor will enter the critical section too often, making the producer and consumer wait often to enter their critical section and degrading the perfomance of the two.

Unfortunately we cannot fix a rate for the actor for every task and every system and this will need to be tuned depending on the system used.

Another important detail is the length of the buffer:
if the buffer is too small and the producer (or consumer) is carrying out some operation, the other thread will empty (or fill) the buffer and we don't have enough room to provide some leeway for the two threads to do their work while the other one is waiting or performing some other operations, hampering the concurrency of the system.
In most of my experiments I tried buffer sizes of 100000 and 1000000. For example with a buffer size of just 1000 or 100 the buffer utilization oscillates between 0% and 100%.
The buffer length also influences at what rate we can run the actor, a bigger buffer allows us to run the actor less often.

---
# Control methods
In this section I explain the two methods I implemented to try to maximize the production rate while keeping the buffer utilization under 50%.

## Naive threshold based method

The first method I implemented is called `naive_actor` in the code and it loops over the following code:
```c++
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
```
this is a very simple implementation that just check whether the percent utilization of the buffer has gone above 55% or below 45% and decreases or increases the producer's rate by 20%.
This approach is similar to bang-bang control in control theory since it only activates when it's between two thresholds and in this case the output is like a binary on/off.

The producer delay is clipped to be 1 second at most, this is not necessary with the normal setup with fixed consumer delay but later I will explain a variation I tried where the consumer's delay is generate by a Cauchy random variable and in this case this naive controller can be unstable and create high delays above 1 second in the producer.
In the PID controller I will explain later, this step is not needed because even when the consumer's delay is from a Cauchy r.v. the system is still stable without clipping.




| ![naive1](example_plots/fixed_delay/naive/percent_utilization.png) |
| ![naive2](example_plots/fixed_delay/naive/prod_delay.png) |
|:--:| 
| *Space* |

## PID controller
As I was trying the naive controller I realized the 















