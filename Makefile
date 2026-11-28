build: producer consumer

producer: 
	g++ -std=c++17 -Wall -Wextra -pthread -o producer producer.cpp -lrt

consumer:
	g++ -std=c++17 -Wall -Wextra -pthread -o consumer consumer.cpp -lrt

run-producers: producer
	./producer GOLD 1800.0 15.0 1000 40 & 
	./producer SILVER 25.0 1.5 1200 40 & 
	./producer CRUDEOIL 75.0 3.0 1500 40 & 
	./producer COPPER 4.0 0.2 1100 40 & 
	./producer NATURALGAS 3.0 0.3 1300 40 & 
	./producer ALUMINIUM 200.0 5.0 1000 40 & 
	./producer COTTON 4.0 0.2 1100 40

run-consumer: consumer
	./consumer 40

run: run-producers run-consumer 
clean:
	rm -f producer consumer /dev/shm/*