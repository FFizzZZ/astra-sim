/******************************************************************************
This source code is licensed under the MIT license found in the
LICENSE file in the root directory of this source tree.
*******************************************************************************/

#pragma once

#include <astra-network-analytical/congestion_unaware/FullyConnected.h>
#include <astra-network-analytical/common/NetworkFunction.h>
#include "common/PhysicalPaths.hh"
#include <yaml-cpp/yaml.h>
#include <cmath>
#include <memory>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <vector>

namespace AstraSimAnalyticalCongestionUnaware {

/** Select native analytical links by endpoint placement, independently of rank coordinates. */
class EndpointLinks {
    using PhysicalPaths = AstraSimAnalytical::PhysicalPaths;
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
        load_devices(config["rank_devices"], ranks);
        load_resources(config["resources"], config["resource_latencies"]);
        load_pairs(config["pairs"], ranks);
    }

    NetworkAnalytical::EventTime send(const int src, const int dst,
                                      const NetworkAnalytical::ChunkSize bytes) const {
        return select(src, dst).native->send(src, dst, bytes);
    }

    bool schedule(const int src, const int dst, const NetworkAnalytical::ChunkSize bytes,
                  std::shared_ptr<NetworkAnalytical::EventQueue> queue,
                  NetworkAnalytical::Callback callback, void* argument) {
        const auto& link = select(src, dst);
        if (!link.path.empty()) {
            physical->send(std::move(queue), bytes, link.path, link.latency, callback, argument);
            return true;
        }
        return false;
    }

  private:
    using Link = NetworkAnalyticalCongestionUnaware::FullyConnected;
    struct LinkSpec {
        std::shared_ptr<Link> native;
        double latency;
        std::vector<size_t> path;
    };
    std::vector<int> rank_nodes;
    std::vector<int> rank_devices;
    std::vector<LinkSpec> local;
    LinkSpec remote;
    std::map<std::pair<int, int>, LinkSpec> pairs;
    std::map<std::string, size_t> resource_ids;
    std::unique_ptr<PhysicalPaths> physical;

    const LinkSpec& select(const int src, const int dst) const {
        auto pair = pairs.find({src, dst});
        if (pair == pairs.end()) {
            pair = pairs.find({rank_devices.at(src), rank_devices.at(dst)});
        }
        if (pair != pairs.end()) {
            return pair->second;
        }
        const auto node = rank_nodes.at(src);
        return node == rank_nodes.at(dst) ? local.at(node) : remote;
    }

    void load_devices(const YAML::Node& config, const int ranks) {
        rank_devices.resize(ranks);
        std::iota(rank_devices.begin(), rank_devices.end(), 0);
        if (config) {
            rank_devices = config.as<std::vector<int>>();
        }
        if (rank_devices.size() != rank_nodes.size()) {
            throw std::invalid_argument("endpoint_links requires every device alias");
        }
        for (int rank = 0; rank < ranks; ++rank) {
            const auto device = rank_devices[rank];
            if (device < 0 || device >= ranks || rank_devices[device] != device ||
                rank_nodes[rank] != rank_nodes[device]) {
                throw std::invalid_argument("Invalid endpoint device alias");
            }
        }

    }

    void load_pairs(const YAML::Node& config, const int ranks) {
        for (const auto& pair : config) {
            const auto src = pair["src"].as<int>();
            const auto dst = pair["dst"].as<int>();
            auto link = make_link(pair, ranks);
            std::set<std::string> names;
            for (const auto& resource : pair["path"]) {
                const auto name = resource.as<std::string>();
                if (!resource_ids.count(name) || !names.insert(name).second) {
                    throw std::invalid_argument("Invalid physical path resource");
                }
                link.path.push_back(resource_ids.at(name));
            }
            if (rank_devices.at(src) == rank_devices.at(dst) ||
                !pairs.emplace(std::make_pair(src, dst), std::move(link)).second) {
                throw std::invalid_argument("Duplicate or self endpoint link");
            }
        }
    }

    void load_resources(const YAML::Node& config, const YAML::Node& latencies) {
        std::vector<std::shared_ptr<PhysicalPaths::Link>> native_links;
        if (config && !config.IsMap()) {
            throw std::invalid_argument("endpoint resources require a mapping");
        }
        for (const auto& resource : config) {
            const auto name = resource.first.as<std::string>();
            const auto bandwidth = resource.second.as<double>();
            if (name.empty() || !std::isfinite(bandwidth) || bandwidth <= 0 ||
                !resource_ids.emplace(name, native_links.size()).second) {
                throw std::invalid_argument("Invalid endpoint resource capacity");
            }
            const auto latency = latencies && latencies[name] ? latencies[name].as<double>() : 0;
            if (!std::isfinite(latency) || latency < 0) {
                throw std::invalid_argument("Invalid physical resource latency");
            }
            native_links.push_back(std::make_shared<PhysicalPaths::Link>(bandwidth, latency,
                                  PhysicalPaths::Link::Arbitration::RoundRobin));
        }
        physical = std::make_unique<PhysicalPaths>(std::move(native_links));
    }

    static LinkSpec make_link(const YAML::Node& config, const int ranks) {
        const auto bandwidth = config["bandwidth"].as<double>();
        const auto latency = config["latency"].as<double>();
        if (!std::isfinite(bandwidth) || bandwidth <= 0 ||
            !std::isfinite(latency) || latency < 0) {
            throw std::invalid_argument("Invalid endpoint link bandwidth or latency");
        }
        return {std::make_shared<Link>(ranks, bandwidth, latency), latency, {}};
    }
};

}  // namespace AstraSimAnalyticalCongestionUnaware
