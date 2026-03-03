#include <thread>
#include <mutex>
#include <vector>
#include <queue>
#include <functional>
#include <condition_variable>
#include <atomic>
#include <stdexcept>
#include <cassert>
#include <iostream>
#include <chrono>


using namespace std;

class ThreadPool {
private:
    queue<function<void()>> q;
    vector<thread> threads;
    mutable mutex _mut;
    condition_variable _cv;
    bool stop;
public:
    explicit ThreadPool(size_t threadCount)
            : stop(false) {
        for (size_t i = 0; i < threadCount; ++i) {
            threads.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(_mut);
                        _cv.wait(lock, [this] { return stop || !q.empty(); });
                        if (stop && q.empty()) return;
                        task = std::move(q.front());
                        q.pop();
                    }
                    task();
                }
            });
        }
    }

//    void PushTask(const std::function<void()>& task) {
//        lock_guard <mutex> lock(_mut);
//        if (stop) {
//            throw runtime_error("already has terminated");
//        }
//        q.push(task);
//    }
    void PushTask(const std::function<void()> &task) {
        {
            lock_guard<mutex> lock(_mut);
            if (stop) {
                throw runtime_error("already has terminated");
            }
            q.push(task);
        }
        _cv.notify_one();
    }


    void Terminate(bool wait) {
        {
            lock_guard<mutex> lock(_mut);
            stop = true;
            if (!wait) {
                while (!q.empty())
                    q.pop();
            }
        }
        _cv.notify_all();

        for (auto &thread: threads) {
            thread.join();
        }
    }


    bool IsActive() const {
        lock_guard<mutex> lock(_mut);
        return !stop;
    }

    size_t QueueSize() const {
        lock_guard<mutex> lock(_mut);
        return q.size();
    }
};