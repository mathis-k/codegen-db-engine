// ---------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------
#ifndef IMLAB_INFRA_HASH_TABLE_H_
#define IMLAB_INFRA_HASH_TABLE_H_
//---------------------------------------------------------------------------
#include "imlab/infra/Bits.h"
#include "imlab/infra/Hash.h"
#include <iterator>
#include <atomic>
#include <memory>
#include <optional>
#include <utility>
#include <vector>
#include <tbb/parallel_for.h>
#include <tbb/enumerable_thread_specific.h>

//---------------------------------------------------------------------------
template<typename... T>
struct IsKey : std::false_type {
};

template<typename... T>
struct IsKey<Key<T...> > : std::true_type {
};

//---------------------------------------------------------------------------
template<typename T>
struct Tester;

//---------------------------------------------------------------------------
template<typename KeyT, typename ValueT>
class LazyMultiMap {
    // Check key type
    static_assert(IsKey<KeyT>::value, "The key of LazyMultiMap must be a Key<T>");

protected:
    // Entry in the hash table
    struct Entry {
        // Pointer to the next element in the collision list
        Entry *next;
        // Key of the hash table entry
        KeyT key;
        // Value of the hash table entry
        ValueT value;

        // Constructor
        Entry() : next(nullptr), key(), value() {
        }
        Entry(KeyT key, ValueT value)
            : next(nullptr), key(key), value(value) {
        }
    };

    // EqualRangeIterator for the hash table
    class EqualRangeIterator {
    public:
        using iterator_category = std::forward_iterator_tag;

        // Default constructor
        EqualRangeIterator() : ptr_(nullptr), key_(std::nullopt) {
        }

        // Constructor
        explicit EqualRangeIterator(Entry *ptr, KeyT key) : ptr_(ptr), key_(key) {
        }

        // Destructor
        ~EqualRangeIterator() = default;

        // Postfix increment
        EqualRangeIterator operator++(int) {
            EqualRangeIterator temp = *this;
            ++(*this);
            return temp;
        }

        // Prefix increment
        EqualRangeIterator &operator++() {
            if (ptr_ && key_.has_value()) {
                ptr_ = ptr_->next;
                while (ptr_ && ptr_->key != key_.value()) {
                    ptr_ = ptr_->next;
                }
            }
            return *this;
        }

        // Reference
        Entry &operator*() { return *ptr_; }
        // Pointer
        Entry *operator->() { return ptr_; }
        // Equality
        bool operator==(const EqualRangeIterator &other) const { return ptr_ == other.ptr_; }
        // Inequality
        bool operator!=(const EqualRangeIterator &other) const { return ptr_ != other.ptr_; }

    protected:
        // Entry pointer
        Entry *ptr_;
        // Key that is being searched for
        std::optional<KeyT> key_;
    };

public:
    // End of the equal range
    EqualRangeIterator end() { return EqualRangeIterator(); }

    // Insert an element into the hash table
    //  * Gather all entries with insert and build the hash table with finalize.
    void insert(const KeyT &key, const ValueT &value) {
        local_entries_.local().emplace_back(key, value);
    }

    // Finalize the hash table
    //  * Get the next power of two, which is larger than the number of entries (include/imlab/infra/bits.h).
    //  * Resize the hash table to that size.
    //  * For each entry in entries_, calculate the hash and prepend it to the collision list in the hash table.
    void finalize() {
        std::vector<std::vector<Entry>*> local_entries_vectors;
        local_entries_.combine_each([&](std::vector<Entry> &local) {
            if (!local.empty()) {
                local_entries_vectors.push_back(&local);
            }
        });

        if (local_entries_vectors.empty()) {
            return;
        }

        std::vector<size_t> histogram(local_entries_vectors.size() + 1, 0);
        for (size_t i = 0; i < local_entries_vectors.size(); ++i) {
            histogram[i+1] = histogram[i] + local_entries_vectors[i]->size();
        }

        size_t entries_size = histogram.back();
        entries_.resize(entries_size);

        tbb::parallel_for(static_cast<size_t>(0), local_entries_vectors.size(),
                      [&](size_t i) {
                          size_t offset = histogram[i];
                          std::vector<Entry> &local = *local_entries_vectors[i];
                          std::move(local.begin(), local.end(),
                                   entries_.begin() + offset);
                          local.clear();
                      });

        uint32_t size = imlab::NextPow2_32(entries_.size());
        if (size == 0) size = 1;

        hash_table_ = std::make_unique<std::atomic<Entry *>[]>(size);
        hash_table_mask_ = size - 1;

        tbb::parallel_for(static_cast<uint32_t>(0), size, [&](uint32_t i) {
            hash_table_[i].store(nullptr, std::memory_order_release);
        });

        tbb::parallel_for(tbb::blocked_range<size_t>(0, entries_.size()),
                          [this](const tbb::blocked_range<size_t> &r) {
                              for (size_t i = r.begin(); i != r.end(); ++i) {
                                  Entry *entry = &entries_[i];

                                  uint32_t index = entry->key.Hash() & hash_table_mask_;
                                  Entry *expected = hash_table_[index].load(std::memory_order_acquire);
                                  do {
                                      entry->next = expected;
                                  } while (!hash_table_[index].compare_exchange_weak(
                                      expected,
                                      entry,
                                      std::memory_order_release,
                                      std::memory_order_acquire
                                  ));
                              }
                          });
    }

    // To find an element, calculate the hash (Key::Hash), and search this list until you reach a nullptr;
    std::pair<EqualRangeIterator, EqualRangeIterator> equal_range(KeyT key) {
        if (!hash_table_) {
            return {EqualRangeIterator(), EqualRangeIterator()};
        }

        uint32_t index = key.Hash() & hash_table_mask_;

        Entry *entry = hash_table_[index].load(std::memory_order_acquire);

        while (entry && entry->key != key) {
            entry = entry->next;
        }
        return {EqualRangeIterator(entry, key), EqualRangeIterator()};
    }

protected:
    // Entries of the hash table.
    std::vector<Entry> entries_;

    // Thread-local storage for lock-free inserts during build phase
    tbb::enumerable_thread_specific<std::vector<Entry> > local_entries_;

    // The hash table.
    // Use the next_ pointers in the entries to store the collision list of the hash table.
    //
    //      hash_table_     entries_
    //      +---+           +---+
    //      | * | --------> | x | --+
    //      | 0 |           |   |   |
    //      | 0 |           |   |   |
    //      | 0 |           | z | <-+
    //      +---+           +---+
    //
    std::unique_ptr<std::atomic<Entry *>[]> hash_table_;

    // The hash table mask.
    uint32_t hash_table_mask_ = 0;
};

//---------------------------------------------------------------------------
#endif // IMLAB_INFRA_HASH_TABLE_H_
//---------------------------------------------------------------------------
