#pragma once
#include <atomic>
#include <thread>

class SpinLock {
private:
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        while (flag.test_and_set(std::memory_order_acquire)) {
            std::this_thread::yield();
        }
    }

    void unlock() {
        flag.clear(std::memory_order_release);
    }
};

class SharedMutex {
private:
    SpinLock lock_;
    std::atomic<int> readers_cnt = ATOMIC_VAR_INIT(0);
    std::atomic<bool> has_writer = ATOMIC_VAR_INIT(false);

public:
    SharedMutex() = default;

    void lock() {
        while (true) {
            lock_.lock();
            if (!has_writer.load(std::memory_order_relaxed) && readers_cnt.load(std::memory_order_relaxed) == 0) {
                has_writer.store(true, std::memory_order_relaxed);
                lock_.unlock();
                return;
            }
            lock_.unlock();
            std::this_thread::yield();
        }
    }

    void unlock() {
        lock_.lock();
        has_writer.store(false, std::memory_order_relaxed);
        lock_.unlock();
    }

    void lock_shared() {
        while (true) {
            lock_.lock();
            if (!has_writer.load(std::memory_order_relaxed)) {
                readers_cnt.fetch_add(1, std::memory_order_relaxed);
                lock_.unlock();
                return;
            }
            lock_.unlock();
            std::this_thread::yield();
        }
    }

    void unlock_shared() {
        lock_.lock();
        readers_cnt.fetch_sub(1, std::memory_order_relaxed);
        lock_.unlock();
    }
};
