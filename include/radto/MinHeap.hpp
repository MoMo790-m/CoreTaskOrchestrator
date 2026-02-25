#pragma once

#include <stdexcept>
#include <utility>
#include <vector>

namespace radto {

// Simple binary min-heap with customizable comparator.
// Comparator must implement bool operator()(const T&, const T&)
// and return true if lhs has higher priority than rhs.

template<typename T, typename Compare>
class MinHeap {
public:
    explicit MinHeap(Compare comp) : comp_(comp) {}

    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }

    void push(const T& value) {
        data_.push_back(value);
        siftUp(data_.size() - 1);
    }

    const T& top() const {
        if (data_.empty()) {
            throw std::runtime_error("MinHeap::top on empty heap");
        }
        return data_.front();
    }

    void pop() {
        if (data_.empty()) {
            throw std::runtime_error("MinHeap::pop on empty heap");
        }
        std::swap(data_.front(), data_.back());
        data_.pop_back();
        if (!data_.empty()) {
            siftDown(0);
        }
    }

private:
    std::vector<T> data_;
    Compare comp_;

    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t p = (i - 1) / 2;
            if (!comp_(data_[i], data_[p])) break;
            std::swap(data_[i], data_[p]);
            i = p;
        }
    }

    void siftDown(std::size_t i) {
        std::size_t n = data_.size();
        while (true) {
            std::size_t l = 2 * i + 1;
            std::size_t r = 2 * i + 2;
            std::size_t smallest = i;
            if (l < n && comp_(data_[l], data_[smallest])) smallest = l;
            if (r < n && comp_(data_[r], data_[smallest])) smallest = r;
            if (smallest == i) break;
            std::swap(data_[i], data_[smallest]);
            i = smallest;
        }
    }
};

} // namespace radto

