#include <mutex>
#include <condition_variable>
#include <optional>
#include <chrono>

class TimeOut : public std::exception {
public:
    const char* what() const noexcept override {
        return "Timeout";
    }
};

template<typename T>
class UnbufferedChannel {
private:
    std::mutex mutex_;
    std::condition_variable cv_put, cv_get, cv_end;
    std::optional<T> data_;

public:
    void Put(const T& data) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_put.wait(lock, [this] {return !data_.has_value();});
        data_ = data;
        cv_get.notify_one();
        cv_end.wait(lock);
    }

    T Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(0)) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (cv_get.wait_for(lock, timeout, [this] {return data_.has_value();})) {
            T res = data_.value();
            data_.reset();
            cv_end.notify_one();
            cv_put.notify_one();
            return res;
        } else {
            throw TimeOut();
        }
    }
};

