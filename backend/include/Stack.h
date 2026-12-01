// Stack.h - custom generic LIFO stack (manual: "Stack (LIFO)").
//
// Implementation: a contiguous dynamic array owned by std::unique_ptr<T[]>.
// When the array is full its capacity doubles, so push is amortised O(1);
// pop/top/size/empty are O(1). Memory is released automatically (RAII).
//
// Used by the game for: foundation piles, the waste pile, and the undo and
// redo histories (Stack<Move>).
//
// Class templates must be fully visible where they are used, so the whole
// implementation is in this header (there is intentionally no Stack.cpp).
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

namespace solitaire {

template <typename T>
class Stack {
public:
    Stack() = default;

    Stack(const Stack& other) { copyFrom(other); }
    Stack(Stack&& other) noexcept { swap(other); }
    Stack& operator=(const Stack& other) {
        if (this != &other) {
            Stack copy(other);
            swap(copy);
        }
        return *this;
    }
    Stack& operator=(Stack&& other) noexcept {
        swap(other);
        return *this;
    }

    void swap(Stack& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    // ---- Core LIFO operations -------------------------------------------
    void push(const T& value) {
        if (size_ == capacity_) grow(capacity_ == 0 ? 8 : capacity_ * 2);
        data_[size_++] = value;
    }

    // Removes and returns the top element. Throws std::out_of_range if empty.
    T pop() {
        if (size_ == 0) throw std::out_of_range("Stack::pop on empty stack");
        --size_;
        T value = std::move(data_[size_]);
        data_[size_] = T();  // drop anything the vacated slot still holds
        return value;
    }

    const T& top() const {
        if (size_ == 0) throw std::out_of_range("Stack::top on empty stack");
        return data_[size_ - 1];
    }
    T& top() {
        if (size_ == 0) throw std::out_of_range("Stack::top on empty stack");
        return data_[size_ - 1];
    }
    const T& peek() const { return top(); }  // alias used in the prompt/manual wording

    bool empty() const { return size_ == 0; }
    bool isEmpty() const { return empty(); }
    std::size_t size() const { return size_; }

    void clear() {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = T();
        size_ = 0;
    }

    // ---- Read-only inspection (for rendering a pile bottom->top) -------
    // Index 0 is the BOTTOM of the stack, size()-1 is the TOP. This never
    // changes the order of elements, so the structure stays a stack.
    const T& at(std::size_t index) const {
        if (index >= size_) throw std::out_of_range("Stack::at index out of range");
        return data_[index];
    }

private:
    void grow(std::size_t newCapacity) {
        std::unique_ptr<T[]> fresh(new T[newCapacity]);
        for (std::size_t i = 0; i < size_; ++i) fresh[i] = std::move(data_[i]);
        data_ = std::move(fresh);
        capacity_ = newCapacity;
    }

    void copyFrom(const Stack& other) {
        if (other.size_ == 0) return;
        grow(other.size_);
        for (std::size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
        size_ = other.size_;
    }

    std::unique_ptr<T[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

}  // namespace solitaire

