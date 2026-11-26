#ifndef COMMON_H
#define COMMON_H

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <iostream>
#include <string>

#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <semaphore.h>
#include <unistd.h>

#define MAX_NUMBERS 1024

#define SHM_NAME   "/lab4_shm"
#define SEM_P2C    "/lab4_sem_p2c"
#define SEM_C2P    "/lab4_sem_c2p"

using PidType = pid_t;

inline PidType get_pid() { return getpid(); }

inline void err_exit(const char* msg) {
    std::cerr << "[PID " << get_pid() << "] Error: " << msg
              << ": " << strerror(errno) << std::endl;
    std::exit(EXIT_FAILURE);
}

struct SharedData {
    float numbers[MAX_NUMBERS];  
    int   count;                 
    int   done;                  
};

#endif