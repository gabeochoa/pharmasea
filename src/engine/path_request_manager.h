
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <vector>

#include "../entities/entity.h"
#include "atomic_queue.h"
#include "singleton.h"

struct PathRequestManager {
    using OnCompleteFn = std::function<void(const std::deque<vec2>&)>;

    struct PathRequest {
        int entity_id;
        vec2 start;
        vec2 end;
        OnCompleteFn onComplete;
    };

    struct PathResponse {
        int entity_id;
        std::deque<vec2> path;
        OnCompleteFn onComplete;
    };

    std::vector<vec2> entities_storage_;
    std::mutex entities_mutex_;
    AtomicQueue<PathRequest> request_queue;

    static void enqueue_request(const PathRequest& request);

    static void process_responses(
        const std::vector<std::shared_ptr<Entity>>& entities);
    static void stop();

    //////////////
    //////////////
    //////////////

    AtomicQueue<PathResponse> response_queue;
    std::atomic<bool> running{false};
    std::mutex wake_mutex_;
    std::condition_variable wake_cv_;

    bool is_walkable(const vec2& pos);
    std::deque<vec2> find_path(const PathRequest& request);

    static std::thread start();

    void run() {
        while (running.load(std::memory_order_acquire)) {
            PathRequest request;
            bool did_work = false;
            while (running.load(std::memory_order_acquire) &&
                   request_queue.try_pop_front(request)) {
                did_work = true;
                auto path = find_path(request);
                response_queue.push_back(PathResponse{
                    .entity_id = request.entity_id,
                    .path = std::move(path),
                    .onComplete = std::move(request.onComplete),
                });
            }
            if (!did_work) {
                std::unique_lock<std::mutex> lk(wake_mutex_);
                wake_cv_.wait_for(lk, std::chrono::milliseconds(50), [this]() {
                    return !running.load(std::memory_order_acquire) ||
                           !request_queue.empty();
                });
            }
        }
    }
};
