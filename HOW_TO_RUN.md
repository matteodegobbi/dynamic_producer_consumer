# How to run the experiments 

You need to have installed `gcc` and `make` in a POSIX compatible machine with pthreads (I tested the code on Ubuntu 24.04 LTS on a x86 machine and MacOS Sequoia 15.5 on a ARM machine)

For the plotting you need to have installed `python` with the libraries `pandas` and `matplotlib`.

To run the experiment you can set the PID constants in the text config file `pid_constants.txt` and run
```bash
# to run with fixed delay
make run-and-plot MODE=1 
# to run with Cauchy delay
make cauchy-run-and-plot MODE=1
```
The `MODE` argument when set to 1 (default value) runs with the PID controller and when set to 0 runs with the naive controller.

To set the durations of the experiment or the buffer size you can change the Makefile.


