CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
LDFLAGS = -lrt

N = 40

.PHONY: all build run-producers run-consumer clean

all: build

build: producer consumer

producer: producer.cpp
	$(CXX) $(CXXFLAGS) -o producer producer.cpp $(LDFLAGS)

consumer: consumer.cpp
	$(CXX) $(CXXFLAGS) -o consumer consumer.cpp $(LDFLAGS)

run-producers: producer
	./producer GOLD 1800.0 15.0 1000 $(N) & \
	./producer SILVER 25.0 1.5 1200 $(N) & \
	./producer CRUDEOIL 75.0 3.0 1500 $(N) & \
	./producer COPPER 4.0 0.2 1100 $(N) & \
	./producer NATURALGAS 3.0 0.3 1300 $(N) & \
	./producer ALUMINIUM 200.0 5.0 1000 $(N) & \
	wait

run-consumer: consumer
	./consumer $(N)

clean:
	rm -f producer consumer /dev/shm/*
