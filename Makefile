CC = gcc
CFLAGS = -Wall -O2 -pthread
LDFLAGS = -lm

SRC = main.c
TARGET = main
CAUCHY_TARGET = cauchy_main

all: $(TARGET) $(CAUCHY_TARGET)


$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

$(CAUCHY_TARGET): $(SRC)
	$(CC) $(CFLAGS) -DCAUCHY -o $(CAUCHY_TARGET) $(SRC) $(LDFLAGS)

run-and-plot: $(TARGET)
	@echo "Running ./main..."
	@timeout 20s ./main 100000 || true
	@echo "Finished or terminated ./main. Now plotting..."
	@python plot_utilization.py

cauchy-run-and-plot: $(CAUCHY_TARGET)
	@echo "Running ./main..."
	@timeout 20s ./cauchy_main 100000 || true
	@echo "Finished or terminated ./main. Now plotting..."
	@python plot_utilization.py

clean:
	rm -f $(TARGET) *.o buff_util.csv