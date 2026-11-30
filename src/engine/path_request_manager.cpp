
#include "path_request_manager.h"

#include "../components/can_pathfind.h"
#include "../entities/entity.h"
#include "../system/input/input_process_manager.h"
#include "../system/input/is_collidable.h"
#include "bfs.h"

static std::shared_ptr<PathRequestManager> g_path_request_manager;

void PathRequestManager::process_responses(
    const std::vector<std::shared_ptr<Entity>>& entities) {
    //
    {
        std::lock_guard<std::mutex> lock(
            g_path_request_manager->entities_mutex_);

        g_path_request_manager->entities_storage_.clear();
        g_path_request_manager->entities_storage_.reserve(entities.size());

        for (const std::shared_ptr<Entity>& entity : entities) {
            // Remove non collidables
            if (!system_manager::input_process_manager::is_collidable(*entity))
                continue;

            // only store the positions
            g_path_request_manager->entities_storage_.push_back(
                entity->get<Transform>().as2());
        }
    }

    PathResponse response;
    while (g_path_request_manager->response_queue.try_pop_front(response)) {
        OptEntity requester = EntityHelper::getEntityForID(response.entity_id);
        if (requester.has_value()) {
            requester->get<CanPathfind>().update_path(response.path);
            if (response.onComplete) response.onComplete(response.path);
        } else {
            log_warn("Path requester {} no longer exists", response.entity_id);
        }
    }
}

void PathRequestManager::enqueue_request(const PathRequest& request) {
    if (!g_path_request_manager) {
        log_error(
            "Requesting path for entity {} but you dont have a running path "
            "manager thread",
            request.entity_id);
    }
    g_path_request_manager->request_queue.push_back(request);
    g_path_request_manager->wake_cv_.notify_one();
}

std::thread PathRequestManager::start() {
    g_path_request_manager.reset(new PathRequestManager());
    g_path_request_manager->running.store(true, std::memory_order_release);
    return std::thread(
        std::bind(&PathRequestManager::run, g_path_request_manager.get()));
}

void PathRequestManager::stop() {
    if (!g_path_request_manager) return;
    g_path_request_manager->running.store(false, std::memory_order_release);
    g_path_request_manager->wake_cv_.notify_all();
}

bool PathRequestManager::is_walkable(const vec2& pos) {
    bool hit_impassable = false;
    std::lock_guard<std::mutex> lock(g_path_request_manager->entities_mutex_);
    for (const auto& e : entities_storage_) {
        // ignore things that are not at this location
        if (vec::distance_sq(e, pos) > 0.25f) continue;
        hit_impassable = true;
        break;
    }
    return !hit_impassable;
}

std::deque<vec2> PathRequestManager::find_path(const PathRequest& request) {
    return bfs::find_path(request.start, request.end, [&](const vec2& pos) {
        return this->is_walkable(pos);
    });
}
