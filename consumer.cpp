#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <random>
#include <semaphore>
#include <semaphore.h>
#include <cstring>
#include <csignal>
#include <algorithm>
#include <errno.h>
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
struct CommodityConsumer
{
    std::string name;
    double current_price;
    double previous_price;
    double new_price_history[5];
    double old_price_history[5];
};
void printTable(CommodityConsumer consumer[],int size){
    printf("\e[1;1H\e[2J");
    printf("+-------------------------------------+\n");
    printf("| Currency      |  Price  |  AvgPrice |\n");
    printf("+-------------------------------------+\n");

    for(int i = 0; i < size; i++){
        double newAvg = 0;
        double oldAvg = 0;
        int C1 =5, C2=5;
        for(int j = 0; j < 5; j++){
            newAvg += consumer[i].new_price_history[j];
            oldAvg += consumer[i].old_price_history[j];
            if(consumer[i].new_price_history[j] == 0){
                C1--;
            }
            if(consumer[i].old_price_history[j] == 0){
                C2--;
            }
        }
        if(C1 > 0)
        newAvg /= C1;
        if(C2 > 0)
        oldAvg /= C2;
        printf("| %-14s| ", consumer[i].name.c_str());
        if(consumer[i].current_price > consumer[i].previous_price){
            printf("\033[1;32m%7.2lf↑\033[0m", consumer[i].current_price);
        }
        else if(consumer[i].current_price < consumer[i].previous_price){
            printf("\033[1;31m%7.2lf↓\033[0m", consumer[i].current_price);
        }
        else{
            printf("\033[1;34m%7.2lf \033[0m", consumer[i].current_price);
        }
        printf("|  ");
        if(newAvg > oldAvg){
            printf("\033[1;32m%7.2lf↑\033[0m", newAvg);
        }
        else if(newAvg < oldAvg){
            printf("\033[1;31m%7.2lf↓\033[0m", newAvg);
        }
        else{
            printf("\033[1;34m%7.2lf \033[0m", newAvg);
        }
        printf(" |\n");
    }
    printf("+-------------------------------------+\n");
}
int main(int argc, char* argv[]) {
    signal(SIGINT, control_c);
    signal(SIGTERM, control_c);
    std::string commodities[] = {"GOLD", "SILVER", "CRUDEOIL", 
        "COPPER","NATURALGAS","ALUMINIUM",
        "ZINC","NICKEL", "MENTHAOIL",
        "COTTON", "LEAD"};
    std::sort(std::begin(commodities), std::end(commodities));
    if(argc != 2) {
        fprintf(stderr, "Invalid Number of Parameters\n");
        return 1;
    }
    int buffer_size = atoi(argv[1]);
    if(buffer_size <= 0){
        printf("Invalid Buffer Size");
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
    int size = std::size(commodities);
    CommodityConsumer consumer[size];
    for(int i = 0; i < size; i++) {
        consumer[i].name = commodities[i];
        consumer[i].current_price = 0.0;
        consumer[i].previous_price = 0.0;
        for(int j = 0; j < 5; j++) {
            consumer[i].new_price_history[j] = 0.0;
            consumer[i].old_price_history[j] = 0.0;
        }
    }
    printTable(consumer, size);
    while(true){
        sem_wait(full);
        sem_wait(mutex);
        Commodity commodity = buffer[index[1]];
        index[1] = (index[1] + 1) % buffer_size;
        sem_post(mutex);
        sem_post(empty);
        for(int i = 0; i < size; i++) {
            if(!strcasecmp(consumer[i].name.c_str(), commodity.name)) {
                consumer[i].previous_price = consumer[i].current_price;
                consumer[i].current_price = commodity.price;
                for(int j = 0; j < 4; j++) {
                    consumer[i].new_price_history[j] = consumer[i].new_price_history[j + 1];
                    consumer[i].old_price_history[j] = consumer[i].old_price_history[j + 1];
                }
                consumer[i].new_price_history[4] = commodity.price;
                consumer[i].old_price_history[4] = consumer[i].previous_price;
                break;
            }
        }
        printTable(consumer, size);
        
    }
    return 0;
}