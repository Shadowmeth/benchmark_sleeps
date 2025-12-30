#include <chrono>
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <map>

using namespace std;
using namespace std::chrono;

template<typename Clock>
class ClockResolutionFinder {
public:
    static void find_absolute_minimum_resolution() {
        cout << "\n=== Finding Absolute Minimum Clock Resolution ===" << endl;
        cout << "Clock: " << get_clock_name() << endl;
        
        // Collect a large number of consecutive timestamp readings
        constexpr int SAMPLES = 1000000;
        vector<long long> timestamps;
        timestamps.reserve(SAMPLES);
        
        cout << "Collecting " << SAMPLES << " consecutive timestamps..." << flush;
        
        for (int i = 0; i < SAMPLES; i++) {
            auto now = Clock::now();
            timestamps.push_back(duration_cast<nanoseconds>(now.time_since_epoch()).count());
        }
        
        cout << " Done!" << endl;
        
        // Calculate all deltas between consecutive readings
        vector<long long> deltas;
        deltas.reserve(SAMPLES - 1);
        
        for (size_t i = 1; i < timestamps.size(); i++) {
            long long delta = timestamps[i] - timestamps[i-1];
            if (delta > 0) {  // Only keep positive deltas
                deltas.push_back(delta);
            }
        }
        
        if (deltas.empty()) {
            cout << "ERROR: Clock has no observable resolution!" << endl;
            return;
        }
        
        // Sort to find minimum
        sort(deltas.begin(), deltas.end());
        
        // Find the absolute minimum non-zero delta
        long long absolute_min = deltas[0];
        
        // Count frequency of each delta value (histogram)
        map<long long, int> histogram;
        for (auto d : deltas) {
            histogram[d]++;
        }
        
        // Display results
        cout << "\n--- Resolution Analysis ---" << endl;
        cout << "Total samples collected: " << SAMPLES << endl;
        cout << "Non-zero deltas found: " << deltas.size() << endl;
        cout << "Zero deltas (same timestamp): " << (SAMPLES - 1 - deltas.size()) << endl;
        
        cout << "\n*** ABSOLUTE MINIMUM RESOLUTION: " << absolute_min << " ns ***" << endl;
        
        // Show theoretical clock period
        using period = typename Clock::period;
        double period_ns = static_cast<double>(period::num) / period::den * 1e9;
        cout << "\nClock period (theoretical from std::chrono): " << period_ns << " ns" << endl;
        
        // Show most common delta values
        cout << "\nMost common delta values (tick frequencies):" << endl;
        
        vector<pair<long long, int>> sorted_histogram(histogram.begin(), histogram.end());
        sort(sorted_histogram.begin(), sorted_histogram.end(), 
             [](const auto& a, const auto& b) { return a.second > b.second; });
        
        int count = 0;
        for (const auto& [delta, freq] : sorted_histogram) {
            if (count++ >= 10) break;  // Show top 10
            double percentage = (freq * 100.0) / deltas.size();
            cout << "  " << setw(8) << delta << " ns: " 
                 << setw(8) << freq << " times (" 
                 << fixed << setprecision(2) << setw(6) << percentage << "%)" << endl;
        }
        
        // Check if minimum is a fundamental quantum
        cout << "\n--- Quantum Analysis ---" << endl;
        bool is_quantum = true;
        long long quantum = absolute_min;
        
        // Check if all deltas are multiples of the minimum
        int non_multiples = 0;
        for (auto d : deltas) {
            if (d % quantum != 0) {
                non_multiples++;
                is_quantum = false;
            }
        }
        
        if (is_quantum) {
            cout << "✓ All deltas are multiples of " << quantum << " ns" << endl;
            cout << "✓ This is the FUNDAMENTAL CLOCK QUANTUM" << endl;
        } else {
            cout << "✗ Not all deltas are multiples of minimum (" 
                 << non_multiples << " exceptions)" << endl;
            cout << "✗ Clock may have variable resolution or jitter" << endl;
        }
        
        // Statistical summary
        long long median = deltas[deltas.size() / 2];
        long long p95 = deltas[static_cast<size_t>(deltas.size() * 0.95)];
        long long p99 = deltas[static_cast<size_t>(deltas.size() * 0.99)];
        long long max = deltas.back();
        
        cout << "\n--- Statistical Summary ---" << endl;
        cout << "Minimum:        " << absolute_min << " ns" << endl;
        cout << "Median:         " << median << " ns" << endl;
        cout << "95th percentile: " << p95 << " ns" << endl;
        cout << "99th percentile: " << p99 << " ns" << endl;
        cout << "Maximum:        " << max << " ns" << endl;
        
        // Jitter analysis
        double jitter_ratio = static_cast<double>(max) / absolute_min;
        cout << "\n--- Jitter Analysis ---" << endl;
        cout << "Max/Min ratio: " << fixed << setprecision(2) << jitter_ratio << "x" << endl;
        
        if (jitter_ratio < 2.0) {
            cout << "✓ Very stable clock (low jitter)" << endl;
        } else if (jitter_ratio < 10.0) {
            cout << "⚠ Moderate jitter present" << endl;
        } else {
            cout << "✗ High jitter - clock resolution varies significantly" << endl;
        }
    }
    
    static void test_gcd_of_deltas() {
        cout << "\n=== Finding GCD of All Deltas ===" << endl;
        cout << "This finds the greatest common divisor - the true quantum" << endl;
        
        constexpr int SAMPLES = 100000;
        vector<long long> deltas;
        
        cout << "Collecting samples..." << flush;
        
        for (int i = 0; i < SAMPLES; i++) {
            auto t1 = Clock::now();
            auto t2 = Clock::now();
            long long delta = duration_cast<nanoseconds>(t2 - t1).count();
            if (delta > 0) {
                deltas.push_back(delta);
            }
        }
        
        cout << " Done!" << endl;
        
        if (deltas.empty()) {
            cout << "No deltas found!" << endl;
            return;
        }
        
        // Calculate GCD of all deltas
        long long result = deltas[0];
        for (size_t i = 1; i < deltas.size(); i++) {
            result = gcd(result, deltas[i]);
            if (result == 1) break;  // Can't get smaller
        }
        
        cout << "GCD of all deltas: " << result << " ns" << endl;
        
        if (result == 1) {
            cout << "⚠ GCD is 1 - clock has variable resolution or high precision" << endl;
        } else {
            cout << "✓ Fundamental quantum appears to be: " << result << " ns" << endl;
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
    
    static long long gcd(long long a, long long b) {
        while (b != 0) {
            long long temp = b;
            b = a % b;
            a = temp;
        }
        return a;
    }
};

int main() {
    cout << "===========================================================" << endl;
    cout << "     std::chrono ABSOLUTE MINIMUM RESOLUTION FINDER       " << endl;
    cout << "===========================================================" << endl;
    
    // Test all available clocks
    ClockResolutionFinder<high_resolution_clock>::find_absolute_minimum_resolution();
    ClockResolutionFinder<high_resolution_clock>::test_gcd_of_deltas();
    
    ClockResolutionFinder<steady_clock>::find_absolute_minimum_resolution();
    ClockResolutionFinder<steady_clock>::test_gcd_of_deltas();
    
    ClockResolutionFinder<system_clock>::find_absolute_minimum_resolution();
    ClockResolutionFinder<system_clock>::test_gcd_of_deltas();
    
    cout << "\n===========================================================" << endl;
    cout << "                      SUMMARY                              " << endl;
    cout << "===========================================================" << endl;
    cout << "The 'ABSOLUTE MINIMUM RESOLUTION' value is the smallest" << endl;
    cout << "time increment your system's clock can measure." << endl;
    cout << "This is the fundamental limit for timing precision." << endl;
    cout << "===========================================================" << endl;
    
    return 0;
}
