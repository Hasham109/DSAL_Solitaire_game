// HashMap.h - custom generic hash map using SEPARATE CHAINING
// (manual: "HashMap/Dictionary - track card positions, states (face-up or
// face-down), and pile locations ... for quick access").
//
// Layout: an array of buckets; every bucket is the head of a singly linked
// chain of (key, value) entries. Keys whose hash lands in the same bucket
// (a *collision*) simply share that bucket's chain. When the load factor
// (size / bucketCount) would exceed 0.75 the bucket array doubles and every
// entry is redistributed (rehash), keeping chains short, so insert / get /
// find / update / erase / contains are O(1) on average (O(n) worst case).
//
// The hash function is a template parameter so the tests can plug in a
// deliberately terrible hasher that sends every key to bucket 0 and prove
// that lookups, updates and deletions are still correct under collisions.
//
// Ownership: buckets and chain links are std::unique_ptr (RAII).
// Header-only because it is a class template (there is no HashMap.cpp).
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

namespace solitaire {

// Default integer hash: Knuth's multiplicative method (2^32 / golden ratio).
struct IntHash {
    std::size_t operator()(int key) const {
        return static_cast<std::size_t>(static_cast<std::uint32_t>(key) * 2654435761u);
    }
};

template <typename K, typename V, typename Hasher = IntHash>
class HashMap {
    struct Entry {
        K key;
        V value;
        std::unique_ptr<Entry> next;
        Entry(const K& k, const V& v) : key(k), value(v) {}
    };
    using Bucket = std::unique_ptr<Entry>;

public:
    explicit HashMap(std::size_t initialBuckets = 16, Hasher hasher = Hasher())
        : bucketCount_(initialBuckets == 0 ? 1 : initialBuckets), hasher_(hasher) {
        buckets_.reset(new Bucket[bucketCount_]);
    }

    ~HashMap() { clear(); }

    HashMap(const HashMap& other) : bucketCount_(other.bucketCount_), hasher_(other.hasher_) {
        buckets_.reset(new Bucket[bucketCount_]);
        other.forEach([this](const K& k, const V& v) { insert(k, v); });
    }
    HashMap& operator=(const HashMap& other) {
        if (this != &other) {
            HashMap copy(other);
            swap(copy);
        }
        return *this;
    }
    // Moves are deliberately implemented as swaps so the source stays valid.
    HashMap(HashMap&& other) : bucketCount_(1), hasher_(other.hasher_) {
        buckets_.reset(new Bucket[1]);
        swap(other);
    }
    HashMap& operator=(HashMap&& other) noexcept {
        swap(other);
        return *this;
    }

    void swap(HashMap& other) noexcept {
        std::swap(buckets_, other.buckets_);
        std::swap(bucketCount_, other.bucketCount_);
        std::swap(size_, other.size_);
        std::swap(hasher_, other.hasher_);
    }

    // ---- Core dictionary operations --------------------------------------
    // Adds a new key. Returns false (and changes nothing) if the key exists.
    bool insert(const K& key, const V& value) {
        if (findEntry(key) != nullptr) return false;
        if (static_cast<double>(size_ + 1) > kMaxLoadFactor * static_cast<double>(bucketCount_))
            rehash(bucketCount_ * 2);
        Bucket& head = buckets_[bucketOf(key)];
        std::unique_ptr<Entry> entry(new Entry(key, value));
        entry->next = std::move(head);  // prepend to the chain: O(1)
        head = std::move(entry);
        ++size_;
        return true;
    }

    // Returns the value stored for `key`; throws std::out_of_range if absent.
    const V& get(const K& key) const {
        const Entry* e = findEntry(key);
        if (e == nullptr) throw std::out_of_range("HashMap::get key not found");
        return e->value;
    }

    // Returns a pointer to the value, or nullptr if absent (never throws).
    V* find(const K& key) {
        Entry* e = findEntry(key);
        return e ? &e->value : nullptr;
    }
    const V* find(const K& key) const {
        const Entry* e = findEntry(key);
        return e ? &e->value : nullptr;
    }

    // Replaces the value of an existing key. Returns false if absent.
    bool update(const K& key, const V& value) {
        Entry* e = findEntry(key);
        if (e == nullptr) return false;
        e->value = value;
        return true;
    }

    // Insert-or-update convenience.
    void put(const K& key, const V& value) {
        if (!update(key, value)) insert(key, value);
    }

    // Removes `key`. Returns false if it was not present.
    bool erase(const K& key) {
        Bucket* link = &buckets_[bucketOf(key)];
        while (*link) {
            if ((*link)->key == key) {
                std::unique_ptr<Entry> doomed = std::move(*link);
                *link = std::move(doomed->next);  // bypass the removed entry
                --size_;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    bool contains(const K& key) const { return findEntry(key) != nullptr; }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    void clear() {
        for (std::size_t b = 0; b < bucketCount_; ++b)
            while (buckets_[b]) buckets_[b] = std::move(buckets_[b]->next);
        size_ = 0;
    }

    // Visits every (key, value) pair (bucket order, i.e. unordered).
    template <typename Fn>
    void forEach(Fn fn) const {
        for (std::size_t b = 0; b < bucketCount_; ++b)
            for (const Entry* e = buckets_[b].get(); e != nullptr; e = e->next.get()) fn(e->key, e->value);
    }

    // ---- Diagnostics (used by tests to demonstrate collision handling) ---
    std::size_t bucketCount() const { return bucketCount_; }
    double loadFactor() const { return static_cast<double>(size_) / static_cast<double>(bucketCount_); }
    std::size_t chainLength(std::size_t bucket) const {
        if (bucket >= bucketCount_) return 0;
        std::size_t n = 0;
        for (const Entry* e = buckets_[bucket].get(); e != nullptr; e = e->next.get()) ++n;
        return n;
    }
    std::size_t longestChain() const {
        std::size_t best = 0;
        for (std::size_t b = 0; b < bucketCount_; ++b)
            if (chainLength(b) > best) best = chainLength(b);
        return best;
    }
    // Entries that had to share a bucket with at least one other entry.
    std::size_t collisionCount() const {
        std::size_t c = 0;
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            const std::size_t n = chainLength(b);
            if (n > 1) c += n - 1;
        }
        return c;
    }

private:
    static constexpr double kMaxLoadFactor = 0.75;

    std::size_t bucketOf(const K& key) const { return hasher_(key) % bucketCount_; }

    Entry* findEntry(const K& key) const {
        for (Entry* e = buckets_[bucketOf(key)].get(); e != nullptr; e = e->next.get())
            if (e->key == key) return e;
        return nullptr;
    }

    // Moves every entry into a new, larger bucket array (no copying of values).
    void rehash(std::size_t newBucketCount) {
        std::unique_ptr<Bucket[]> fresh(new Bucket[newBucketCount]);
        for (std::size_t b = 0; b < bucketCount_; ++b) {
            while (buckets_[b]) {
                std::unique_ptr<Entry> e = std::move(buckets_[b]);
                buckets_[b] = std::move(e->next);
                Bucket& dest = fresh[hasher_(e->key) % newBucketCount];
                e->next = std::move(dest);
                dest = std::move(e);
            }
        }
        buckets_ = std::move(fresh);
        bucketCount_ = newBucketCount;
    }

    std::unique_ptr<Bucket[]> buckets_;
    std::size_t bucketCount_;
    std::size_t size_ = 0;
    Hasher hasher_;
};

template <typename K, typename V, typename H>
constexpr double HashMap<K, V, H>::kMaxLoadFactor;

}  // namespace solitaire

