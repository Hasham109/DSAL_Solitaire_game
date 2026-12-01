// LinkedList.h - custom generic doubly linked list (manual: "Linked List -
// represent tableau piles for easy manipulation of cards").
//
// Why a linked list for the tableau? Moving a run of face-up cards (e.g.
// 9H-8S-7D) to another column is a *splice*: the run is cut off the end of
// the source list and attached to the end of the destination list by
// relinking pointers. No card is copied and the run keeps its order.
//
// Ownership: each node owns its successor via std::unique_ptr (`head_` owns
// the first node); `prev` and `tail_` are non-owning raw pointers. Memory
// is therefore released automatically and can never be freed twice.
//
// Operations: insert, remove, find, traverse, size, clear, plus pushBack,
// popBack, back, at, splitFrom (cut) and append (splice).
//
// Header-only because it is a class template (there is no LinkedList.cpp).
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

namespace solitaire {

template <typename T>
class LinkedList {
    struct Node {
        T value;
        std::unique_ptr<Node> next;  // owning
        Node* prev = nullptr;        // non-owning
        explicit Node(const T& v) : value(v) {}
    };

public:
    static const long long npos = -1;  // "not found" result of find()

    LinkedList() = default;
    ~LinkedList() { clear(); }  // iterative: no deep recursion on long lists

    LinkedList(const LinkedList& other) {
        for (const Node* n = other.head_.get(); n != nullptr; n = n->next.get()) pushBack(n->value);
    }
    LinkedList(LinkedList&& other) noexcept { swap(other); }
    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            LinkedList copy(other);
            swap(copy);
        }
        return *this;
    }
    LinkedList& operator=(LinkedList&& other) noexcept {
        swap(other);
        return *this;
    }

    void swap(LinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    // ---- Insertion --------------------------------------------------------
    void pushBack(const T& value) { insert(size_, value); }
    void pushFront(const T& value) { insert(0, value); }

    // Inserts `value` so it ends up at position `index` (0 = head,
    // size() = append). O(n) to reach the position, O(1) to link.
    void insert(std::size_t index, const T& value) {
        if (index > size_) throw std::out_of_range("LinkedList::insert index out of range");
        std::unique_ptr<Node> node(new Node(value));
        Node* raw = node.get();
        if (index == size_) {  // append (also covers the empty list)
            raw->prev = tail_;
            if (tail_) tail_->next = std::move(node); else head_ = std::move(node);
            tail_ = raw;
        } else {
            Node* at = nodeAt(index);
            raw->prev = at->prev;
            // The owner of `at` is either head_ or at->prev->next.
            std::unique_ptr<Node>& owner = at->prev ? at->prev->next : head_;
            raw->next = std::move(owner);
            at->prev = raw;
            owner = std::move(node);
        }
        ++size_;
    }

    // ---- Removal ----------------------------------------------------------
    // Removes the element at `index` and returns it. O(n) to reach it.
    T remove(std::size_t index) {
        if (index >= size_) throw std::out_of_range("LinkedList::remove index out of range");
        Node* target = nodeAt(index);
        T value = std::move(target->value);
        std::unique_ptr<Node>& owner = target->prev ? target->prev->next : head_;
        std::unique_ptr<Node> doomed = std::move(owner);  // take ownership of target
        if (doomed->next) doomed->next->prev = doomed->prev;
        else tail_ = doomed->prev;
        owner = std::move(doomed->next);
        --size_;
        return value;  // `doomed` (the node) is freed here
    }

    T popBack() {
        if (size_ == 0) throw std::out_of_range("LinkedList::popBack on empty list");
        return remove(size_ - 1);
    }

    void clear() {
        while (head_) head_ = std::move(head_->next);
        tail_ = nullptr;
        size_ = 0;
    }

    // ---- Search -----------------------------------------------------------
    // Index of the first element for which pred(element) is true, or npos.
    template <typename Pred>
    long long find(Pred pred) const {
        long long i = 0;
        for (const Node* n = head_.get(); n != nullptr; n = n->next.get(), ++i)
            if (pred(n->value)) return i;
        return npos;
    }

    // ---- Traversal / access ----------------------------------------------
    // Calls fn(value, index) for each element from head (bottom) to tail (top).
    template <typename Fn>
    void traverse(Fn fn) const {
        std::size_t i = 0;
        for (const Node* n = head_.get(); n != nullptr; n = n->next.get()) fn(n->value, i++);
    }

    const T& at(std::size_t index) const {
        if (index >= size_) throw std::out_of_range("LinkedList::at index out of range");
        return nodeAt(index)->value;
    }
    T& at(std::size_t index) {
        if (index >= size_) throw std::out_of_range("LinkedList::at index out of range");
        return nodeAt(index)->value;
    }

    const T& back() const {
        if (!tail_) throw std::out_of_range("LinkedList::back on empty list");
        return tail_->value;
    }
    T& back() {
        if (!tail_) throw std::out_of_range("LinkedList::back on empty list");
        return tail_->value;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    bool isEmpty() const { return empty(); }

    // ---- Sequence operations (moving tableau runs) ------------------------
    // Cuts off elements [index, size) and returns them as a new list in the
    // same order. O(n) to find the cut point, O(1) to relink.
    LinkedList splitFrom(std::size_t index) {
        if (index > size_) throw std::out_of_range("LinkedList::splitFrom index out of range");
        LinkedList part;
        if (index == size_) return part;
        Node* cut = nodeAt(index);
        Node* newTail = cut->prev;
        std::unique_ptr<Node>& owner = newTail ? newTail->next : head_;
        part.head_ = std::move(owner);  // owner becomes null => this list ends at newTail
        part.tail_ = tail_;
        part.size_ = size_ - index;
        cut->prev = nullptr;
        tail_ = newTail;
        size_ = index;
        return part;
    }

    // Moves every node of `other` onto the end of this list in O(1);
    // `other` is left empty.
    void append(LinkedList&& other) {
        if (&other == this || !other.head_) return;
        other.head_->prev = tail_;
        Node* otherTail = other.tail_;
        if (tail_) tail_->next = std::move(other.head_); else head_ = std::move(other.head_);
        tail_ = otherTail;
        size_ += other.size_;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

private:
    Node* nodeAt(std::size_t index) const {
        // Walk from whichever end is closer.
        if (index < size_ / 2) {
            Node* n = head_.get();
            for (std::size_t i = 0; i < index; ++i) n = n->next.get();
            return n;
        }
        Node* n = tail_;
        for (std::size_t i = size_ - 1; i > index; --i) n = n->prev;
        return n;
    }

    std::unique_ptr<Node> head_;
    Node* tail_ = nullptr;  // non-owning
    std::size_t size_ = 0;
};

template <typename T>
const long long LinkedList<T>::npos;

}  // namespace solitaire

