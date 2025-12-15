#pragma once

#include <string>

namespace os {
    void* thread_create(void (*func)(void*), void* arg);
    void thread_join(void* thread);
    void thread_sleep(int milliseconds);
    
    void* mutex_create();
    void mutex_lock(void* mutex);
    void mutex_unlock(void* mutex);
    void mutex_destroy(void* mutex);
    
    void* shared_mutex_create();
    void shared_mutex_lock_shared(void* mutex);
    void shared_mutex_unlock_shared(void* mutex);
    void shared_mutex_lock(void* mutex);
    void shared_mutex_unlock(void* mutex);
    void shared_mutex_destroy(void* mutex);
    
    long long get_current_time_ms();
}