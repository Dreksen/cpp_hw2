#pragma once
#include "ThreadPool.h"

#include <vector>
#include <deque>
#include <mutex>
#include <future>
#include <atomic>
#include <limits>
#include <condition_variable>

class Dijkstra {
public:
    Dijkstra(int numVertices, int numEdges, int numThreads)
            : n(numVertices),
              m(numEdges),
              dist(numVertices + 1, INF),
              used(numVertices + 1, false),
              parent(numVertices + 1, -1),
              pool(numThreads)
    {
        g.resize(n + 1);
    }

    void addEdge(int from, int to, int weight) {
        g[from].emplace_back(to, weight);
        g[to].emplace_back(from, weight);
    }

    void run(int start, int finish) {
        dist[start] = 0;

        for (int i = 0; i < n; ++i) {
            int v = findMinVertex();
            if (v == -1) break;
            used[v] = true;
            relaxEdges(v);
        }
    }

    std::deque<int> getPath(int start, int finish) {
        std::deque<int> path;
        if (dist[finish] == INF) return {};
        for (int v = finish; v != -1; v = parent[v]) {
            path.push_front(v);
        }
        return path;
    }

private:
    const int INF = std::numeric_limits<int>::max();
    int n, m;
    std::vector<std::vector<std::pair<int, int>>> g;
    std::vector<int> dist;
    std::vector<bool> used;
    std::vector<int> parent;
    ThreadPool pool;
    std::mutex dist_mutex;

    int findMinVertex() {
        int threads = std::thread::hardware_concurrency();
        int chunk = (n + threads - 1) / threads;

        std::vector<std::promise<std::pair<int, int>>> promises(threads);
        std::vector<std::future<std::pair<int, int>>> futures;
        for (auto& p : promises) {
            futures.emplace_back(p.get_future());
        }

        for (int t = 0; t < threads; ++t) {
            int l = t * chunk + 1;
            int r = std::min(n + 1, l + chunk);
            pool.PushTask([this, l, r, &promises, t]() {
                int best_v = -1;
                int best_d = INF;
                for (int i = l; i < r; ++i) {
                    if (!used[i] && dist[i] < best_d) {
                        best_d = dist[i];
                        best_v = i;
                    }
                }
                promises[t].set_value({best_d, best_v});
            });
        }

        int res_v = -1;
        int res_d = INF;
        for (auto& f : futures) {
            auto [d, v] = f.get();
            if (v != -1 && d < res_d) {
                res_d = d;
                res_v = v;
            }
        }
        return res_v;
    }

    void relaxEdges(int v) {
        std::atomic<int> counter(0);
        std::mutex finish_mutex;
        std::condition_variable cv;
        int tasks = static_cast<int>(g[v].size());

        if (tasks == 0) return;

        for (auto [u, w] : g[v]) {
            pool.PushTask([this, v, u, w, &counter, tasks, &cv, &finish_mutex]() {
                {
                    std::lock_guard<std::mutex> lock(dist_mutex);
                    if (!used[u] && dist[v] + w < dist[u]) {
                        dist[u] = dist[v] + w;
                        parent[u] = v;
                    }
                }

                if (counter.fetch_add(1) + 1 == tasks) {
                    std::lock_guard<std::mutex> lock(finish_mutex);
                    cv.notify_one();
                }
            });
        }

        std::unique_lock<std::mutex> lock(finish_mutex);
        cv.wait(lock, [&counter, tasks]() { return counter.load() == tasks; });
    }
};
