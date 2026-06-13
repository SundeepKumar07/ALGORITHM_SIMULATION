// ============================================================
//  SortRecorder.h
//  Runs each sorting algorithm on a copy of the array and
//  records every compare / swap moment as a SortStep.
//  The animation simply plays these steps back.
// ============================================================
#pragma once
#include "SortStep.h"
#include <vector>

class SortRecorder {
public:
    // Call one of these; steps are stored in this->steps
    void recordBitonic(std::vector<int> arr);
    void recordMerge  (std::vector<int> arr);
    void recordQuick  (std::vector<int> arr);

    std::vector<SortStep> steps;

private:
    int  cmp_  = 0;
    int  swap_ = 0;
    int  phase_= 0;
    int  totalPhases_ = 0;

    // ── Bitonic helpers ──────────────────────────────────────
    void bitonicSort (std::vector<int>& a, int lo, int cnt, bool asc);
    void bitonicMerge(std::vector<int>& a, int lo, int cnt, bool asc);

    // ── Merge helpers ────────────────────────────────────────
    void mergeSort(std::vector<int>& a, int l, int r,
                   std::vector<BarState>& st);
    void merge    (std::vector<int>& a, int l, int m, int r,
                   std::vector<BarState>& st);

    // ── Quick helpers ────────────────────────────────────────
    void quickSort(std::vector<int>& a, int l, int r,
                   std::vector<BarState>& st);
    int  partition(std::vector<int>& a, int l, int r,
                   std::vector<BarState>& st);

    // ── Utility ──────────────────────────────────────────────
    void snapshot(const std::vector<int>& a,
                  const std::vector<BarState>& st,
                  const std::string& msg);

    // count phases for bitonic
    int  countBitonicPhases(int n);
};