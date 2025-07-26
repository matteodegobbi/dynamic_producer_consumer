# dynamic_producer_consumer
Implementation of the producer consumer problem with dynamic rate adjustment

Producer-consumer program with dynamic message rate adjustment. 
The consumer consumes messages at a given fixed rate, that is, with a given delay simulating the consumed message usage.
An actor separate from producer and consumer periodically checks the message queue length and if the length is below a given threshold, it will increase the production rate. Otherwise (i.e. the message length is above the given threshold), it will decrease the production rate.

---

The approaches tried to solve this were:
1. Threshold solution
2. PID
3. RL
