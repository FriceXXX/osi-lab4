#include "common.h"
#include <sstream>
#include <chrono>

int main(int argc, char* argv[]) {
    PidType parent_pid = get_pid();
    std::cout << "[Parent PID=" << parent_pid << "] Starting..." << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::string filename = (argc > 1) ? argv[1] : "result.txt";

    shm_unlink(SHM_NAME);
    sem_unlink(SEM_P2C);
    sem_unlink(SEM_C2P);

    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR | O_TRUNC, 0666);
    if (shm_fd == -1) err_exit("shm_open");
    if (ftruncate(shm_fd, sizeof(SharedData)) == -1) err_exit("ftruncate");

    SharedData* shared = static_cast<SharedData*>(
        mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0)
    );
    if (shared == MAP_FAILED) err_exit("mmap");
    std::memset(shared, 0, sizeof(SharedData));

    sem_t* sem_p2c = sem_open(SEM_P2C, O_CREAT, 0666, 0);  // parent → child
    if (sem_p2c == SEM_FAILED) err_exit("sem_open p2c");

    sem_t* sem_c2p = sem_open(SEM_C2P, O_CREAT, 0666, 1);  // child → parent
    if (sem_c2p == SEM_FAILED) err_exit("sem_open c2p");

    std::cout << "[Parent PID=" << parent_pid << "] Shared memory and semaphores created." << std::endl;
    std::cout << "[Parent PID=" << parent_pid << "] Output file: " << filename << std::endl;

    pid_t pid = fork();
    if (pid == -1) err_exit("fork");

    if (pid == 0) {
        execl("./child", "child", filename.c_str(), (char*)NULL);
        err_exit("execl");
    }
    
    PidType child_pid = pid;
    std::cout << "[Parent PID=" << parent_pid << "] Child created, PID=" << child_pid << std::endl;

    std::cout << "[Parent PID=" << parent_pid
              << "] Enter numbers (space separated) or 'quit' to exit:" << std::endl;

    std::string line;
    while (std::getline(std::cin, line)) {
        if (sem_wait(sem_c2p) == -1) err_exit("sem_wait c2p");

        if (line == "quit" || line.empty()) {
            shared->done = 1;
            shared->count = 0;
            if (sem_post(sem_p2c) == -1) err_exit("sem_post p2c");
            break;
        }

        std::istringstream iss(line);
        float value;
        int count = 0;
        while (iss >> value && count < MAX_NUMBERS) {
            shared->numbers[count++] = value;
        }

        if (count == 0) {
            std::cout << "[Parent PID=" << parent_pid
                      << "] No valid numbers in line, skipping." << std::endl;
            if (sem_post(sem_c2p) == -1) err_exit("sem_post c2p");
            continue;
        }

        shared->count = count;
        shared->done  = 0;

        std::cout << "[Parent PID=" << parent_pid << "] Sent " << count
                  << " numbers to child." << std::endl;

        if (sem_post(sem_p2c) == -1) err_exit("sem_post p2c");
        }

    int status = 0;
    if (waitpid(child_pid, &status, 0) == -1) err_exit("waitpid");

    std::cout << "[Parent PID=" << parent_pid << "] Child exited with status "
              << WEXITSTATUS(status) << std::endl;

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "[Parent PID=" << parent_pid << "] Total time: "
              << duration.count() << " ms" << std::endl;

    sem_close(sem_p2c);
    sem_close(sem_c2p);
    sem_unlink(SEM_P2C);
    sem_unlink(SEM_C2P);

    munmap(shared, sizeof(SharedData));
    close(shm_fd);
    shm_unlink(SHM_NAME);

    std::cout << "[Parent PID=" << parent_pid << "] Done." << std::endl;
    return 0;
}