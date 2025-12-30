#include <chrono>
#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <climits>

using namespace std;
using namespace std::chrono;

// Template to work with different clock types
template<typename Clock>
class TimingAnalyzer {
public:
    static void analyze_clock_resolution() {
        cout << "\n=== Analyzing Clock Resolution ===" << endl;
        cout << "Clock: " << get_clock_name() << endl;
        
        // Measure minimum observable time difference
        vector<long long> deltas;
        constexpr int SAMPLES = 100000;  // Increased from 10000
        
        cout << "  Collecting " << SAMPLES << " samples..." << flush;
        
        for (int i = 0; i < SAMPLES; i++) {
            auto start = Clock::now();
            auto end = Clock::now();
            
            auto delta = duration_cast<nanoseconds>(end - start).count();
            if (delta > 0) {
                deltas.push_back(delta);
            }
        }
        
        cout << " Done!" << endl;
        
        if (!deltas.empty()) {
            sort(deltas.begin(), deltas.end());
            
            long long min_delta = deltas.front();
            long long median_delta = deltas[deltas.size() / 2];
            double avg_delta = accumulate(deltas.begin(), deltas.end(), 0LL) / 
                              static_cast<double>(deltas.size());
            
            // Calculate percentiles
            long long p95 = deltas[static_cast<size_t>(deltas.size() * 0.95)];
            long long p99 = deltas[static_cast<size_t>(deltas.size() * 0.99)];
            
            cout << "  Minimum observable delta: " << min_delta << " ns" << endl;
            cout << "  Median delta: " << median_delta << " ns" << endl;
            cout << "  Average delta: " << fixed << setprecision(2) << avg_delta << " ns" << endl;
            cout << "  95th percentile: " << p95 << " ns" << endl;
            cout << "  99th percentile: " << p99 << " ns" << endl;
            cout << "  Samples with delta > 0: " << deltas.size() << "/" << SAMPLES << endl;
        }
        
        // Show clock period (theoretical resolution)
        using period = typename Clock::period;
        double period_ns = static_cast<double>(period::num) / period::den * 1e9;
        cout << "  Clock period (theoretical): " << period_ns << " ns" << endl;
        cout << "  Clock is steady: " << (Clock::is_steady ? "yes" : "no") << endl;
    }
    
    static void test_sleep_accuracy(long long target_ns, int iterations = 10000) {  // Increased from 1000
        cout << "\n=== Testing sleep_for(" << target_ns << " ns) ===" << endl;
        cout << "  Running " << iterations << " iterations..." << flush;
        
        vector<long long> errors;
        errors.reserve(iterations);
        long long max_error = 0;
        long long min_error = LLONG_MAX;
        long long total_error = 0;
        
        for (int i = 0; i < iterations; i++) {
            auto start = Clock::now();
            this_thread::sleep_for(nanoseconds(target_ns));
            auto end = Clock::now();
            
            long long actual_ns = duration_cast<nanoseconds>(end - start).count();
            long long error = actual_ns - target_ns;
            long long abs_error = abs(error);
            
            errors.push_back(error);
            total_error += abs_error;
            max_error = max(max_error, abs_error);
            min_error = min(min_error, abs_error);
        }
        
        cout << " Done!" << endl;
        
        // Calculate statistics
        sort(errors.begin(), errors.end());
        double avg_error = total_error / static_cast<double>(iterations);
        long long median_error = errors[iterations / 2];
        
        // Calculate percentiles
        long long p95_error = abs(errors[static_cast<size_t>(iterations * 0.95)]);
        long long p99_error = abs(errors[static_cast<size_t>(iterations * 0.99)]);
        
        // Calculate standard deviation
        double variance = 0.0;
        for (auto err : errors) {
            double diff = abs(err) - avg_error;
            variance += diff * diff;
        }
        double stddev = sqrt(variance / iterations);
        
        // Display results
        cout << "  Target:           " << target_ns << " ns" << endl;
        cout << "  Average error:    " << fixed << setprecision(2) 
             << avg_error << " ns (" << (avg_error * 100.0 / target_ns) << "%)" << endl;
        cout << "  Median error:     " << median_error << " ns" << endl;
        cout << "  Std deviation:    " << stddev << " ns" << endl;
        cout << "  95th percentile:  " << p95_error << " ns" << endl;
        cout << "  99th percentile:  " << p99_error << " ns" << endl;
        cout << "  Min error:        " << min_error << " ns" << endl;
        cout << "  Max error:        " << max_error << " ns" << endl;
        cout << "  Iterations:       " << iterations << endl;
    }
    
    static void busy_wait(long long target_ns) {
        auto start = Clock::now();
        while (duration_cast<nanoseconds>(Clock::now() - start).count() < target_ns) {
            // Spin
        }
    }
    
    static void test_busy_wait_accuracy(long long target_ns, int iterations = 10000) {  // Increased from 1000
        cout << "\n=== Testing busy_wait(" << target_ns << " ns) ===" << endl;
        cout << "  Running " << iterations << " iterations..." << flush;
        
        vector<long long> errors;
        errors.reserve(iterations);
        long long max_error = 0;
        long long min_error = LLONG_MAX;
        long long total_error = 0;
        
        for (int i = 0; i < iterations; i++) {
            auto start = Clock::now();
            busy_wait(target_ns);
            auto end = Clock::now();
            
            long long actual_ns = duration_cast<nanoseconds>(end - start).count();
            long long error = actual_ns - target_ns;
            long long abs_error = abs(error);
            
            errors.push_back(error);
            total_error += abs_error;
            max_error = max(max_error, abs_error);
            min_error = min(min_error, abs_error);
        }
        
        cout << " Done!" << endl;
        
        // Calculate statistics
        sort(errors.begin(), errors.end());
        double avg_error = total_error / static_cast<double>(iterations);
        long long median_error = errors[iterations / 2];
        
        // Calculate percentiles
        long long p95_error = abs(errors[static_cast<size_t>(iterations * 0.95)]);
        long long p99_error = abs(errors[static_cast<size_t>(iterations * 0.99)]);
        
        double variance = 0.0;
        for (auto err : errors) {
            double diff = abs(err) - avg_error;
            variance += diff * diff;
        }
        double stddev = sqrt(variance / iterations);
        
        cout << "  Target:           " << target_ns << " ns" << endl;
        cout << "  Average error:    " << fixed << setprecision(2) 
             << avg_error << " ns (" << (avg_error * 100.0 / target_ns) << "%)" << endl;
        cout << "  Median error:     " << median_error << " ns" << endl;
        cout << "  Std deviation:    " << stddev << " ns" << endl;
        cout << "  95th percentile:  " << p95_error << " ns" << endl;
        cout << "  99th percentile:  " << p99_error << " ns" << endl;
        cout << "  Min error:        " << min_error << " ns" << endl;
        cout << "  Max error:        " << max_error << " ns" << endl;
        cout << "  Iterations:       " << iterations << endl;
    }
    
    static void find_minimum_measurable_delay() {
        cout << "\n=== Finding Minimum Measurable Delay ===" << endl;
        
        vector<long long> test_durations = {
            10,       // 10 ns
            50,       // 50 ns
            100,      // 100 ns
            500,      // 500 ns
            1000,     // 1 us
            5000,     // 5 us
            10000,    // 10 us
            50000,    // 50 us
            100000    // 100 us
        };
        
        constexpr int trials = 1000;  // Increased from 100
        
        for (auto target : test_durations) {
            int success_count = 0;
            vector<long long> actual_times;
            actual_times.reserve(trials);
            
            for (int i = 0; i < trials; i++) {
                auto start = Clock::now();
                busy_wait(target);
                auto end = Clock::now();
                
                long long actual = duration_cast<nanoseconds>(end - start).count();
                actual_times.push_back(actual);
                
                // Consider successful if within 50% of target
                if (actual >= target * 0.5 && actual <= target * 1.5) {
                    success_count++;
                }
            }
            
            sort(actual_times.begin(), actual_times.end());
            long long median_actual = actual_times[trials / 2];
            
            double success_rate = (success_count * 100.0) / trials;
            cout << "  " << setw(6) << target << " ns: " 
                 << fixed << setprecision(1) << setw(5) << success_rate << "% accuracy"
                 << " (median actual: " << median_actual << " ns)" << endl;
            
            if (success_rate >= 90.0) {
                cout << "  -> Minimum reliable delay appears to be around " 
                     << target << " ns" << endl;
                break;
            }
        }
    }
    
private:
    static string get_clock_name() {
        if (is_same<Clock, high_resolution_clock>::value)
            return "high_resolution_clock";
        else if (is_same<Clock, steady_clock>::value)
            return "steady_clock";
        else if (is_same<Clock, system_clock>::value)
            return "system_clock";
        else
            return "unknown_clock";
    }
};

int main() {
    cout << "==================================================" << endl;
    cout << "         std::chrono Timing Accuracy Test        " << endl;
    cout << "         (High Iteration Count Version)          " << endl;
    cout << "==================================================" << endl;
    
    // Analyze different clocks
    TimingAnalyzer<high_resolution_clock>::analyze_clock_resolution();
    TimingAnalyzer<steady_clock>::analyze_clock_resolution();
    TimingAnalyzer<system_clock>::analyze_clock_resolution();
    
    // Find minimum measurable delay
    TimingAnalyzer<high_resolution_clock>::find_minimum_measurable_delay();
    
    // Test sleep_for accuracy at various durations
    cout << "\n==================================================" << endl;
    cout << "              sleep_for() Accuracy Tests         " << endl;
    cout << "==================================================" << endl;
    
    TimingAnalyzer<high_resolution_clock>::test_sleep_accuracy(1000);      // 1 us
    TimingAnalyzer<high_resolution_clock>::test_sleep_accuracy(10000);     // 10 us
    TimingAnalyzer<high_resolution_clock>::test_sleep_accuracy(100000);    // 100 us
    TimingAnalyzer<high_resolution_clock>::test_sleep_accuracy(1000000);   // 1 ms
    TimingAnalyzer<high_resolution_clock>::test_sleep_accuracy(10000000);  // 10 ms
    
    // Test busy-wait accuracy at various durations
    cout << "\n==================================================" << endl;
    cout << "              Busy-Wait Accuracy Tests           " << endl;
    cout << "==================================================" << endl;
    
    TimingAnalyzer<high_resolution_clock>::test_busy_wait_accuracy(1000);      // 1 us
    TimingAnalyzer<high_resolution_clock>::test_busy_wait_accuracy(10000);     // 10 us
    TimingAnalyzer<high_resolution_clock>::test_busy_wait_accuracy(100000);    // 100 us
    TimingAnalyzer<high_resolution_clock>::test_busy_wait_accuracy(1000000);   // 1 ms
    
    cout << "\n==================================================" << endl;
    cout << "                   Test Complete                  " << endl;
    cout << "==================================================" << endl;
    
    return 0;
}
