#ifndef SORTING_H
#define SORTING_H

#include <vector>

// =============================================================
//  Merge Sort
//  Time  : O(n log n) in every case
//  Space : O(n) extra for the temporary halves
//  Stable: items that compare equal keep their original order.
//
//  comesBefore(a, b) returns true when a must be placed before b.
//  Passing a different function lets us sort the same data by
//  expiry, quantity, name, ...
//
//  Used for: sorting the pantry, ranking donors, and putting the
//  closest donor first when matching food to a request.
// =============================================================

template <typename T>
void mergeHalves(std::vector<T>& arr, int left, int mid, int right,
                 bool (*comesBefore)(const T&, const T&)) {
    std::vector<T> leftPart(arr.begin() + left, arr.begin() + mid + 1);
    std::vector<T> rightPart(arr.begin() + mid + 1, arr.begin() + right + 1);

    int i = 0, j = 0, k = left;
    int leftSize = (int)leftPart.size();
    int rightSize = (int)rightPart.size();

    while (i < leftSize && j < rightSize) {
        // Take from the right half only if it strictly comes first.
        // This is what keeps merge sort stable.
        if (comesBefore(rightPart[j], leftPart[i])) {
            arr[k++] = rightPart[j++];
        } else {
            arr[k++] = leftPart[i++];
        }
    }
    while (i < leftSize) arr[k++] = leftPart[i++];
    while (j < rightSize) arr[k++] = rightPart[j++];
}

template <typename T>
void mergeSort(std::vector<T>& arr, int left, int right,
               bool (*comesBefore)(const T&, const T&)) {
    if (left >= right) return;            // 0 or 1 element: already sorted
    int mid = left + (right - left) / 2;
    mergeSort(arr, left, mid, comesBefore);
    mergeSort(arr, mid + 1, right, comesBefore);
    mergeHalves(arr, left, mid, right, comesBefore);
}

// Convenience wrapper: sort the whole vector
template <typename T>
void sortItems(std::vector<T>& arr, bool (*comesBefore)(const T&, const T&)) {
    if (arr.size() > 1) mergeSort(arr, 0, (int)arr.size() - 1, comesBefore);
}

#endif
