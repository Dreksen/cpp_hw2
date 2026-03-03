#include "task.h"
#include "stdexcept"
#include <thread>
#include <vector>

using namespace std;

bool isPrime(uint64_t n) {
    if (n <= 1) {
        return false;
    }
    for (uint64_t i = 2; i * i <= n; i++) {
        if (n % i == 0) {
            return false;
        }
    }
    return true;
}

bool PrimeNumbersSet::IsPrime(uint64_t number) const {
    std::lock_guard<std::mutex> lock(set_mutex_);
    return (primes_.find(number) != primes_.end());
}

uint64_t PrimeNumbersSet::GetNextPrime(uint64_t number) const {
    std::lock_guard<std::mutex> lock(set_mutex_);
    auto it = primes_.upper_bound(number);
    if (it == primes_.end()) {
        throw std::invalid_argument(" nextFailed ");
    }
    return *it;
}

/*
 * Найти простые числа в диапазоне [from, to) и добавить в множество
 * Во время работы этой функции нужно вести учет времени, затраченного на ожидание лока мюьтекса,
 * а также времени, проведенного в секции кода под локом
 */

std::mutex mtx_founded;
void sumInSegment(pair<uint64_t , uint64_t> segment, vector<uint64_t> &founded) {
    for (uint64_t i = segment.first; i < segment.second; i++) {
        if (isPrime(i)) {
            std::lock_guard<std::mutex> lock(mtx_founded);
            founded.emplace_back(i);
        }
    }
}

void PrimeNumbersSet::AddPrimesInRange(uint64_t from, uint64_t to) {
    pair<uint64_t , uint64_t> segment;
    for (uint64_t i = from; i < to; i += 7777) {
        vector<uint64_t> founded;
        if (i + 7777 > to) {
            segment = {i, to};
        } else {
            segment = {i, i + 7777};
        }
        for (uint64_t j = segment.first; j < segment.second; j++) {
            if (isPrime(j)) {
                founded.push_back(j);
            }
        }

        auto wait_mutex = chrono::high_resolution_clock::now();
        set_mutex_.lock();
        nanoseconds_waiting_mutex_.fetch_add(chrono::duration_cast<chrono::nanoseconds>(
                chrono::high_resolution_clock::now() - wait_mutex).count());
        auto lock_mutex = chrono::high_resolution_clock::now();

        for (auto& el : founded) {
            primes_.insert(el);
        }

        set_mutex_.unlock();
        nanoseconds_under_mutex_.fetch_add(chrono::duration_cast<chrono::nanoseconds>(
                chrono::high_resolution_clock::now() - lock_mutex).count());
    }



}

// Посчитать количество простых чисел в диапазоне [from, to)
size_t PrimeNumbersSet::GetPrimesCountInRange(uint64_t from, uint64_t to) const {
    std::lock_guard<std::mutex> lock(set_mutex_);
    auto iterFrom = primes_.lower_bound(from), iterTo = primes_.lower_bound(to);
    return distance(iterFrom, iterTo);
}

// Получить наибольшее простое число из множества
uint64_t PrimeNumbersSet::GetMaxPrimeNumber() const {
    std::lock_guard<std::mutex> lock(set_mutex_);
    auto it = primes_.end();
    if (it == primes_.begin()) {
        throw "GetMaxFailed";
    }
    it--;
    return *(it);
}

// Получить суммарное время, проведенное в ожидании лока мьютекса во время работы функции AddPrimesInRange
std::chrono::nanoseconds PrimeNumbersSet::GetTotalTimeWaitingForMutex() const {
    return chrono::nanoseconds(nanoseconds_waiting_mutex_);
}

// Получить суммарное время, проведенное в коде под локом во время работы функции AddPrimesInRange
std::chrono::nanoseconds PrimeNumbersSet::GetTotalTimeUnderMutex() const {
    return chrono::nanoseconds(nanoseconds_under_mutex_);
}

