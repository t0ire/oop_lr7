#include "os.h"

#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

namespace os {

struct ThreadData {
    void (*func)(void*);
    void* arg;
};

static void* thread_wrapper(void* param) {
    ThreadData* data = static_cast<ThreadData*>(param);
    if (data && data->func) {
        data->func(data->arg);
    }
    delete data;
    return nullptr;
}

void* thread_create(void (*func)(void*), void* arg) {
    pthread_t* thread = new pthread_t;
    
    ThreadData* data = new ThreadData{func, arg};
    
    if (pthread_create(thread, nullptr, thread_wrapper, data) != 0) {
        delete thread;
        delete data;
        return nullptr;
    }
    
    return thread;
}

void thread_join(void* thread) {
    if (thread) {
        pthread_t* pt = static_cast<pthread_t*>(thread);
        pthread_join(*pt, nullptr);
        delete pt;
    }
}

void thread_sleep(int milliseconds) {
    usleep(milliseconds * 1000);
}

void* mutex_create() {
    pthread_mutex_t* mutex = new pthread_mutex_t;
    pthread_mutex_init(mutex, nullptr);
    return mutex;
}

void mutex_lock(void* mutex) {
    if (mutex) {
        pthread_mutex_lock(static_cast<pthread_mutex_t*>(mutex));
    }
}

void mutex_unlock(void* mutex) {
    if (mutex) {
        pthread_mutex_unlock(static_cast<pthread_mutex_t*>(mutex));
    }
}

void mutex_destroy(void* mutex) {
    if (mutex) {
        pthread_mutex_t* pt = static_cast<pthread_mutex_t*>(mutex);
        pthread_mutex_destroy(pt);
        delete pt;
    }
}

void* shared_mutex_create() {
    pthread_rwlock_t* rwlock = new pthread_rwlock_t;
    pthread_rwlock_init(rwlock, nullptr);
    return rwlock;
}

void shared_mutex_lock_shared(void* mutex) {
    if (mutex) {
        pthread_rwlock_rdlock(static_cast<pthread_rwlock_t*>(mutex));
    }
}

void shared_mutex_unlock_shared(void* mutex) {
    if (mutex) {
        pthread_rwlock_unlock(static_cast<pthread_rwlock_t*>(mutex));
    }
}

void shared_mutex_lock(void* mutex) {
    if (mutex) {
        pthread_rwlock_wrlock(static_cast<pthread_rwlock_t*>(mutex));
    }
}

void shared_mutex_unlock(void* mutex) {
    if (mutex) {
        pthread_rwlock_unlock(static_cast<pthread_rwlock_t*>(mutex));
    }
}

void shared_mutex_destroy(void* mutex) {
    if (mutex) {
        pthread_rwlock_t* rwlock = static_cast<pthread_rwlock_t*>(mutex);
        pthread_rwlock_destroy(rwlock);
        delete rwlock;
    }
}

long long get_current_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    return (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

} 