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

        // Результат построения маршрута
        struct RouteResult {
            double total_time = 0.0;
            std::vector<RouteItem> items;
        };

        // Класс для построения маршрутов между остановками с помощью автобусов на основе данных из транспортного справочника 
        // и заданных настроек маршрутизации (время ожидания автобуса и скорость автобуса). Он использует алгоритмы на графах 
        // для поиска оптимального маршрута между двумя остановками, учитывая время ожидания и время в пути на автобусе. 
        // Например, если пользователь хочет построить маршрут от остановки A до остановки B, то TransportRouter будет искать 
        // все возможные маршруты между этими остановками, учитывая время ожидания на каждой остановке и время в пути 
        // на каждом автобусе, и выбирать оптимальный маршрут с минимальным временем в пути. 
        // Результат будет содержать общее время в пути и последовательность действий (ожидание на остановке и поездка на автобусе)
        // для достижения цели.
        // Например, если оптимальный маршрут от A до B включает в себя ожидание на остановке A в течение 5 минут,
        // затем поездку на автобусе X в течение 15 минут, затем ожидание на остановке C в течение 3 минут,
        // и затем поездку на автобусе Y в течение 10 минут, то результат будет содержать общее время в пути 33 минуты
        // и последовательность действий: 
        // 1) Wait на остановке A, 
        // 2) Bus X с span_count 1, 
        // 3) Wait на остановке C, 
        // 4) Bus Y с span_count 1.
        // При этом, если пользователь запрашивает маршрут между остановками, которые не существуют в транспортном справочнике,
        // или если между ними нет возможного маршрута, то результат будет std::nullopt, что означает, что маршрут не найден.
        // Внутренняя реализация TransportRouter использует ориентированный взвешенный граф, где вершины представляют 
        // состояния ожидания и посадки на автобус на каждой остановке, а рёбра представляют возможные действия (ожидание на остановке
        // или поездка на автобусе) с соответствующими весами (временем в пути). 
        // Алгоритмы на графах, такие как алгоритм Дейкстры, используются для поиска оптимального маршрута между вершинами, 
        // соответствующими начальной и конечной остановкам. 
        // Например, если у нас есть остановки A, B и C, и автобусы X и Y, которые проходят через эти остановки, то граф будет содержать 
        // вершины для каждого состояния ожидания и посадки на автобус на каждой остановке (например, A_wait, A_ride_X, B_wait, B_ride_X, C_wait, C_ride_Y), 
        // а рёбра будут представлять возможные действия:
        // Например:
        // A_wait -> A_ride_X с весом 5 минут для ожидания на остановке A,
        // A_ride_X -> B_wait с весом 15 минут для поездки на автобусе X от A до B,
        // B_wait -> B_ride_Y с весом 3 минуты для ожидания на остановке B,
        // B_ride_Y -> C_wait с весом 10 минут для поездки на автобусе Y от B до C.
        // Итого общая стоимость маршрута от A до C будет 5 + 15 + 3 + 10 = 33 минуты, и последовательность действий будет:
        // 1) Wait на остановке A,
        // 2) Bus X с span_count 1,
        // 3) Wait на остановке B,
        // 4) Bus Y с span_count 1.

        class TransportRouter {
        public:
            TransportRouter(const RoutingSettings& settings, const TransportCatalogue& catalogue)
                : settings_(settings)
                , catalogue_(catalogue)
            {
                // Построение графа на основе данных из транспортного справочника и заданных настроек маршрутизации
                BuildGraph();

                // Инициализация маршрутизатора на основе построенного графа
                router_ = std::make_unique<graph::Router<double>>(graph_);
            }

            // Метод для построения маршрута между двумя остановками. Он принимает имена начальной и конечной остановок,
            // и возвращает std::optional<RouteResult>, который содержит общее время в пути и последовательность действий 
            // для достижения цели, или std::nullopt, если маршрут не найден (например, если одна из остановок не существует
            // или между ними нет возможного маршрута).
            std::optional<RouteResult> BuildOptimalRoute(std::string_view from, std::string_view to) const {
                const auto* stop_from = catalogue_.FindStop(from);
                const auto* stop_to = catalogue_.FindStop(to);
                if (!stop_from || !stop_to) {
                    return std::nullopt;
                }

                // Находим вершину в графе, соответствующую состоянию ожидания на остановке stop_from. Если такой вершины нет, 
                // то маршрут не может быть построен, и мы возвращаем std::nullopt.
                auto it_from = stop_to_wait_vertex_.find(stop_from);

                // Находим вершину в графе, соответствующую состоянию ожидания на остановке stop_to. Если такой вершины нет, 
                // то маршрут не может быть построен, и мы возвращаем std::nullopt.
                auto it_to = stop_to_wait_vertex_.find(stop_to);

                if (it_from == stop_to_wait_vertex_.end() || it_to == stop_to_wait_vertex_.end()) {
                    return std::nullopt;
                }

                // Построение маршрута между вершинами, соответствующими состоянию ожидания на начальной и конечной остановках.
                auto route_info = router_->BuildRoute(it_from->second, it_to->second);
                // Если маршрут не найден (например, если между этими вершинами нет пути в графе), то возвращаем std::nullopt.
                if (!route_info) {
                    return std::nullopt;
                }

                RouteResult result;

                // Устанавливаем общее время в пути для результата маршрута, используя вес маршрута, который был рассчитан
                // маршрутизатором. Вес маршрута представляет собой суммарное время в пути от начальной до конечной остановки,
                // учитывая время ожидания на остановках и время в пути на автобусах.
                result.total_time = route_info->weight;

                // Восстанавливаем последовательность действий для достижения цели, используя идентификаторы рёбер, 
                // которые были сохранены в маршруте.
                for (const auto edge_id : route_info->edges) {
                    result.items.push_back(edge_id_to_item_.at(edge_id));
                }
                return result;
            }

        private:
            // Построение графа на основе данных из транспортного справочника и заданных настроек маршрутизации.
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

            // Добавляет рёбра ожидания для каждой остановки: wait_vertex -> ride_vertex с весом bus_wait_time
            // и сохраняет информацию о каждом ребре в хеш-таблице edge_id_to_item_ для последующего
            // восстановления маршрута по идентификаторам рёбер.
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
                    auto edge_id = graph_.AddEdge({ wait_vertex, ride_vertex, static_cast<double>(settings_.bus_wait_time) });

                    RouteItem item;
                    item.type = RouteItem::Type::Wait;
                    item.wait.stop_name = stop.name;
                    item.wait.time = static_cast<double>(settings_.bus_wait_time);
                    edge_id_to_item_[edge_id] = std::move(item);
                }
            }

            // Для каждого маршрута добавляет рёбра между всеми парами остановок.
            // Для каждого маршрута проходим по всем его остановкам и добавляем рёбра от ride_vertex[i] до wait_vertex[j]
            // для всех пар (i, j) где i < j, с весом, равным суммарному времени проезда от остановки i до j на этом маршруте.
            void AddBusEdges(const std::deque<domain::Bus>& buses) {
                // Преобразуем скорость из км/ч в м/мин для удобства расчёта времени в пути между остановками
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

                            auto edge_id = graph_.AddEdge({ from_ride, to_wait, accumulated_time });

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

            // Настройки маршрутизации, которые определяют время ожидания автобуса на остановке и скорость автобуса,
            // используемые при построении графа и расчёте времени в пути между остановками.
            RoutingSettings settings_;

            const TransportCatalogue& catalogue_;

            // Ориентированный взвешенный граф, который используется для моделирования транспортной сети и 
            // поиска оптимальных маршрутов между остановками. Вершины графа представляют состояния ожидания и 
            // посадки на автобус на каждой остановке, а рёбра представляют возможные действия (ожидание 
            // на остановке или поездка на автобусе) с соответствующими весами (временем в пути).
            graph::DirectedWeightedGraph<double> graph_;

            // Алгоритм маршрутизации, который используется для поиска оптимальных маршрутов между вершинами графа.
            // Он реализует алгоритмы на графах, такие как алгоритм Дейкстры, для эффективного поиска кратчайшего пути
            // между вершинами, соответствующими начальной и конечной остановкам.
            // Использование std::unique_ptr позволяет нам управлять временем жизни объекта маршрутизатора и гарантирует, что
            // ресурсы, связанные с маршрутизатором, будут освобождены автоматически, когда объект TransportRouter будет уничтожен.
            std::unique_ptr<graph::Router<double>> router_;

            // Хеш-таблица, которая сопоставляет каждой остановке указатель на объект Stop с идентификатором вершины
            // в графе, которая соответствует состоянию ожидания на этой остановке. Это позволяет нам быстро находить
            // вершину в графе, которая соответствует состоянию ожидания на заданной остановке, что необходимо 
            // для построения маршрута между остановками.
            std::unordered_map<const domain::Stop*, graph::VertexId> stop_to_wait_vertex_;

            // Хеш-таблица, которая сопоставляет каждой остановке указатель на объект Stop с идентификатором вершины
            // в графе, которая соответствует состоянию посадки на автобус на этой остановке. Это позволяет нам
            // быстро находить вершину в графе, которая соответствует состоянию посадки на автобус на заданной остановке,
            // что необходимо для построения маршрута между остановками.
            std::unordered_map<const domain::Stop*, graph::VertexId> stop_to_ride_vertex_;

            // Хеш-таблица, которая сопоставляет каждому ребру графа идентификатор ребра с объектом RouteItem, 
            // содержащим информацию о маршруте, такой как тип маршрута (автобус или ожидание), имя автобуса, 
            // количество остановок и время в пути. Это позволяет нам быстро находить информацию о маршруте 
            // по идентификатору ребра, что необходимо для построения маршрута между остановками.
            std::unordered_map<graph::EdgeId, RouteItem> edge_id_to_item_;
        };

    } // namespace router
} // namespace tc