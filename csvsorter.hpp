#pragma once
#include <vector>
#include <thread>
#include <algorithm>

template <typename T>
class CsvParallelMergeSort {
private:
    std::vector<T>* data;

public:
    CsvParallelMergeSort(std::vector<T>* data) : data(data) {}

    void recursivesort(int left, int right) {
        const int threshold = 125000; 

        if (right - left < threshold) {
            std::sort(data->begin() + left, data->begin() + right + 1);
            return;
        }

        if (left >= right) return;
        int mid = left + (right - left) / 2;

        std::thread thread_1([this, left, mid] { this->recursivesort(left, mid); });
        std::thread thread_2([this, mid, right] { this->recursivesort(mid + 1, right); });
        thread_1.join();
        thread_2.join();

        std::vector<T> result;
        result.reserve(right - left + 1);
        int i = left;
        int j = mid + 1;

        while (i <= mid && j <= right) {
            if ((*data)[i] <= (*data)[j]) {
                result.push_back((*data)[i++]);
            } else {
                result.push_back((*data)[j++]);
            }
        }
        while (i <= mid) result.push_back((*data)[i++]);
        while (j <= right) result.push_back((*data)[j++]);

        for (size_t k = 0; k < result.size(); k++) {
            (*data)[left + k] = result[k];
        }
    }

    void sorting() {
        if (data->empty()) return;
        recursivesort(0, data->size() - 1);
    }
};