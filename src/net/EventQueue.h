#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

// Hands items from network threads (WebSocket callbacks) to the game thread.
// Everything else in a session runs on the game thread only.
//
// The queue is bounded so a peer flooding messages can't grow it without limit
// while the game thread is busy (e.g. waiting for keyboard input).
template <typename T>
class EventQueue {
public:
    static constexpr std::size_t kCapacity = 256;

    // Adds an item unless the queue is full. Returns false if it was dropped.
    bool push(T item) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (items_.size() >= kCapacity)
                return false;
            items_.push_back(std::move(item));
        }
        ready_.notify_one();
        return true;
    }

    // Adds an item even when the queue is full. Only for the few items that must
    // not be lost, such as "the connection closed"; each connection sends at most one.
    void pushAlways(T item) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            items_.push_back(std::move(item));
        }
        ready_.notify_one();
    }

    std::optional<T> tryPop() {
        std::lock_guard<std::mutex> lock(mutex_);
        return popLocked();
    }

    // Waits until an item arrives.
    T pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        ready_.wait(lock, [this] { return !items_.empty(); });
        return *popLocked();
    }

    // Waits up to `timeout`; nullopt if nothing arrived.
    template <typename Rep, typename Period>
    std::optional<T> popFor(std::chrono::duration<Rep, Period> timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!ready_.wait_for(lock, timeout, [this] { return !items_.empty(); }))
            return std::nullopt;
        return popLocked();
    }

private:
    std::optional<T> popLocked() {
        if (items_.empty())
            return std::nullopt;
        T item = std::move(items_.front());
        items_.pop_front();
        return item;
    }

    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<T> items_;
};
