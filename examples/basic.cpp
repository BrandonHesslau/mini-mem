#include "../mini_mem.hpp"

int main()
{
    int *data = new int[1000];
    // Leaks reported automatically at exit
}