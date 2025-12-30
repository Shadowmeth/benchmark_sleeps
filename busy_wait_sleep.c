#define _POSIX_C_SOURCE 199309L
#include <time.h>
#include <stdint.h>

// Get current time in nanoseconds - inline for zero call overhead
static inline uint64_t get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

// Pure busy-wait for nanoseconds - inline for minimal overhead
static inline void nsleep(uint64_t nanoseconds) {
    uint64_t start = get_time_ns();
    uint64_t target = start + nanoseconds;
    while (get_time_ns() < target) {
        // Spin - compiler will optimize this tight loop
    }
}

// Alternative: Hybrid approach for longer delays
// Sleep most of duration, busy-wait the remainder
static inline void nsleep_hybrid(uint64_t nanoseconds) {
    const uint64_t BUSY_THRESHOLD = 50000;  // 50 microseconds
    
    if (nanoseconds > BUSY_THRESHOLD) {
        // Sleep for bulk of duration minus threshold
        uint64_t sleep_ns = nanoseconds - BUSY_THRESHOLD;
        struct timespec req = {
            .tv_sec = sleep_ns / 1000000000ULL,
            .tv_nsec = sleep_ns % 1000000000ULL
        };
        nanosleep(&req, NULL);
    }
    
    // Busy-wait for remainder
    uint64_t start = get_time_ns();
    uint64_t target = start + nanoseconds;
    while (get_time_ns() < target) {
        // Spin
    }
}

// Optional: Version with compiler memory barrier to prevent reordering
static inline void nsleep_barrier(uint64_t nanoseconds) {
    uint64_t start = get_time_ns();
    uint64_t target = start + nanoseconds;
    while (get_time_ns() < target) {
        __asm__ volatile("" ::: "memory");  // Prevent aggressive optimization
    }
}

// Example usage
#include <stdio.h>

int main(void) {
    printf("Testing nsleep accuracy...\n");
 
   // Test 10 nanosecond delay
    uint64_t start = get_time_ns();
    nsleep(10);  // 10 nanoseconds
    uint64_t end = get_time_ns();
    
    printf("Target: 10 ns, Actual: %lu ns, Error: %ld ns\n", 
           end - start, (int64_t)(end - start) - 10);
   
    // Test 1 microsecond delay
    start = get_time_ns();
    nsleep(1000);  // 1 microsecond = 1000 nanoseconds
    end = get_time_ns();
    
    printf("Target: 1000 ns, Actual: %lu ns, Error: %ld ns\n", 
           end - start, (int64_t)(end - start) - 1000);
    
    // Test 10 microsecond delay
    start = get_time_ns();
    nsleep(10000);
    end = get_time_ns();
    
    printf("Target: 10000 ns, Actual: %lu ns, Error: %ld ns\n", 
           end - start, (int64_t)(end - start) - 10000);
    
    // Test 100 microsecond delay
    start = get_time_ns();
    nsleep(100000);
    end = get_time_ns();
    
    printf("Target: 100000 ns, Actual: %lu ns, Error: %ld ns\n", 
           end - start, (int64_t)(end - start) - 100000);
    
    return 0;
}
