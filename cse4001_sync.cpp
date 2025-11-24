#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <semaphore.h>
#include <iostream>
#include <vector>
#include <time.h>

using namespace std;

class Semaphore
{
    public:
        Semaphore(int initialValue = 0)
        {
            sem_init(&mSemaphore, 0, initialValue);
        }
        ~Semaphore()
        {
            sem_destroy(&mSemaphore);
        }
        void wait()
        {
            if (sem_wait(&mSemaphore) != 0)
            {
                perror("sem_wait");
                exit(EXIT_FAILURE);
            }
        }
        void signal()
        {
            if (sem_post(&mSemaphore) != 0)
            {
                perror("sem_post");
                exit(EXIT_FAILURE);
            }
        }
    private:
        sem_t mSemaphore;
};

void rand_sleep_ms(int min_ms = 50, int max_ms = 200)
{
    int r = min_ms + rand() % (max_ms - min_ms + 1);
    usleep(r * 1000);
}

// -----------------------------
// Problem 1: No-starve Readers-Writers
// -----------------------------
namespace NoStarveRW
{
    const int NREADERS = 5;
    const int NWRITERS = 5;
    const int ITER = 5;

    Semaphore queueSem(1);
    Semaphore wrt(1);
    pthread_mutex_t rcount_mutex = PTHREAD_MUTEX_INITIALIZER;
    int readcount = 0;

    void* reader(void* arg)
    {
        long id = (long)arg;
        for (int i = 0; i < ITER; i++)
        {
            queueSem.wait();
            pthread_mutex_lock(&rcount_mutex);
            readcount++;
            if (readcount == 1) wrt.wait();
            pthread_mutex_unlock(&rcount_mutex);
            queueSem.signal();

            printf("Reader %ld: reading (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(30, 120);

            pthread_mutex_lock(&rcount_mutex);
            readcount--;
            if (readcount == 0) wrt.signal();
            pthread_mutex_unlock(&rcount_mutex);

            rand_sleep_ms(40, 150);
        }
        printf("Reader %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void* writer(void* arg)
    {
        long id = (long)arg;
        for (int i = 0; i < ITER; i++)
        {
            queueSem.wait();
            wrt.wait();
            queueSem.signal();

            printf("Writer %ld: writing (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(60, 160);

            wrt.signal();

            rand_sleep_ms(50, 200);
        }
        printf("Writer %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void run()
    {
        printf("=== No-starve Readers-Writers: %d readers, %d writers ===\n", NREADERS, NWRITERS);
        vector<pthread_t> rthreads(NREADERS), wthreads(NWRITERS);
        srand(time(NULL));

        for (long i = 0; i < NREADERS; i++) pthread_create(&rthreads[i], NULL, reader, (void*)(i + 1));
        for (long i = 0; i < NWRITERS; i++) pthread_create(&wthreads[i], NULL, writer, (void*)(i + 1));

        for (int i = 0; i < NREADERS; i++) pthread_join(rthreads[i], NULL);
        for (int i = 0; i < NWRITERS; i++) pthread_join(wthreads[i], NULL);

        printf("=== No-starve Readers-Writers finished ===\n");
    }
}

// -----------------------------
// Problem 2: Writer-priority Readers-Writers
// -----------------------------
namespace WriterPriorityRW
{
    const int NREADERS = 5;
    const int NWRITERS = 5;
    const int ITER = 5;

    Semaphore readTry(1);
    pthread_mutex_t rmutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_t wmutex = PTHREAD_MUTEX_INITIALIZER;
    Semaphore resource(1);
    int readcount = 0;
    int writecount = 0;

    void* reader(void* arg)
    {
        long id = (long)arg;
        for (int i = 0; i < ITER; i++)
        {
            readTry.wait();
            pthread_mutex_lock(&rmutex);
            readcount++;
            if (readcount == 1) resource.wait();
            pthread_mutex_unlock(&rmutex);
            readTry.signal();

            printf("Reader %ld: reading (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(30, 120);

            pthread_mutex_lock(&rmutex);
            readcount--;
            if (readcount == 0) resource.signal();
            pthread_mutex_unlock(&rmutex);

            rand_sleep_ms(40, 150);
        }
        printf("Reader %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void* writer(void* arg)
    {
        long id = (long)arg;
        for (int i = 0; i < ITER; i++)
        {
            pthread_mutex_lock(&wmutex);
            writecount++;
            if (writecount == 1) readTry.wait();
            pthread_mutex_unlock(&wmutex);

            resource.wait();

            printf("Writer %ld: writing (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(60, 160);

            resource.signal();

            pthread_mutex_lock(&wmutex);
            writecount--;
            if (writecount == 0) readTry.signal();
            pthread_mutex_unlock(&wmutex);

            rand_sleep_ms(50, 200);
        }
        printf("Writer %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void run()
    {
        printf("=== Writer-priority Readers-Writers: %d readers, %d writers ===\n", NREADERS, NWRITERS);
        vector<pthread_t> rthreads(NREADERS), wthreads(NWRITERS);
        srand(time(NULL) + 1234);

        for (long i = 0; i < NREADERS; i++) pthread_create(&rthreads[i], NULL, reader, (void*)(i + 1));
        for (long i = 0; i < NWRITERS; i++) pthread_create(&wthreads[i], NULL, writer, (void*)(i + 1));

        for (int i = 0; i < NREADERS; i++) pthread_join(rthreads[i], NULL);
        for (int i = 0; i < NWRITERS; i++) pthread_join(wthreads[i], NULL);

        printf("=== Writer-priority Readers-Writers finished ===\n");
    }
}

// -----------------------------
// Problem 3: Dining Philosophers solution #1
// -----------------------------
namespace Dining1
{
    const int NPHIL = 5;
    const int ITER = 5;
    vector<Semaphore*> forkSem;
    Semaphore footman(NPHIL - 1);

    void* philosopher(void* arg)
    {
        long id = (long)arg;
        int idx = id - 1;
        int left = idx;
        int right = (idx + 1) % NPHIL;

        for (int i = 0; i < ITER; i++)
        {
            printf("Philosopher %ld: Thinking (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(40, 120);

            footman.wait();

            forkSem[left]->wait();
            printf("Philosopher %ld: picked up LEFT fork %d\n", id, left);
            fflush(stdout);
            forkSem[right]->wait();
            printf("Philosopher %ld: picked up RIGHT fork %d\n", id, right);
            fflush(stdout);

            printf("Philosopher %ld: Eating (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(60, 150);

            forkSem[right]->signal();
            printf("Philosopher %ld: put down RIGHT fork %d\n", id, right);
            fflush(stdout);
            forkSem[left]->signal();
            printf("Philosopher %ld: put down LEFT fork %d\n", id, left);
            fflush(stdout);

            footman.signal();

            rand_sleep_ms(30, 120);
        }
        printf("Philosopher %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void run()
    {
        printf("=== Dining Philosophers #1 (footman N-1) ===\n");
        forkSem.resize(NPHIL);
        for (int i = 0; i < NPHIL; i++) forkSem[i] = new Semaphore(1);

        vector<pthread_t> threads(NPHIL);
        srand(time(NULL) + 2222);
        for (long i = 0; i < NPHIL; i++) pthread_create(&threads[i], NULL, philosopher, (void*)(i + 1));
        for (int i = 0; i < NPHIL; i++) pthread_join(threads[i], NULL);

        for (auto p : forkSem) delete p;
        printf("=== Dining Philosophers #1 finished ===\n");
    }
}

// -----------------------------
// Problem 4: Dining Philosophers solution #2
// -----------------------------
namespace Dining2
{
    const int NPHIL = 5;
    const int ITER = 5;
    vector<Semaphore*> forkSem;

    void* philosopher(void* arg)
    {
        long id = (long)arg;
        int idx = id - 1;
        int left = idx;
        int right = (idx + 1) % NPHIL;
        bool even = ((id % 2) == 0);

        for (int i = 0; i < ITER; i++)
        {
            printf("Philosopher %ld: Thinking (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(40, 120);

            if (even)
            {
                forkSem[left]->wait();
                printf("Philosopher %ld: picked up LEFT fork %d\n", id, left);
                fflush(stdout);
                forkSem[right]->wait();
                printf("Philosopher %ld: picked up RIGHT fork %d\n", id, right);
                fflush(stdout);
            }
            else
            {
                forkSem[right]->wait();
                printf("Philosopher %ld: picked up RIGHT fork %d\n", id, right);
                fflush(stdout);
                forkSem[left]->wait();
                printf("Philosopher %ld: picked up LEFT fork %d\n", id, left);
                fflush(stdout);
            }

            printf("Philosopher %ld: Eating (iter %d)\n", id, i + 1);
            fflush(stdout);
            rand_sleep_ms(60, 150);

            forkSem[left]->signal();
            forkSem[right]->signal();
            printf("Philosopher %ld: put down forks %d and %d\n", id, left, right);
            fflush(stdout);

            rand_sleep_ms(30, 120);
        }
        printf("Philosopher %ld: done\n", id);
        fflush(stdout);
        return NULL;
    }

    void run()
    {
        printf("=== Dining Philosophers #2 (asymmetric pickup) ===\n");
        forkSem.resize(NPHIL);

        for (int i = 0; i < NPHIL; i++) forkSem[i] = new Semaphore(1);
        vector<pthread_t> threads(NPHIL);
        srand(time(NULL) + 3333);

        for (long i = 0; i < NPHIL; i++) pthread_create(&threads[i], NULL, philosopher, (void*)(i + 1));
        for (int i = 0; i < NPHIL; i++) pthread_join(threads[i], NULL);
        for (auto p : forkSem) delete p;

        printf("=== Dining Philosophers #2 finished ===\n");
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        cerr << "Usage: " << argv[0] << " <problem#>\n";
        cerr << "1 = No-starve readers-writers (5 readers, 5 writers)\n";
        cerr << "2 = Writer-priority readers-writers (5 readers, 5 writers)\n";
        cerr << "3 = Dining philosophers solution #1\n";
        cerr << "4 = Dining philosophers solution #2\n";
        return EXIT_FAILURE;
    }

    int prob = atoi(argv[1]);
    switch (prob)
    {
        case 1:
            NoStarveRW::run();
            break;
        case 2:
            WriterPriorityRW::run();
            break;
        case 3:
            Dining1::run();
            break;
        case 4:
            Dining2::run();
            break;
        default:
            cerr << "Invalid problem number. Choose 1..4\n";
            return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

