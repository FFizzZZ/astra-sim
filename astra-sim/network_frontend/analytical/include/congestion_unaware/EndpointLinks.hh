/******************************************************************************
This source code is licensed under the MIT license found in the
LICENSE file in the root directory of this source tree.
*******************************************************************************/

#pragma once

#include <astra-network-analytical/congestion_unaware/FullyConnected.h>
#include <yaml-cpp/yaml.h>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <vector>

namespace AstraSimAnalyticalCongestionUnaware {

/** Select native analytical links by endpoint placement, independently of rank coordinates. */
class EndpointLinks {
  public:
    static std::shared_ptr<EndpointLinks> from_network_config(const YAML::Node& config, const int ranks) {
        const auto links = config["endpoint_links"];
        return links ? std::make_shared<EndpointLinks>(links, ranks) : nullptr;
    }

    EndpointLinks(const YAML::Node& config, const int ranks)
        : rank_nodes(config["rank_nodes"].as<std::vector<int>>()) {
        if (rank_nodes.size() != static_cast<size_t>(ranks) || !config["local"].IsSequence()) {
            throw std::invalid_argument("endpoint_links requires every rank and local node link");
        }
        for (const auto& link : config["local"]) {
            local.push_back(make_link(link, ranks));
        }
        remote = make_link(config["remote"], ranks);
        for (const auto node : rank_nodes) {
            if (node < 0 || node >= static_cast<int>(local.size())) {
                throw std::invalid_argument("endpoint_links rank refers to an unknown node");
            }
        }
    }

    NetworkAnalytical::EventTime send(const int src, const int dst,
                                      const NetworkAnalytical::ChunkSize bytes) const {
        const auto node = rank_nodes.at(src);
        const auto& link = node == rank_nodes.at(dst) ? local.at(node) : remote;
        return link->send(src, dst, bytes);
    }

  private:
    using Link = NetworkAnalyticalCongestionUnaware::FullyConnected;
    std::vector<int> rank_nodes;
    std::vector<std::shared_ptr<Link>> local;
    std::shared_ptr<Link> remote;

    static std::shared_ptr<Link> make_link(const YAML::Node& config, const int ranks) {
        const auto bandwidth = config["bandwidth"].as<double>();
        const auto latency = config["latency"].as<double>();
        if (!std::isfinite(bandwidth) || bandwidth <= 0 ||
            !std::isfinite(latency) || latency < 0) {
            throw std::invalid_argument("Invalid endpoint link bandwidth or latency");
        }
        return std::make_shared<Link>(ranks, bandwidth, latency);
    }
};

}  // namespace AstraSimAnalyticalCongestionUnaware
