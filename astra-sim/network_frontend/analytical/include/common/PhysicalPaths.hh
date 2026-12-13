/******************************************************************************
This source code is licensed under the MIT license found in the
LICENSE file in the root directory of this source tree.
*******************************************************************************/

#pragma once

#include <astra-network-analytical/congestion_aware/Chunk.h>
#include <astra-network-analytical/congestion_aware/Device.h>
#include <astra-network-analytical/congestion_aware/Link.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace AstraSimAnalytical {

/** Segment messages while native congestion-aware Links own all resource queues. */
class PhysicalPaths {
  public:
    using Link = NetworkAnalyticalCongestionAware::Link;

    explicit PhysicalPaths(std::vector<std::shared_ptr<Link>> links)
        : links(std::move(links)), source(std::make_shared<Device>(0)),
          destination(std::make_shared<Device>(1)) {}

    void send(std::shared_ptr<NetworkAnalytical::EventQueue> queue, uint64_t bytes,
              const std::vector<size_t>& path, double latency,
              NetworkAnalytical::Callback callback, void* argument) {
        this->queue = std::move(queue);
        Link::set_event_queue(this->queue);
        if (!bytes) {
            finish(latency, callback, argument);
            return;
        }
        auto message = std::make_shared<Message>(Message{path, (bytes - 1) / chunk_bytes + 1,
            latency, callback, argument, std::make_shared<Chunk::Flow>()});
        for (uint64_t offset = 0; offset < bytes; offset += chunk_bytes) {
            advance(new Piece{this, message, std::min(chunk_bytes, bytes - offset), 0});
        }
    }

  private:
    using Device = NetworkAnalyticalCongestionAware::Device;
    using Chunk = NetworkAnalyticalCongestionAware::Chunk;
    static constexpr uint64_t chunk_bytes = 4096;

    struct Message {
        std::vector<size_t> path;
        uint64_t remaining;
        double latency;
        NetworkAnalytical::Callback callback;
        void* argument;
        std::shared_ptr<Chunk::Flow> flow;
    };
    struct Piece {
        PhysicalPaths* network;
        std::shared_ptr<Message> message;
        uint64_t bytes;
        size_t stage;
    };

    std::vector<std::shared_ptr<Link>> links;
    std::shared_ptr<Device> source, destination;
    std::shared_ptr<NetworkAnalytical::EventQueue> queue;

    void advance(Piece* piece) {
        // One-hop native routes describe transport progress, not new ASTRA ranks.
        links.at(piece->message->path.at(piece->stage))->send(std::make_unique<Chunk>(
            piece->bytes, NetworkAnalyticalCongestionAware::Route{source, destination},
            arrived, piece, piece->message->flow));
    }

    void finish(double latency, NetworkAnalytical::Callback callback, void* argument) {
        queue->schedule_event(queue->get_current_time() + static_cast<uint64_t>(std::ceil(latency)),
                              callback, argument);
    }

    static void arrived(void* argument) {
        std::unique_ptr<Piece> piece(static_cast<Piece*>(argument));
        auto& network = *piece->network;
        auto& message = *piece->message;
        if (++piece->stage < message.path.size()) {
            network.advance(piece.release());
        } else if (--message.remaining == 0) {
            network.finish(message.latency, message.callback, message.argument);
        }
    }
};

}  // namespace AstraSimAnalytical
