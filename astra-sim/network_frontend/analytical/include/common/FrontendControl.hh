/******************************************************************************
This source code is licensed under the MIT license found in the
LICENSE file in the root directory of this source tree.
*******************************************************************************/

#pragma once

#include <astra-network-analytical/common/EventQueue.h>
#include <cstdlib>
#include <string>
#include <utility>

namespace AstraSimAnalytical {

/** Interactive wakeups and rescans, independent of frontend workload types. */
class FrontendControl {
  public:
    explicit FrontendControl(NetworkAnalytical::EventQueue& queue) : queue(queue) {}

    template <typename OnIdle>
    void advance(const OnIdle& on_idle) {
        if (std::exchange(rescan, false)) {
            return;
        }
        if (!queue.finished()) {
            queue.proceed();
        } else {
            queue.add_current_time();
            on_idle();
        }
    }

    long long pass_deadline(const std::string& command, const long long previous) {
        const bool timed = command.rfind("pass_at ", 0) == 0;
        const auto offset = timed ? 8 : 5;
        const long long deadline = command.size() > offset
            ? std::strtoll(command.c_str() + offset, nullptr, 10) : 0;
        if (timed && deadline > static_cast<long long>(queue.get_current_time()) && deadline != previous) {
            queue.schedule_event(deadline, [](void*) {}, nullptr);
        }
        rescan = rescan || deadline == -2;
        return deadline;
    }

  private:
    NetworkAnalytical::EventQueue& queue;
    bool rescan = false;
};

}  // namespace AstraSimAnalytical
