#pragma once
#include <string>
#include <vector>

enum class BarState {
    NORMAL,
    COMPARING,
    SWAPPED,
    SORTED,
    PIVOT,
    MERGE_LEFT,
    MERGE_RIGHT
};

struct SortStep {
    std::vector<int> array;
    std::vector<BarState> states;
    std::string message;
    int comparisons = 0;
    int swaps = 0;
    int phase = 0;
    int totalPhases = 0;
};