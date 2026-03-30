#pragma once

#include "graph.h"
#include "router.h"
#include "transport_catalogue.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <optional>

namespace tc {
namespace router {

struct RoutingSettings {
    int bus_wait_time = 0;      // время ожидания автобуса на остановке, в минутах
    double bus_velocity = 0.0;  // скорость автобуса, в км/ч
};

// Элемент маршрута: ожидание на остановке
struct WaitItem {
    std::string stop_name;
    double time = 0.0;
};

// Элемент маршрута: поездка на автобусе
struct BusItem {
    std::string bus_name;
    int span_count = 0;
    double time = 0.0;
};

// Элемент маршрута (один из двух типов)
// Тип элемента определяет, какие поля в структуре будут использоваться: для WaitItem или для BusItem
// Например, если type == RouteItem::Type::Wait, то используются поля wait.stop_name и wait.time, 
// а поля bus будут игнорироваться. 
// И наоборот, если type == RouteItem::Type::Bus, то используются поля bus.bus_name, bus.span_count и bus.time,
// а поля wait будут игнорироваться.
struct RouteItem {
    enum class Type { Wait, Bus };
    Type type;
    WaitItem wait;
    BusItem bus;
};

struct RouteResult {
    double total_time = 0.0;
    std::vector<RouteItem> items;
};

class TransportRouter {
public:
    TransportRouter(const RoutingSettings& settings, const TransportCatalogue& catalogue)
        : settings_(settings)
        , catalogue_(catalogue)
    {
        BuildGraph();
        router_ = std::make_unique<graph::Router<double>>(graph_); 
    }

    std::optional<RouteResult> BuildOptimalRoute(std::string_view from, std::string_view to) const {
        const auto* stop_from = catalogue_.FindStop(from);
        const auto* stop_to = catalogue_.FindStop(to);
        if (!stop_from || !stop_to) {
            return std::nullopt;
        }

        auto it_from = stop_to_wait_vertex_.find(stop_from);
        auto it_to = stop_to_wait_vertex_.find(stop_to); 
        if (it_from == stop_to_wait_vertex_.end() || it_to == stop_to_wait_vertex_.end()) {
            return std::nullopt;
        }

        auto route_info = router_->BuildRoute(it_from->second, it_to->second);
        if (!route_info) {
            return std::nullopt;
        }

        RouteResult result;
        result.total_time = route_info->weight; 
        for (const auto edge_id : route_info->edges) {
            result.items.push_back(edge_id_to_item_.at(edge_id));
        }

        return result;
    }

private:
    void BuildGraph() {
        const auto& stops = catalogue_.GetStops();
        const auto& buses = catalogue_.GetBuses();

        // Для каждой остановки создаём 2 вершины:
        // wait_vertex — состояние «начал ждать автобус на остановке»
        // ride_vertex — состояние «садится в автобус на остановке»
        size_t vertex_count = stops.size() * 2;
        graph_ = graph::DirectedWeightedGraph<double>(vertex_count);

        // Наполняем граф рёбрами ожидания для каждой остановки
        AddStopEdges(stops);

        // Наполняем граф рёбрами проезда для каждого маршрута
        AddBusEdges(buses);
    }

    void AddStopEdges(const std::deque<domain::Stop>& stops) {
        // Идентификатор вершины, который будет использоваться для добавления рёбер в граф.
        // Он начинается с 0 и увеличивается на 2 для каждой остановки, так как для каждой остановки
        // мы добавляем 2 вершины (wait_vertex и ride_vertex).
        graph::VertexId vertex_id = 0;

        for (const auto& stop : stops) {
            graph::VertexId wait_vertex = vertex_id++;
            graph::VertexId ride_vertex = vertex_id++;
            stop_to_wait_vertex_[&stop] = wait_vertex;
            stop_to_ride_vertex_[&stop] = ride_vertex;

            // Ребро ожидания: wait -> ride, вес = bus_wait_time
            auto edge_id = graph_.AddEdge({wait_vertex, ride_vertex, static_cast<double>(settings_.bus_wait_time)});

            RouteItem item;
            item.type = RouteItem::Type::Wait;
            item.wait.stop_name = stop.name;
            item.wait.time = static_cast<double>(settings_.bus_wait_time);
            edge_id_to_item_[edge_id] = std::move(item);
        }
    }

    void AddBusEdges(const std::deque<domain::Bus>& buses) {
        const double velocity_m_per_min = settings_.bus_velocity * 1000.0 / 60.0;

        for (const auto& bus : buses) {
            const auto& bus_stops = bus.stops;
            size_t stop_count = bus_stops.size();

            // Для каждой пары (i, j) где i < j на маршруте, добавляем ребро
            // от ride_vertex[i] до wait_vertex[j] с весом = суммарное время проезда
            for (size_t i = 0; i < stop_count; ++i) {
                if (!bus_stops[i]) continue;

                double accumulated_time = 0.0;
                for (size_t j = i + 1; j < stop_count; ++j) {
                    if (!bus_stops[j] || !bus_stops[j - 1]) break;

                    double dist = catalogue_.GetDistance(bus_stops[j - 1], bus_stops[j]);
                    accumulated_time += dist / velocity_m_per_min;

                    auto from_ride = stop_to_ride_vertex_.at(bus_stops[i]);
                    auto to_wait = stop_to_wait_vertex_.at(bus_stops[j]);

                    auto edge_id = graph_.AddEdge({from_ride, to_wait, accumulated_time});

                    RouteItem item;
                    item.type = RouteItem::Type::Bus;
                    item.bus.bus_name = bus.name;
                    item.bus.span_count = static_cast<int>(j - i);
                    item.bus.time = accumulated_time;
                    edge_id_to_item_[edge_id] = std::move(item);
                }
            }
        }
    }

    RoutingSettings settings_; 
    const TransportCatalogue& catalogue_;
    graph::DirectedWeightedGraph<double> graph_; 
    std::unique_ptr<graph::Router<double>> router_; 
    std::unordered_map<const domain::Stop*, graph::VertexId> stop_to_wait_vertex_;
    std::unordered_map<const domain::Stop*, graph::VertexId> stop_to_ride_vertex_; 
    std::unordered_map<graph::EdgeId, RouteItem> edge_id_to_item_; 
};

} // namespace router
} // namespace tc