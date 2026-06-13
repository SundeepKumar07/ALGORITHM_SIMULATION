// ============================================================
//  SortRecorder.cpp
// ============================================================
#include "SortRecorder.h"
#include <algorithm>
#include <cmath>
#include <sstream>

// ── utility: push one snapshot ───────────────────────────────
void SortRecorder::snapshot(const std::vector<int>& a,
                             const std::vector<BarState>& st,
                             const std::string& msg) {
    SortStep s;
    s.array       = a;
    s.states      = st;
    s.message     = msg;
    s.comparisons = cmp_;
    s.swaps       = swap_;
    s.phase       = phase_;
    s.totalPhases = totalPhases_;
    steps.push_back(s);
}

// ── helper: count log²n phases for bitonic ──────────────────
int SortRecorder::countBitonicPhases(int n) {
    int cnt = 0;
    for (int k = 2; k <= n; k <<= 1)
        for (int j = k >> 1; j > 0; j >>= 1)
            ++cnt;
    return cnt;
}

// ════════════════════════════════════════════════════════════
//  BITONIC SORT
// ════════════════════════════════════════════════════════════

void SortRecorder::recordBitonic(std::vector<int> arr) {
    steps.clear();
    cmp_ = swap_ = phase_ = 0;

    // Pad to next power of 2
    int n = (int)arr.size();
    int padded = 1;
    while (padded < n) padded <<= 1;
    int orig = n;
    while ((int)arr.size() < padded) arr.push_back(0); // pad with 0

    totalPhases_ = countBitonicPhases(padded);

    std::vector<BarState> st(padded, BarState::NORMAL);

    // Initial snapshot
    snapshot(arr, st, "Initial array — starting Bitonic Sort");

    // Iterative bitonic sort (easier to annotate phase-by-phase)
    for (int k = 2; k <= padded; k <<= 1) {
        for (int j = k >> 1; j > 0; j >>= 1) {
            ++phase_;
            std::ostringstream phaseMsg;
            phaseMsg << "Phase " << phase_ << "/" << totalPhases_
                     << "  |  k=" << k << " j=" << j
                     << "  — compare-swap pairs (parallel in real HW):";

            // collect pairs first to show them all yellow
            std::fill(st.begin(), st.end(), BarState::NORMAL);
            // mark sorted tail from previous passes
            std::vector<std::pair<int,int>> pairs;
            for (int i = 0; i < padded; ++i) {
                int l = i ^ j;
                if (l > i) pairs.push_back({i, l});
            }

            // Show all comparing pairs yellow
            for (auto& p : pairs) {
                st[p.first]  = BarState::COMPARING;
                st[p.second] = BarState::COMPARING;
            }
            std::string msg = phaseMsg.str();
            for (auto& p : pairs)
                msg += " (" + std::to_string(p.first) + ","
                            + std::to_string(p.second) + ")";
            snapshot(arr, st, msg);

            // Now perform the swaps and mark green
            std::fill(st.begin(), st.end(), BarState::NORMAL);
            for (auto& p : pairs) {
                int i = p.first, l = p.second;
                ++cmp_;
                bool ascending = ((i & k) == 0);
                if ((ascending && arr[i] > arr[l]) ||
                    (!ascending && arr[i] < arr[l])) {
                    std::swap(arr[i], arr[l]);
                    ++swap_;
                    st[i] = BarState::SWAPPED;
                    st[l] = BarState::SWAPPED;
                } else {
                    st[i] = BarState::COMPARING;
                    st[l] = BarState::COMPARING;
                }
            }
            snapshot(arr, st, "After swaps — phase " + std::to_string(phase_));
        }
    }

    // Remove padding from display — mark as sorted
    std::fill(st.begin(), st.end(), BarState::SORTED);
    // Trim array back to original size for final display
    arr.resize(orig);
    st.resize(orig);
    snapshot(arr, st, "Sorted! Total comparisons: " + std::to_string(cmp_)
             + "  Swaps: " + std::to_string(swap_));
}

// ════════════════════════════════════════════════════════════
//  MERGE SORT
// ════════════════════════════════════════════════════════════

void SortRecorder::recordMerge(std::vector<int> arr) {
    steps.clear();
    cmp_ = swap_ = phase_ = 0;

    int n = (int)arr.size();
    // count phases = log2(n) levels
    totalPhases_ = (int)std::ceil(std::log2(n));

    std::vector<BarState> st(n, BarState::NORMAL);
    snapshot(arr, st, "Initial array — starting Merge Sort");

    mergeSort(arr, 0, n - 1, st);

    std::fill(st.begin(), st.end(), BarState::SORTED);
    snapshot(arr, st, "Sorted! Total comparisons: " + std::to_string(cmp_)
             + "  Swaps: " + std::to_string(swap_));
}

void SortRecorder::mergeSort(std::vector<int>& a, int l, int r,
                              std::vector<BarState>& st) {
    if (l >= r) return;
    int m = l + (r - l) / 2;
    mergeSort(a, l,     m, st);
    mergeSort(a, m + 1, r, st);
    merge(a, l, m, r, st);
}

void SortRecorder::merge(std::vector<int>& a, int l, int m, int r,
                          std::vector<BarState>& st) {
    ++phase_;
    int n1 = m - l + 1, n2 = r - m;
    std::vector<int> L(a.begin() + l, a.begin() + l + n1);
    std::vector<int> R(a.begin() + m + 1, a.begin() + m + 1 + n2);

    // Highlight subarrays
    std::fill(st.begin(), st.end(), BarState::NORMAL);
    for (int i = l; i <= m; ++i) st[i] = BarState::MERGE_LEFT;
    for (int i = m+1; i <= r; ++i) st[i] = BarState::MERGE_RIGHT;

    std::ostringstream msg;
    msg << "Merge [" << l << ".." << m << "] with [" << (m+1) << ".." << r << "]"
        << "  Phase " << phase_ << "/" << totalPhases_;
    snapshot(a, st, msg.str());

    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        ++cmp_;
        std::fill(st.begin(), st.end(), BarState::NORMAL);
        for (int x = l;   x <= m;  ++x) st[x] = BarState::MERGE_LEFT;
        for (int x = m+1; x <= r;  ++x) st[x] = BarState::MERGE_RIGHT;
        st[l + i] = BarState::COMPARING;
        st[m+1+j] = BarState::COMPARING;
        snapshot(a, st, "Comparing " + std::to_string(L[i])
                 + " vs " + std::to_string(R[j]));

        if (L[i] <= R[j]) a[k++] = L[i++];
        else               { a[k++] = R[j++]; ++swap_; }

        st[k-1] = BarState::SWAPPED;
        snapshot(a, st, "Placed " + std::to_string(a[k-1])
                 + " at index " + std::to_string(k-1));
    }
    while (i < n1) { a[k++] = L[i++]; }
    while (j < n2) { a[k++] = R[j++]; }

    std::fill(st.begin(), st.end(), BarState::NORMAL);
    for (int x = l; x <= r; ++x) st[x] = BarState::SORTED;
    snapshot(a, st, "Subarray [" + std::to_string(l) + ".."
             + std::to_string(r) + "] merged");
}

// ════════════════════════════════════════════════════════════
//  QUICK SORT
// ════════════════════════════════════════════════════════════

void SortRecorder::recordQuick(std::vector<int> arr) {
    steps.clear();
    cmp_ = swap_ = phase_ = 0;

    int n = (int)arr.size();
    totalPhases_ = (int)std::ceil(std::log2(n));

    std::vector<BarState> st(n, BarState::NORMAL);
    snapshot(arr, st, "Initial array — starting Quick Sort");

    quickSort(arr, 0, n - 1, st);

    std::fill(st.begin(), st.end(), BarState::SORTED);
    snapshot(arr, st, "Sorted! Total comparisons: " + std::to_string(cmp_)
             + "  Swaps: " + std::to_string(swap_));
}

void SortRecorder::quickSort(std::vector<int>& a, int l, int r,
                              std::vector<BarState>& st) {
    if (l >= r) {
        if (l == r) st[l] = BarState::SORTED;
        return;
    }
    int pi = partition(a, l, r, st);
    st[pi] = BarState::SORTED;
    snapshot(a, st, "Pivot " + std::to_string(a[pi])
             + " placed at index " + std::to_string(pi));
    quickSort(a, l,    pi - 1, st);
    quickSort(a, pi + 1, r,   st);
}

int SortRecorder::partition(std::vector<int>& a, int l, int r,
                             std::vector<BarState>& st) {
    ++phase_;
    int pivot = a[r];
    std::fill(st.begin() + l, st.begin() + r + 1, BarState::NORMAL);
    st[r] = BarState::PIVOT;
    snapshot(a, st, "Pivot = " + std::to_string(pivot)
             + "  partitioning [" + std::to_string(l)
             + ".." + std::to_string(r) + "]");

    int i = l - 1;
    for (int j = l; j < r; ++j) {
        ++cmp_;
        // highlight j being compared to pivot
        std::fill(st.begin() + l, st.begin() + r + 1, BarState::NORMAL);
        st[r] = BarState::PIVOT;
        if (i >= l) st[i] = BarState::MERGE_LEFT;  // left boundary
        st[j] = BarState::COMPARING;
        snapshot(a, st, "Comparing " + std::to_string(a[j])
                 + " with pivot " + std::to_string(pivot));

        if (a[j] <= pivot) {
            ++i;
            std::swap(a[i], a[j]);
            ++swap_;
            st[i] = BarState::SWAPPED;
            st[j] = BarState::SWAPPED;
            snapshot(a, st, "Swap " + std::to_string(a[i])
                     + " <-> " + std::to_string(a[j]));
        }
    }
    std::swap(a[i + 1], a[r]);
    ++swap_;
    return i + 1;
}