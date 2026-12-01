// Queue.h - custom generic FIFO queue (manual: "Queue (FIFO) - manage the
// stockpile (draw pile) where cards are drawn one or three at a time").
//
// Implementation: a singly linked chain of nodes. `head_` (the front) owns
// the first node through std::unique_ptr and every node owns its successor;
// `tail_` is a non-owning pointer to the last node so enqueue is O(1).
// enqueue / dequeue / front / size / empty are all O(1).
//
// Header-only because it is a class template (there is no Queue.cpp).
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

namespace solitaire {

template <typename T>
class Queue {
    struct Node {
        T value;
        std::unique_ptr<Node> next;
        explicit Node(const T& v) : value(v) {}
    };

public:
    Queue() = default;
    ~Queue() { clear(); }  // iterative clear avoids deep recursive destruction

    Queue(const Queue& other) {
        for (const Node* n = other.head_.get(); n != nullptr; n = n->next.get()) enqueue(n->value);
    }
    Queue(Queue&& other) noexcept { swap(other); }
    Queue& operator=(const Queue& other) {
        if (this != &other) {
            Queue copy(other);
            swap(copy);
        }
        return *this;
    }
    Queue& operator=(Queue&& other) noexcept {
        swap(other);
        return *this;
    }

    void swap(Queue& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    // ---- Core FIFO operations -------------------------------------------
    void enqueue(const T& value) {
        std::unique_ptr<Node> node(new Node(value));
        Node* raw = node.get();
        if (tail_ == nullptr) {
            head_ = std::move(node);
        } else {
            tail_->next = std::move(node);
        }
        tail_ = raw;
        ++size_;
    }

    // Removes and returns the front element. Throws std::out_of_range if empty.
    T dequeue() {
        if (!head_) throw std::out_of_range("Queue::dequeue on empty queue");
        T value = std::move(head_->value);
        head_ = std::move(head_->next);  // old head node is freed here
        if (!head_) tail_ = nullptr;
        --size_;
        return value;
    }

    const T& front() const {
        if (!head_) throw std::out_of_range("Queue::front on empty queue");
        return head_->value;
    }

    bool empty() const { return size_ == 0; }
    bool isEmpty() const { return empty(); }
    std::size_t size() const { return size_; }

    void clear() {
        while (head_) head_ = std::move(head_->next);
        tail_ = nullptr;
        size_ = 0;
    }

    // Read-only front-to-back traversal: fn(value, index). Used to report the
    // stock contents to the card-location index; it never reorders cards.
    template <typename Fn>
    void forEach(Fn fn) const {
        std::size_t i = 0;
        for (const Node* n = head_.get(); n != nullptr; n = n->next.get()) fn(n->value, i++);
    }

private:
    std::unique_ptr<Node> head_;
    Node* tail_ = nullptr;  // non-owning
    std::size_t size_ = 0;
};

}  // namespace solitaire

