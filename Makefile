# Compiler and flags
CC = gcc
CFLAGS = -Wall -O2 -pthread

# Sources and target
SRC = main.c
TARGET = main

# Default target
all: $(TARGET)

# Build the main binary
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# Run and plot target
run-and-plot: $(TARGET)
	@echo "Running ./main..."
	@timeout 10s ./main 100000 || true
	@echo "Finished or terminated ./main. Now plotting..."
	@python plot_utilization.py

# Clean build files
clean:
	rm -f $(TARGET) *.o buff_util.csv