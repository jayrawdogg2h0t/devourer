#ifndef DEVOURER_STOPPABLE_THREAD_H
#define DEVOURER_STOPPABLE_THREAD_H

#include <atomic>
#include <memory>
#include <thread>
#include <utility>

namespace devourer {

class stop_token {
 public:
  stop_token() : stopped_(std::make_shared<std::atomic<bool>>(false)) {}

  bool stop_requested() const noexcept {
    return stopped_ && stopped_->load(std::memory_order_acquire);
  }

 private:
  friend class stoppable_thread;

  explicit stop_token(std::shared_ptr<std::atomic<bool>> stopped)
      : stopped_(std::move(stopped)) {}

  void request_stop() const noexcept {
    if (stopped_)
      stopped_->store(true, std::memory_order_release);
  }

  std::shared_ptr<std::atomic<bool>> stopped_;
};

class stoppable_thread {
 public:
  stoppable_thread() = default;

  template <class Function>
  explicit stoppable_thread(Function function) {
    stop_token token = token_;
    thread_ = std::thread([function, token]() mutable { function(token); });
  }

  ~stoppable_thread() {
    request_stop();
    if (thread_.joinable())
      thread_.join();
  }

  stoppable_thread(const stoppable_thread &) = delete;
  stoppable_thread &operator=(const stoppable_thread &) = delete;

  stoppable_thread(stoppable_thread &&other) noexcept
      : token_(std::move(other.token_)), thread_(std::move(other.thread_)) {}

  stoppable_thread &operator=(stoppable_thread &&other) noexcept {
    if (this != &other) {
      request_stop();
      if (thread_.joinable())
        thread_.join();
      token_ = std::move(other.token_);
      thread_ = std::move(other.thread_);
    }
    return *this;
  }

  bool joinable() const noexcept { return thread_.joinable(); }

  void join() { thread_.join(); }

  void request_stop() const noexcept { token_.request_stop(); }

 private:
  stop_token token_;
  std::thread thread_;
};

}

#endif
