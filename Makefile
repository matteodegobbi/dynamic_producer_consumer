CC = gcc
CFLAGS = -Wall -O2 -pthread
LDFLAGS = -lm

SRC = main.c
TARGET = main
CAUCHY_TARGET = cauchy_main

# Default to MODE=1 if not specified
# MODE = 1 is the PID controller
# MODE = 0 is the naive controller
MODE ?= 1

all: $(TARGET) $(CAUCHY_TARGET)


$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

$(CAUCHY_TARGET): $(SRC)
	$(CC) $(CFLAGS) -DCAUCHY -o $(CAUCHY_TARGET) $(SRC) $(LDFLAGS)

run-and-plot: $(TARGET)
	@echo "Running ./main..."
	@timeout 20s ./main 1000000 $(MODE) || true
	@echo "Finished or terminated ./main. Now plotting..."
	@python plot_utilization.py

cauchy-run-and-plot: $(CAUCHY_TARGET)
	@echo "Running ./main..."
	@timeout 20s ./cauchy_main 100000 $(MODE) || true
	@echo "Finished or terminated ./cauchy_main. Now plotting..."
	@python plot_utilization.py

clean:
	rm -f $(TARGET) *.o buff_util.csv
