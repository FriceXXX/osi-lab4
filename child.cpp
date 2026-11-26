#include "common.h"
#include <fstream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: child <output_filename>" << std::endl;
        return EXIT_FAILURE;
    }

    PidType child_pid = get_pid();
    const std::string filename = argv[1];

    std::cout << "[Child PID=" << child_pid << "] Starting, output file: "
              << filename << std::endl;

    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) err_exit("shm_open (child)");

    SharedData* shared = static_cast<SharedData*>(
        mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0)
    );
    if (shared == MAP_FAILED) err_exit("mmap (child)");

    sem_t* sem_p2c = sem_open(SEM_P2C, 0);
    if (sem_p2c == SEM_FAILED) err_exit("sem_open p2c (child)");

    sem_t* sem_c2p = sem_open(SEM_C2P, 0);
    if (sem_c2p == SEM_FAILED) err_exit("sem_open c2p (child)");

    std::ofstream out_file(filename);
    if (!out_file) {
        std::cerr << "[Child PID=" << child_pid << "] Cannot open file '"
                  << filename << "'" << std::endl;
        sem_close(sem_p2c);
        sem_close(sem_c2p);
        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        return EXIT_FAILURE;
    }

    std::cout << "[Child PID=" << child_pid << "] Waiting for data from parent..."
              << std::endl;

    while (true) {
        if (sem_wait(sem_p2c) == -1) err_exit("sem_wait p2c");

        if (shared->done) {
            std::cout << "[Child PID=" << child_pid << "] Received done signal."
                      << std::endl;
            break;
        }

        int count = shared->count;
        if (count <= 0 || count > MAX_NUMBERS) {
            std::cerr << "[Child PID=" << child_pid << "] Invalid count: "
                      << count << std::endl;
            if (sem_post(sem_c2p) == -1) err_exit("sem_post c2p");
            continue;
        }

        float sum = 0.0f;
        for (int i = 0; i < count; ++i) {
            sum += shared->numbers[i];
        }

        out_file << "Sum of " << count << " numbers: " << sum << "\n";
        out_file.flush();

        std::cout << "[Child PID=" << child_pid << "] Processed " << count
                  << " numbers, sum = " << sum << std::endl;

        if (sem_post(sem_c2p) == -1) err_exit("sem_post c2p");
    }

    out_file.close();

    std::cout << "[Child PID=" << child_pid << "] Finished and exited." << std::endl;

    sem_close(sem_p2c);
    sem_close(sem_c2p);
    munmap(shared, sizeof(SharedData));
    close(shm_fd);

    return EXIT_SUCCESS;
}