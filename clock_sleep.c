#define _POSIX_C_SOURCE 199309L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <sched.h>
#include <pthread.h>
#include <unistd.h>
#include <math.h>

// ============================================================================
// Hardware Counter Functions
// ============================================================================

#ifdef __ARM_ARCH
static inline uint64_t get_cycles(void) {
    uint64_t cycles;
    asm volatile("mrs %0, cntvct_el0" : "=r" (cycles));
    return cycles;
}

// Get ARM counter frequency (usually 24MHz or similar)
static inline uint64_t get_counter_frequency(void) {
    uint64_t freq;
    asm volatile("mrs %0, cntfrq_el0" : "=r" (freq));
    return freq;
}

static inline void nsleep_cycles(uint64_t nanoseconds) {
    uint64_t freq = get_counter_frequency();
    // Convert ns to cycles: (ns * freq) / 1,000,000,000
    uint64_t target_cycles = (nanoseconds * freq) / 1000000000ULL;
    
    uint64_t start = get_cycles();
    while ((get_cycles() - start) < target_cycles) {
        // Spin
    }
}
#endif

#ifdef __x86_64__
static inline uint64_t rdtsc(void) {
    uint32_t lo, hi;
    asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

// Calibrate TSC frequency by comparing to clock_gettime
static uint64_t calibrate_tsc_frequency(void) {
    struct timespec start_ts, end_ts;
    uint64_t start_tsc, end_tsc;
    
    clock_gettime(CLOCK_MONOTONIC, &start_ts);
    start_tsc = rdtsc();
    
    // Sleep for 100ms to calibrate
    struct timespec sleep_time = { .tv_sec = 0, .tv_nsec = 100000000 };
    nanosleep(&sleep_time, NULL);
    
    end_tsc = rdtsc();
    clock_gettime(CLOCK_MONOTONIC, &end_ts);
    
    uint64_t cycles = end_tsc - start_tsc;
    uint64_t ns = (end_ts.tv_sec - start_ts.tv_sec) * 1000000000ULL +
                  (end_ts.tv_nsec - start_ts.tv_nsec);
    
    // Return cycles per nanosecond (scaled by 1000 for precision)
    return (cycles * 1000ULL) / ns;
}

static uint64_t g_tsc_cycles_per_ns_x1000 = 0;

static inline void nsleep_tsc(uint64_t nanoseconds) {
    if (g_tsc_cycles_per_ns_x1000 == 0) {
        g_tsc_cycles_per_ns_x1000 = calibrate_tsc_frequency();
    }
    
    uint64_t target_cycles = (nanoseconds * g_tsc_cycles_per_ns_x1000) / 1000ULL;
    
    uint64_t start = rdtsc();
    while ((rdtsc() - start) < target_cycles) {
        // Spin
    }
}
#endif

// ============================================================================
// Reference: clock_gettime based functions
// ============================================================================

static inline uint64_t get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

static inline void nsleep_clockgettime(uint64_t nanoseconds) {
    uint64_t start = get_time_ns();
    uint64_t target = start + nanoseconds;
    while (get_time_ns() < target) {
        // Spin
    }
}

// ============================================================================
// Benchmark Infrastructure
// ============================================================================

typedef struct {
    int64_t min_error;
    int64_t max_error;
    int64_t total_abs_error;
    double avg_error;
    double std_dev;
    int64_t median_error;
    int64_t p95_error;
    int64_t p99_error;
} benchmark_stats_t;

static int compare_int64(const void *a, const void *b) {
    int64_t arg1 = *(const int64_t*)a;
    int64_t arg2 = *(const int64_t*)b;
    if (arg1 < arg2) return -1;
    if (arg1 > arg2) return 1;
    return 0;
}

static void calculate_stats(int64_t *errors, int count, benchmark_stats_t *stats) {
    qsort(errors, count, sizeof(int64_t), compare_int64);
    
    stats->min_error = errors[0];
    stats->max_error = errors[count - 1];
    stats->median_error = errors[count / 2];
    stats->p95_error = errors[(int)(count * 0.95)];
    stats->p99_error = errors[(int)(count * 0.99)];
    
    int64_t sum = 0;
    int64_t abs_sum = 0;
    for (int i = 0; i < count; i++) {
        sum += errors[i];
        abs_sum += (errors[i] < 0) ? -errors[i] : errors[i];
    }
    
    stats->avg_error = (double)sum / count;
    stats->total_abs_error = abs_sum;
    
    // Calculate standard deviation
    double variance = 0.0;
    for (int i = 0; i < count; i++) {
        double diff = errors[i] - stats->avg_error;
        variance += diff * diff;
    }
    stats->std_dev = sqrt(variance / count);
}

static void print_stats(const char *name, uint64_t target_ns, benchmark_stats_t *stats, int iterations) {
    printf("\n--- %s ---\n", name);
    printf("  Target:          %10lu ns\n", target_ns);
    printf("  Average error:   %10.2f ns (%6.3f%%)\n", 
           stats->avg_error, (stats->avg_error * 100.0) / target_ns);
    printf("  Median error:    %10ld ns\n", stats->median_error);
    printf("  Std deviation:   %10.2f ns\n", stats->std_dev);
    printf("  Min error:       %10ld ns\n", stats->min_error);
    printf("  Max error:       %10ld ns\n", stats->max_error);
    printf("  95th percentile: %10ld ns\n", stats->p95_error);
    printf("  99th percentile: %10ld ns\n", stats->p99_error);
    printf("  Iterations:      %10d\n", iterations);
}

// ============================================================================
// Benchmark Functions
// ============================================================================

#ifdef __x86_64__
static void benchmark_tsc(uint64_t target_ns, int iterations) {
    int64_t *errors = malloc(iterations * sizeof(int64_t));
    
    printf("\nBenchmarking TSC-based nsleep...");
    fflush(stdout);
    
    for (int i = 0; i < iterations; i++) {
        uint64_t start = rdtsc();
        nsleep_tsc(target_ns);
        uint64_t end = rdtsc();
        
        // Convert cycles back to nanoseconds for error calculation
        uint64_t actual_cycles = end - start;
        uint64_t actual_ns = (actual_cycles * 1000ULL) / g_tsc_cycles_per_ns_x1000;
        
        errors[i] = (int64_t)actual_ns - (int64_t)target_ns;
    }
    
    printf(" Done!\n");
    
    benchmark_stats_t stats;
    calculate_stats(errors, iterations, &stats);
    print_stats("TSC-based nsleep", target_ns, &stats, iterations);
    
    free(errors);
}
#endif

#ifdef __ARM_ARCH
static void benchmark_arm_cycles(uint64_t target_ns, int iterations) {
    int64_t *errors = malloc(iterations * sizeof(int64_t));
    uint64_t freq = get_counter_frequency();
    
    printf("\nBenchmarking ARM cycle counter nsleep...");
    fflush(stdout);
    
    for (int i = 0; i < iterations; i++) {
        uint64_t start = get_cycles();
        nsleep_cycles(target_ns);
        uint64_t end = get_cycles();
        
        // Convert cycles back to nanoseconds
        uint64_t actual_cycles = end - start;
        uint64_t actual_ns = (actual_cycles * 1000000000ULL) / freq;
        
        errors[i] = (int64_t)actual_ns - (int64_t)target_ns;
    }
    
    printf(" Done!\n");
    
    benchmark_stats_t stats;
    calculate_stats(errors, iterations, &stats);
    print_stats("ARM cycle counter nsleep", target_ns, &stats, iterations);
    
    free(errors);
}
#endif

static void benchmark_clockgettime(uint64_t target_ns, int iterations) {
    int64_t *errors = malloc(iterations * sizeof(int64_t));
    
    printf("\nBenchmarking clock_gettime-based nsleep...");
    fflush(stdout);
    
    for (int i = 0; i < iterations; i++) {
        uint64_t start = get_time_ns();
        nsleep_clockgettime(target_ns);
        uint64_t end = get_time_ns();
        
        uint64_t actual_ns = end - start;
        errors[i] = (int64_t)actual_ns - (int64_t)target_ns;
    }
    
    printf(" Done!\n");
    
    benchmark_stats_t stats;
    calculate_stats(errors, iterations, &stats);
    print_stats("clock_gettime-based nsleep", target_ns, &stats, iterations);
    
    free(errors);
}

// ============================================================================
// System Setup
// ============================================================================

static void setup_realtime_priority(void) {
    // Pin to CPU 0
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(0, &cpuset);
    if (pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset) != 0) {
        fprintf(stderr, "Warning: Could not set CPU affinity\n");
    }
    
    // Set real-time priority (requires root or CAP_SYS_NICE)
    struct sched_param param = { .sched_priority = 99 };
    if (sched_setscheduler(0, SCHED_FIFO, &param) != 0) {
        fprintf(stderr, "Warning: Could not set real-time priority (run as root for best results)\n");
    } else {
        printf("✓ Real-time priority set (SCHED_FIFO, priority 99)\n");
    }
}

static void print_system_info(void) {
    printf("\n=== System Information ===\n");
    
#ifdef __x86_64__
    printf("Architecture: x86-64\n");
    if (g_tsc_cycles_per_ns_x1000 == 0) {
        g_tsc_cycles_per_ns_x1000 = calibrate_tsc_frequency();
    }
    printf("TSC Frequency: %.3f GHz (calibrated)\n", 
           g_tsc_cycles_per_ns_x1000 / 1000.0);
#endif

#ifdef __ARM_ARCH
    printf("Architecture: ARM\n");
    uint64_t freq = get_counter_frequency();
    printf("Counter Frequency: %.3f MHz\n", freq / 1000000.0);
#endif

    // Check clock resolution
    struct timespec res;
    clock_getres(CLOCK_MONOTONIC, &res);
    printf("CLOCK_MONOTONIC resolution: %ld ns\n", 
           res.tv_sec * 1000000000L + res.tv_nsec);
    
    printf("\n");
}

// ============================================================================
// Main
// ============================================================================

int main(int argc, char *argv[]) {
    int iterations = 10000;
    
    if (argc > 1) {
        iterations = atoi(argv[1]);
        if (iterations < 100 || iterations > 1000000) {
            fprintf(stderr, "Iterations must be between 100 and 1,000,000\n");
            return 1;
        }
    }
    
    printf("====================================================\n");
    printf("   Hardware Counter-Based nsleep Benchmark\n");
    printf("====================================================\n");
    
    print_system_info();
    setup_realtime_priority();
    
    printf("\nRunning benchmarks with %d iterations each...\n", iterations);
    
    uint64_t test_durations[] = {
        500,        // 500 ns
        1000,       // 1 us
        5000,       // 5 us
        10000,      // 10 us
        50000,      // 50 us
        100000,     // 100 us
        500000,     // 500 us
        1000000     // 1 ms
    };
    
    int num_tests = sizeof(test_durations) / sizeof(test_durations[0]);
    
    for (int i = 0; i < num_tests; i++) {
        uint64_t target = test_durations[i];
        
        printf("\n====================================================\n");
        printf("Testing %lu ns delay\n", target);
        printf("====================================================\n");
        
        benchmark_clockgettime(target, iterations);
        
#ifdef __x86_64__
        benchmark_tsc(target, iterations);
#endif
        
#ifdef __ARM_ARCH
        benchmark_arm_cycles(target, iterations);
#endif
    }
    
    printf("\n====================================================\n");
    printf("                 Benchmark Complete\n");
    printf("====================================================\n");
    printf("\nNote: For best results, run as root and ensure:\n");
    printf("  - CPU frequency scaling is disabled\n");
    printf("  - No other heavy processes running\n");
    printf("  - Kernel configured with CONFIG_HZ=1000 or higher\n");
    
    return 0;
}
