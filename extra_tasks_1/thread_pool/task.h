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

/*
 * Требуется написать класс ThreadPool, реализующий пул потоков, которые выполняют задачи из общей очереди.
 * С помощью метода PushTask можно положить новую задачу в очередь
 * С помощью метода Terminate можно завершить работу пула потоков.
 * Если в метод Terminate передать флаг wait = true,
 *  то пул подождет, пока потоки разберут все оставшиеся задачи в очереди, и только после этого завершит работу потоков.
 * Если передать wait = false, то все невыполненные на момент вызова Terminate задачи, которые остались в очереди,
 *  никогда не будут выполнены.
 * После вызова Terminate в поток нельзя добавить новые задачи.
 * Метод IsActive позволяет узнать, работает ли пул потоков. Т.е. можно ли подать ему на выполнение новые задачи.
 * Метод GetQueueSize позволяет узнать, сколько задач на данный момент ожидают своей очереди на выполнение.
 * При создании нового объекта ThreadPool в аргументах конструктора указывается количество потоков в пуле. Эти потоки
 *  сразу создаются конструктором.
 * Задачей может являться любой callable-объект, обернутый в std::function<void()>.
 */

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
    void PushTask(const std::function<void()>& task) {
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
                while(!q.empty())
                    q.pop();
            }
        }
        _cv.notify_all();

        for (auto& thread : threads) {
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