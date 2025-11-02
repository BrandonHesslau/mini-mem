#ifndef MINI_MEM_HPP
#define MINI_MEM_HPP

// Set to 1 to enable memory profiling, 0 to disable completely
#ifndef MINI_MEM_ENABLED
#define MINI_MEM_ENABLED 1
#endif

#if MINI_MEM_ENABLED

#include <iostream>
#include <vector>
#include <unordered_map>
#include <string>
#include <ctime>
#include <iomanip>
#include <chrono>
#include <algorithm>

namespace minimem
{
    namespace internal
    {
        struct AllocData
        {
            size_t bytes;
            std::string file;
            int line;
        };

        struct FileLineData
        {
            std::string file;
            size_t alloc_count;
            size_t total_size;
        };

        struct SummaryData
        {
            size_t total_bytes = 0;
            size_t peak_bytes = 0;
            size_t current_allocations = 0;
            size_t peak_allocations = 0;
            std::chrono::steady_clock::time_point start_time;
        };

        inline const char *get_file_name(const char *file)
        {
            const char *last_slash = nullptr;
            const char *p = file;

            while (*p)
            {
                if (*p == '/' || *p == '\\')
                    last_slash = p;
                ++p;
            }

            return last_slash ? last_slash + 1 : file;
        }

        inline void format_bytes(size_t bytes, char *buffer, size_t buffer_size)
        {
            if (bytes >= 1073741824)
                snprintf(buffer, buffer_size, "%.2f GB", bytes / 1073741824.0);
            else if (bytes >= 1048576)
                snprintf(buffer, buffer_size, "%.2f MB", bytes / 1048576.0);
            else if (bytes >= 1024)
                snprintf(buffer, buffer_size, "%.2f KB", bytes / 1024.0);
            else
                snprintf(buffer, buffer_size, "%zu B", bytes);
        }

        // Data structures that need to outlive everything else
        struct GlobalData
        {
            std::unordered_map<void *, AllocData> alloc_map;
            std::unordered_map<std::string, FileLineData> file_line_map;
            SummaryData summary;
            bool initialized = false;

            GlobalData()
            {
                summary.start_time = std::chrono::steady_clock::now();
                initialized = true;
            }

            ~GlobalData()
            {
                // Print leak report on destruction
                if (alloc_map.empty())
                {
                    std::cout << "\n=== Memory Leak Check ===\n";
                    std::cout << "No memory leaks detected! ✓\n";
                    std::cout << "=========================\n";
                    return;
                }

                std::cout << "\n=== Memory Leak Check ===\n";
                std::cout << alloc_map.size() << " leaked allocation(s) detected:\n\n";

                for (const auto &alloc : alloc_map)
                {
                    char size_buf[32];
                    format_bytes(alloc.second.bytes, size_buf, sizeof(size_buf));

                    std::cout << "  " << get_file_name(alloc.second.file.c_str())
                              << ":" << alloc.second.line
                              << " (" << size_buf << ")\n";
                }

                std::cout << "=========================\n";
            }
        };

        inline GlobalData &get_global_data()
        {
            static GlobalData data;
            return data;
        }

        inline SummaryData &get_summary()
        {
            return get_global_data().summary;
        }

        inline std::unordered_map<void *, AllocData> &get_alloc_map()
        {
            return get_global_data().alloc_map;
        }

        inline std::unordered_map<std::string, FileLineData> &get_file_line_map()
        {
            return get_global_data().file_line_map;
        }

        inline void record_allocation(void *ptr, size_t size, const char *file, int line)
        {
            if (!ptr)
                return;

            auto &alloc_map = get_alloc_map();
            auto &file_line_map = get_file_line_map();
            auto &summary = get_summary();

            // Store allocation data
            alloc_map[ptr] = {size, file, line};

            // Update file:line statistics
            std::string location = std::string(get_file_name(file)) + ":" + std::to_string(line);
            auto &file_data = file_line_map[location];
            file_data.file = location;
            file_data.alloc_count++;
            file_data.total_size += size;

            // Update summary
            summary.total_bytes += size;
            summary.current_allocations++;

            if (summary.total_bytes > summary.peak_bytes)
                summary.peak_bytes = summary.total_bytes;

            if (summary.current_allocations > summary.peak_allocations)
                summary.peak_allocations = summary.current_allocations;
        }

        inline void unrecord_allocation(void *ptr)
        {
            if (!ptr)
                return;

            auto &alloc_map = get_alloc_map();
            auto &file_line_map = get_file_line_map();
            auto &summary = get_summary();

            auto it = alloc_map.find(ptr);
            if (it == alloc_map.end())
                return;

            auto &alloc = it->second;
            std::string location = std::string(get_file_name(alloc.file.c_str())) + ":" + std::to_string(alloc.line);

            // Update file:line statistics
            auto file_it = file_line_map.find(location);
            if (file_it != file_line_map.end())
            {
                file_it->second.alloc_count--;
                file_it->second.total_size -= alloc.bytes;

                if (file_it->second.alloc_count == 0)
                    file_line_map.erase(file_it);
            }

            // Update summary
            summary.total_bytes -= alloc.bytes;
            summary.current_allocations--;

            alloc_map.erase(it);
        }

    } // namespace internal

    /**
     * @brief Prints a snapshot of the current memory tracking state.
     *
     * Displays information about all active memory allocations currently tracked
     * by the profiler. This includes details such as pointer addresses, sizes,
     * and allocation sites.
     *
     * @note Intended for debugging and development usage. Output formatting may
     *       be verbose and is not optimized for production environments.
     */
    inline void print_snapshot()
    {
        using namespace internal;

        auto &summary = get_summary();
        auto &file_line_map = get_file_line_map();
        auto &alloc_map = get_alloc_map();

        // Header
        time_t now = time(nullptr);
        struct tm *local_time = localtime(&now);

        std::cout << "==================================================================\n"
                  << "                    MEMORY PROFILE SNAPSHOT\n"
                  << "                       " << (local_time->tm_year + 1900) << "-"
                  << std::setw(2) << std::setfill('0') << (local_time->tm_mon + 1) << "-"
                  << std::setw(2) << std::setfill('0') << local_time->tm_mday << " "
                  << std::setw(2) << std::setfill('0') << local_time->tm_hour << ":"
                  << std::setw(2) << std::setfill('0') << local_time->tm_min << ":"
                  << std::setw(2) << std::setfill('0') << local_time->tm_sec << '\n'
                  << std::setfill(' ')
                  << "==================================================================\n\n";

        // Summary
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - summary.start_time)
                           .count();

        long hours = elapsed / (1000 * 60 * 60);
        long mins = (elapsed / (1000 * 60)) % 60;
        long secs = (elapsed / 1000) % 60;
        long ms = elapsed % 1000;

        char runtime_buffer[32];
        snprintf(runtime_buffer, sizeof(runtime_buffer), "%02ld:%02ld:%02ld.%03ld", hours, mins, secs, ms);

        char current_buffer[32], peak_buffer[32];
        format_bytes(summary.total_bytes, current_buffer, sizeof(current_buffer));
        format_bytes(summary.peak_bytes, peak_buffer, sizeof(peak_buffer));

        std::cout << "SUMMARY\n"
                  << "--------\n"
                  << "  " << std::left << std::setw(22) << "Runtime:" << std::right << runtime_buffer << "\n"
                  << std::left
                  << "  " << std::setw(22) << "Current Usage:" << std::right << current_buffer << "\n"
                  << std::left
                  << "  " << std::setw(22) << "Peak Usage:" << std::right << peak_buffer << "\n"
                  << std::left
                  << "  " << std::setw(22) << "Active Allocations:" << std::right << summary.current_allocations << "\n"
                  << std::left
                  << "  " << std::setw(22) << "Peak Allocations:" << std::right << summary.peak_allocations << "\n";

        // Allocation breakdown
        if (!file_line_map.empty())
        {
            const int srcWidth = 40;
            const int countWidth = 12;
            const int totalWidth = 14;
            const int avgWidth = 12;

            std::cout << "\nALLOCATION BREAKDOWN (Current Active)\n"
                      << "--------------------------------------\n"
                      << "  " << std::left << std::setw(srcWidth) << "Source"
                      << std::right << std::setw(countWidth) << "Count"
                      << std::setw(totalWidth) << "Total Size"
                      << std::setw(avgWidth) << "Avg Size" << "\n"
                      << "  " << std::string(srcWidth + countWidth + totalWidth + avgWidth, '-') << "\n";

            // Sort by total size descending
            std::vector<FileLineData> sorted;
            sorted.reserve(file_line_map.size());
            for (const auto &kv : file_line_map)
                sorted.push_back(kv.second);

            std::sort(sorted.begin(), sorted.end(), [](const FileLineData &a, const FileLineData &b)
                      { return a.total_size > b.total_size; });

            for (const auto &r : sorted)
            {
                char total_buf[32], avg_buf[32];
                format_bytes(r.total_size, total_buf, sizeof(total_buf));
                format_bytes(r.total_size / r.alloc_count, avg_buf, sizeof(avg_buf));

                std::cout << "  " << std::left << std::setw(srcWidth) << r.file
                          << std::right << std::setw(countWidth) << r.alloc_count
                          << std::setw(totalWidth) << total_buf
                          << std::setw(avgWidth) << avg_buf << "\n";
            }
        }

        std::cout << "\n==================================================================\n";
    }

} // namespace minimem

// Overload new/delete operators
inline void *operator new(std::size_t size, const char *file, int line)
{
    void *p = std::malloc(size);
    minimem::internal::record_allocation(p, size, file, line);
    return p;
}

inline void *operator new[](std::size_t size, const char *file, int line)
{
    void *p = std::malloc(size);
    minimem::internal::record_allocation(p, size, file, line);
    return p;
}

inline void *operator new(std::size_t size)
{
    return std::malloc(size);
}

inline void *operator new[](std::size_t size)
{
    return std::malloc(size);
}

inline void operator delete(void *p) noexcept
{
    minimem::internal::unrecord_allocation(p);
    std::free(p);
}

inline void operator delete[](void *p) noexcept
{
    minimem::internal::unrecord_allocation(p);
    std::free(p);
}

// Macro to track allocations
#define new new (__FILE__, __LINE__)

#else // MINI_MEM_ENABLED == 0

// Disabled version - no overhead
namespace minimem
{
    /**
     * @brief Memory profiling is disabled. Set MINI_MEM_ENABLED=1 to enable.
     **/
    inline void print_snapshot()
    {
        std::cout << "Memory profiling is disabled. Set MINI_MEM_ENABLED=1 to enable.\n";
    }
}

#endif // MINI_MEM_ENABLED

#endif // MINI_MEM_HPP