
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <random>
#include <semaphore.h>
#include <cstring>
#include <csignal>
#include <cerrno>
void control_c(int num) {
    sem_unlink("/full");
    sem_unlink("/empty");
    sem_unlink("/mutex");
    shm_unlink("/bounded_buffer");
    shm_unlink("/index");
    exit(0);
}
struct Commodity
{
    char name[11];
    double price;
};
void log(std::string message, std::string name) {
    timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    tm local_time;
    localtime_r(&now.tv_sec, &local_time);
    char time_buffer[20];
    strftime(time_buffer, sizeof(time_buffer), "%Y/%m/%d %H:%M:%S", &local_time);
    std::string now_str(time_buffer);
    fprintf(stderr,"%s %s: %s\n", now_str.c_str(), name.c_str(), message.c_str());  
}
int main(int argc, char* argv[]) {
    signal(SIGINT, control_c);
    signal(SIGTERM, control_c);
    if(argc != 6) {
        fprintf(stderr, "Invalid Number of Parameters\n");
        return 1;
    }
    int buffer_size = atoi(argv[5]);
    char name[11];
    strncpy(name, argv[1], 10);
    name[10] = '\0';
    std::string name1 = argv[1];
    double mean = atof(argv[2]);
    double stddev = atof(argv[3]);
    int sleep_time = atoi(argv[4]);
    if(buffer_size <= 0 || mean <= 0 || stddev <= 0 || sleep_time < 0) {
        fprintf(stderr, "Invalid Parameters: buffer_size, mean, stddev must be positive and sleep_time must be non-negative\n");
        return 1;
    }
    std::string commodities[] = {"Gold", "Silver", "CrudeOil", 
        "Copper","NaturalGas","Aluminium",
        "Zinc","Nickel", "MenthaOil",
        "Cotton", "Lead"};
        int flag = 1;
    for(int i = 0; i < std::size(commodities); i++) {
        if(strcasecmp(name1.c_str(), commodities[i].c_str()) == 0) {
            flag = 0;
            break;
        }
    }
    if(flag) {
        fprintf(stderr, "Invalid Commodity Name\n");
        return 1;
    }
    int fd = shm_open("/bounded_buffer", O_CREAT| O_EXCL | O_RDWR, 0666);
     if(fd >= 0) {
        ftruncate(fd, sizeof(Commodity) * buffer_size); 
    }
    else if(errno == EEXIST) {
        fd = shm_open("/bounded_buffer", O_RDWR, 0666);
    }
    else {
        perror("shm_open failed");
        return 1;
    }
    int fd2 = shm_open("/index", O_CREAT |O_EXCL | O_RDWR, 0666);
    if(fd2 >= 0) {
        ftruncate(fd2, sizeof(int) * 2); 
    }
    else if(errno == EEXIST) {
        fd2 = shm_open("/index", O_RDWR, 0666);
    }
    else {
        perror("shm_open index failed");
        return 1;
    }
    Commodity* buffer = (Commodity*)mmap(NULL, sizeof(Commodity) * buffer_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    int* index = (int*)mmap(NULL, sizeof(int) * 2, PROT_READ | PROT_WRITE, MAP_SHARED, fd2, 0);
    close(fd);
    close(fd2);
    if (buffer == MAP_FAILED) {
        perror("mapping failed");
        return 1;
    }
    if (index == MAP_FAILED) {
        perror("mapping index failed");
        return 1;
    }
    sem_t* full = sem_open("/full", O_CREAT , 0666, 0);
    sem_t* empty = sem_open("/empty", O_CREAT , 0666, buffer_size);
    sem_t* mutex = sem_open("/mutex", O_CREAT , 0666, 1);
    if (full == SEM_FAILED) {
        perror("sem_open full");
        return 1;
    }
    if (empty == SEM_FAILED) {
        perror("sem_open empty");
        return 1;
    }
    if (mutex == SEM_FAILED) {
        perror("sem_open mutex");
        return 1;
    }
        std::random_device rd;
        std::default_random_engine generator(rd());
        std::normal_distribution<double> distribution(mean, stddev);
    while(true){
        double price = distribution(generator);
        char price_buffer[32];
        snprintf(price_buffer, sizeof(price_buffer), "%.2lf", price);
        log("generating a new value " + std::string(price_buffer), name);
        Commodity commodity;
        commodity.price = price;
        strcpy(commodity.name, name);
        sem_wait(empty);
        log("trying to get mutex on shared buffer", name);
        sem_wait(mutex);
        log("placing " + std::string(price_buffer) + " on shared buffer", name);
        buffer[index[0]] = commodity;
        index[0] = (index[0] + 1) % buffer_size;
        sem_post(mutex);
        sem_post(full);
        log("sleeping for " + std::to_string(sleep_time) + " ms", name);
        usleep(sleep_time*1000);
    }
    return 0;
}