#include "../mini_mem.hpp"
#include <vector>
#include <thread>
#include <chrono>

class MemoryBenchmark
{
private:
    std::vector<void *> allocations;

    void sleep_ms(int ms)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    }

public:
    void test_basic_allocations()
    {
        std::cout << "\n=== TEST 1: Basic Allocations ===\n";

        int *a = new int;
        int *b = new int[100];
        float *c = new float[500];

        minimem::print_snapshot();

        delete a;
        delete[] b;
        delete[] c;
    }

    void test_multiple_locations()
    {
        std::cout << "\n=== TEST 2: Multiple Allocation Sites ===\n";

        // Line 35
        int *data1 = new int[1000];

        // Line 38
        float *data2 = new float[2000];

        // Line 41
        double *data3 = new double[500];

        // Line 44 - allocate multiple times from same location
        for (int i = 0; i < 10; i++)
        {
            char *temp = new char[100];
            allocations.push_back(temp);
        }

        minimem::print_snapshot();

        // Cleanup
        delete[] data1;
        delete[] data2;
        delete[] data3;
        for (auto ptr : allocations)
            delete[] (char *)ptr;
        allocations.clear();
    }

    void test_leak_detection()
    {
        std::cout << "\n=== TEST 3: Leak Detection ===\n";

        // Intentional leaks
        int *leak1 = new int[50];
        float *leak2 = new float[100];
        char *leak3 = new char[200];

        std::cout << "Created 3 intentional leaks...\n";
        minimem::print_snapshot();

        // Note: Not deleting these on purpose to show leak detection
    }

    void test_allocation_and_deallocation()
    {
        std::cout << "\n=== TEST 4: Allocation/Deallocation Cycle ===\n";

        std::cout << "Allocating 100 blocks...\n";
        for (int i = 0; i < 100; i++)
        {
            int *block = new int[1000];
            allocations.push_back(block);
        }

        minimem::print_snapshot();

        std::cout << "\nFreeing 50 blocks...\n";
        for (int i = 0; i < 50; i++)
        {
            delete[] (int *)allocations[i];
        }
        allocations.erase(allocations.begin(), allocations.begin() + 50);

        minimem::print_snapshot();

        std::cout << "\nFreeing remaining 50 blocks...\n";
        for (auto ptr : allocations)
            delete[] (int *)ptr;
        allocations.clear();

        minimem::print_snapshot();
    }

    void test_large_allocations()
    {
        std::cout << "\n=== TEST 5: Large Allocations (Size Display) ===\n";

        // 1 KB
        char *small = new char[1024];

        // 1 MB
        char *medium = new char[1024 * 1024];

        // 10 MB
        char *large = new char[10 * 1024 * 1024];

        // 100 MB
        char *huge = new char[100 * 1024 * 1024];

        minimem::print_snapshot();

        delete[] small;
        delete[] medium;
        delete[] large;
        delete[] huge;
    }

    void test_many_small_allocations()
    {
        std::cout << "\n=== TEST 6: Many Small Allocations ===\n";

        // Create 1000 small allocations from same location
        for (int i = 0; i < 1000; i++)
        {
            int *tiny = new int[10];
            allocations.push_back(tiny);
        }

        minimem::print_snapshot();

        // Cleanup
        for (auto ptr : allocations)
            delete[] (int *)ptr;
        allocations.clear();
    }

    void test_runtime_tracking()
    {
        std::cout << "\n=== TEST 7: Runtime Tracking ===\n";

        int *a = new int[100];
        minimem::print_snapshot();

        std::cout << "\nWaiting 2 seconds...\n";
        sleep_ms(2000);

        int *b = new int[200];
        minimem::print_snapshot();

        delete[] a;
        delete[] b;
    }

    void test_peak_tracking()
    {
        std::cout << "\n=== TEST 8: Peak Usage Tracking ===\n";

        std::cout << "Initial state:\n";
        minimem::print_snapshot();

        std::cout << "\nAllocating 50 MB...\n";
        char *big1 = new char[50 * 1024 * 1024];
        minimem::print_snapshot();

        std::cout << "\nAllocating another 100 MB (new peak)...\n";
        char *big2 = new char[100 * 1024 * 1024];
        minimem::print_snapshot();

        std::cout << "\nFreeing 100 MB (current should drop, peak should stay)...\n";
        delete[] big2;
        minimem::print_snapshot();

        delete[] big1;
    }

    void run_all_tests()
    {
        test_basic_allocations();
        sleep_ms(500);

        test_multiple_locations();
        sleep_ms(500);

        test_allocation_and_deallocation();
        sleep_ms(500);

        test_large_allocations();
        sleep_ms(500);

        test_many_small_allocations();
        sleep_ms(500);

        test_runtime_tracking();
        sleep_ms(500);

        test_peak_tracking();
        sleep_ms(500);

        test_leak_detection(); // Run this last since it leaks on purpose

        std::cout << "\n";
    }
};

int main()
{
    MemoryBenchmark benchmark;
    benchmark.run_all_tests();

    std::cout << "\n\nFinal snapshot (showing leaks from Test 3):\n";
    minimem::print_snapshot();

    return 0;
}