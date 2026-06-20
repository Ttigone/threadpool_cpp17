// threadpool_cpp17.cpp: 定义应用程序的入口点。
//

#include "threadpool_cpp17.h"
#include <vector>
#include <mutex>
#include <functional>
#include <iostream>
#include <queue>
#include <chrono>
#include <utility>

using namespace std::chrono_literals;

class ThreadPool {
 public:
  ThreadPool(size_t num_threads) : stop_(false) {
    for (size_t i = 0; i < num_threads; ++i) {
      workers_.emplace_back([this] {
        while (true) {
          {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
            if (stop_ && tasks_.empty()) {
              return;
            }
            auto task = std::move(tasks_.front());
            tasks_.pop();
            lock.unlock();
            task();
          }
        }
      });
    }
  }

  ~ThreadPool() {
    {
      std::lock_guard<std::mutex> lock(queue_mutex_);
      stop_ = true;
    }
    condition_.notify_all();
    for (std::thread& worker : workers_) {
      worker.join();
    }
  }

  template <class F>
  void enqueue(F&& task) {
    {
      std::unique_lock<std::mutex> lock(queue_mutex_);
      tasks_.emplace(std::forward<F>(task));
      lock.unlock();
      condition_.notify_one();
    }
  }

 private:
  bool stop_;
  std::condition_variable condition_;
  std::vector<std::thread> workers_;
  std::mutex queue_mutex_;
  std::queue<std::function<void()>> tasks_;
};

int main() {
  std::cout << "Hello CMake." << std::endl;

  std::cout << "ThreadPool test." << std::endl;
  ThreadPool pool(4);
  for (int i = 0; i < 4; ++i) {
    pool.enqueue([i] {
      std::cout << "Task " << i << " is running in thread "
                << std::this_thread::get_id() << std::endl;
      std::this_thread::sleep_for(1s);
    });
  }

  return 0;
}
