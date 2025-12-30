#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>

#define NUM_ITERATIONS 10000

// Get current time in nanoseconds
static inline uint64_t get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

// Busy-wait (spin) for specified nanoseconds
void busy_wait_ns(uint64_t target_ns) {
    uint64_t start = get_time_ns();
    while ((get_time_ns() - start) < target_ns) {
        // Spin - just keep checking time
    }
}

void test_nanosleep(long target_ns) {
    uint64_t total_error = 0;
    uint64_t max_error = 0;
    uint64_t min_error = UINT64_MAX;
    
    printf("\nTesting nanosleep(%ld ns)...\n", target_ns);
    
    for (int i = 0; i < NUM_ITERATIONS; i++) {
        struct timespec req = {
            .tv_sec = target_ns / 1000000000,
            .tv_nsec = target_ns % 1000000000
        };
        
        uint64_t start = get_time_ns();
        nanosleep(&req, NULL);
        uint64_t end = get_time_ns();
        
        uint64_t actual = end - start;
        int64_t error = (int64_t)actual - (int64_t)target_ns;
        uint64_t abs_error = llabs(error);
        
        total_error += abs_error;
        if (abs_error > max_error) max_error = abs_error;
        if (abs_error < min_error) min_error = abs_error;
    }
    
    printf("  Target:        %ld ns\n", target_ns);
    printf("  Average error: %lu ns (%.2f%%)\n", 
           total_error / NUM_ITERATIONS,
           (double)(total_error / NUM_ITERATIONS) * 100.0 / target_ns);
    printf("  Min error:     %lu ns\n", min_error);
    printf("  Max error:     %lu ns\n", max_error);
}

void test_busy_wait(uint64_t target_ns) {
    uint64_t total_error = 0;
    uint64_t max_error = 0;
    uint64_t min_error = UINT64_MAX;
    
    printf("\nTesting busy_wait(%lu ns)...\n", target_ns);
    
    for (int i = 0; i < NUM_ITERATIONS; i++) {
        uint64_t start = get_time_ns();
        busy_wait_ns(target_ns);
        uint64_t end = get_time_ns();
        
        uint64_t actual = end - start;
        int64_t error = (int64_t)actual - (int64_t)target_ns;
        uint64_t abs_error = llabs(error);
        
        total_error += abs_error;
        if (abs_error > max_error) max_error = abs_error;
        if (abs_error < min_error) min_error = abs_error;
    }
    
    printf("  Target:        %lu ns\n", target_ns);
    printf("  Average error: %lu ns (%.2f%%)\n", 
           total_error / NUM_ITERATIONS,
           (double)(total_error / NUM_ITERATIONS) * 100.0 / target_ns);
    printf("  Min error:     %lu ns\n", min_error);
    printf("  Max error:     %lu ns\n", max_error);
}

// Hybrid approach: sleep for most of duration, busy-wait for remainder
void test_hybrid_wait(uint64_t target_ns) {
    uint64_t total_error = 0;
    uint64_t max_error = 0;
    uint64_t min_error = UINT64_MAX;
    
    // Use 50us busy-wait threshold
    const uint64_t BUSY_WAIT_THRESHOLD = 50000;
    
    printf("\nTesting hybrid_wait(%lu ns) [threshold=%lu ns]...\n", 
           target_ns, BUSY_WAIT_THRESHOLD);
    
    for (int i = 0; i < NUM_ITERATIONS; i++) {
        uint64_t start = get_time_ns();
        
        if (target_ns > BUSY_WAIT_THRESHOLD) {
            // Sleep for bulk of duration
            uint64_t sleep_ns = target_ns - BUSY_WAIT_THRESHOLD;
            struct timespec req = {
                .tv_sec = sleep_ns / 1000000000,
                .tv_nsec = sleep_ns % 1000000000
            };
            nanosleep(&req, NULL);
        }
        
        // Busy-wait for remainder
        while ((get_time_ns() - start) < target_ns) {
            // Spin
        }
        
        uint64_t end = get_time_ns();
        uint64_t actual = end - start;
        int64_t error = (int64_t)actual - (int64_t)target_ns;
        uint64_t abs_error = llabs(error);
        
        total_error += abs_error;
        if (abs_error > max_error) max_error = abs_error;
        if (abs_error < min_error) min_error = abs_error;
    }
    
    printf("  Target:        %lu ns\n", target_ns);
    printf("  Average error: %lu ns (%.2f%%)\n", 
           total_error / NUM_ITERATIONS,
           (double)(total_error / NUM_ITERATIONS) * 100.0 / target_ns);
    printf("  Min error:     %lu ns\n", min_error);
    printf("  Max error:     %lu ns\n", max_error);
}

int main(void) {
    printf("Sleep Function Accuracy Test\n");
    printf("Iterations per test: %d\n", NUM_ITERATIONS);
    printf("========================================\n");
    
    // Test nanosleep
    printf("\n=== NANOSLEEP ===\n");
    test_nanosleep(1000);          // 1 microsecond
    test_nanosleep(10000);         // 10 microseconds
    test_nanosleep(100000);        // 100 microseconds
    test_nanosleep(1000000);       // 1 millisecond
    
    // Test busy-wait
    printf("\n=== BUSY-WAIT ===\n");
    test_busy_wait(1000);          // 1 microsecond
    test_busy_wait(10000);         // 10 microseconds
    test_busy_wait(100000);        // 100 microseconds
    test_busy_wait(1000000);       // 1 millisecond
    
    // Test hybrid approach
    printf("\n=== HYBRID (sleep + busy-wait) ===\n");
    test_hybrid_wait(100000);      // 100 microseconds
    test_hybrid_wait(1000000);     // 1 millisecond
    test_hybrid_wait(10000000);    // 10 milliseconds
    
    return 0;
}
