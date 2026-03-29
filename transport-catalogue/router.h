#pragma once

#include "graph.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace graph {

// Класс, реализующий маршрутизатор для взвешенного ориентированного графа. 
// Он использует алгоритм Флойда-Уоршелла для предвычисления кратчайших путей между всеми парами вершин графа.
// Конструктор принимает граф и инициализирует внутренние структуры данных для хранения
// информации о маршрутах. Метод BuildRoute строит оптимальный маршрут между двумя вершинами, 
// возвращая его вес и последовательность ребер, составляющих маршрут.   
template <typename Weight>
class Router {
private:
    using Graph = DirectedWeightedGraph<Weight>;

public:
    explicit Router(const Graph& graph);

    struct RouteInfo {
        Weight weight; // Суммарный вес маршрута, который может представлять собой, например, время в пути.
        std::vector<EdgeId> edges; // Последовательность идентификаторов ребер, составляющих маршрут. 
                                   // Идентификаторы ребер соответствуют их позициям в списке всех ребер графа.
    };

    std::optional<RouteInfo> BuildRoute(VertexId from, VertexId to) const;

private:
    // Внутренняя структура данных для хранения информации о маршрутах между всеми парами вершин.
    struct RouteInternalData {
        Weight weight; // Суммарный вес маршрута, который может представлять собой, например, время в пути.
        std::optional<EdgeId> prev_edge; // Идентификатор предыдущего ребра в маршруте, если оно существует.
    };

    // Двумерный вектор, где routes_internal_data_[i][j] содержит информацию о кратчайшем маршруте от вершины i до вершины j.
    using RoutesInternalData = std::vector<std::vector<std::optional<RouteInternalData>>>;

    // Метод для инициализации внутренней структуры данных маршрутов на основе графа. 
    // Он заполняет начальные значения для маршрутов между всеми парами вершин, 
    // используя информацию о непосредственных ребрах графа.
    void InitializeRoutesInternalData(const Graph& graph) {
        const size_t vertex_count = graph.GetVertexCount();

        // Инициализируем маршруты от каждой вершины к самой себе с нулевым весом и без предыдущего ребра,
        // а также маршруты от каждой вершины к её непосредственным соседям на основе информации о ребрах графа.
        for (VertexId vertex = 0; vertex < vertex_count; ++vertex) {
            routes_internal_data_[vertex][vertex] = RouteInternalData{ZERO_WEIGHT, std::nullopt};
            
            // Для каждой вершины проходим по её инцидентным рёбрам и обновляем информацию о маршрутах от этой вершины к её соседям.
            for (const EdgeId edge_id : graph.GetIncidentEdges(vertex)) {
                const auto& edge = graph.GetEdge(edge_id); // Получаем информацию о ребре, включая вершину-назначение и вес ребра.
                if (edge.weight < ZERO_WEIGHT) {
                    throw std::domain_error("Edges' weights should be non-negative");
                }

                // Получаем ссылку на внутреннюю структуру данных маршрута от вершины к её соседу, 
                // которая будет обновлена, если найден более короткий маршрут.
                auto& route_internal_data = routes_internal_data_[vertex][edge.to];
                
                // Если текущий маршрут от вершины к её соседу не существует или найден более короткий маршрут через это ребро, 
                // обновляем информацию о маршруте.
                if (!route_internal_data || route_internal_data->weight > edge.weight) {
                    route_internal_data = RouteInternalData{edge.weight, edge_id};
                }
            }
        }
    }

    // Метод для релаксации маршрутов между всеми парами вершин через заданную вершину.
    void RelaxRoute(VertexId vertex_from, VertexId vertex_to, const RouteInternalData& route_from,
                    const RouteInternalData& route_to) {
        // Получаем ссылку на внутреннюю структуру данных маршрута от vertex_from к vertex_to, 
        // которая будет обновлена, если найден более короткий маршрут через vertex_through.
        auto& route_relaxing = routes_internal_data_[vertex_from][vertex_to]; 
        
        // Вычисляем вес кандидата на новый маршрут от vertex_from к vertex_to через vertex_through, 
        // который является суммой весов маршрута от vertex_from к vertex_through и маршрута от vertex_through к vertex_to.
        const Weight candidate_weight = route_from.weight + route_to.weight;
        
        // Если текущий маршрут от vertex_from к vertex_to не существует или найден более короткий маршрут через vertex_through, 
        // обновляем информацию о маршруте, устанавливая новый вес и идентификатор предыдущего ребра, 
        // который будет использоваться для восстановления маршрута при построении ответа на запрос.
        if (!route_relaxing || candidate_weight < route_relaxing->weight) {
            route_relaxing = {candidate_weight,
                              route_to.prev_edge ? route_to.prev_edge : route_from.prev_edge};
        }
    }

    // Метод для релаксации маршрутов между всеми парами вершин через заданную вершину. 
    // Он итерируется по всем вершинам графа, проверяя наличие маршрутов от каждой вершины 
    // к заданной вершине и от заданной вершины к каждой вершине. 
    // Если такие маршруты существуют, он вызывает метод RelaxRoute для обновления информации 
    // о маршрутах между этими вершинами через заданную вершину.
    void RelaxRoutesInternalDataThroughVertex(size_t vertex_count, VertexId vertex_through) {
        for (VertexId vertex_from = 0; vertex_from < vertex_count; ++vertex_from) {
            if (const auto& route_from = routes_internal_data_[vertex_from][vertex_through]) {
                for (VertexId vertex_to = 0; vertex_to < vertex_count; ++vertex_to) {
                    if (const auto& route_to = routes_internal_data_[vertex_through][vertex_to]) {
                        RelaxRoute(vertex_from, vertex_to, *route_from, *route_to);
                    }
                }
            }
        }
    }

    static constexpr Weight ZERO_WEIGHT{}; // Константа, представляющая нулевой вес маршрута. 
                                           // Она используется для инициализации маршрутов от вершины к самой себе.
    const Graph& graph_; // Ссылка на граф, для которого строится маршрутизатор. Она используется для доступа к 
                         // структуре графа и информации о ребрах при построении маршрутов.
    RoutesInternalData routes_internal_data_; // Двумерный вектор, где routes_internal_data_[i][j] содержит информацию 
                                              // о кратчайшем маршруте от вершины i до вершины j. Он используется для
                                              // хранения и обновления информации о маршрутах между всеми парами вершин
                                              // в процессе работы алгоритма Флойда-Уоршелла.
};


// Конструктор инициализирует внутренние структуры данных маршрутов на основе графа и 
// выполняет алгоритм Флойда-Уоршелла для предвычисления кратчайших путей между всеми парами вершин графа.
template <typename Weight>
Router<Weight>::Router(const Graph& graph)
    : graph_(graph)
    , routes_internal_data_(graph.GetVertexCount(),
                            std::vector<std::optional<RouteInternalData>>(graph.GetVertexCount()))
{
    // Инициализация внутренней структуры данных маршрутов на основе информации о графе, 
    // включая непосредственные рёбра между вершинами.
    InitializeRoutesInternalData(graph);

    const size_t vertex_count = graph.GetVertexCount();
    // Выполнение алгоритма Флойда-Уоршелла для предвычисления кратчайших путей между всеми парами вершин графа.
    for (VertexId vertex_through = 0; vertex_through < vertex_count; ++vertex_through) {
        RelaxRoutesInternalDataThroughVertex(vertex_count, vertex_through);
    }
}

// Метод BuildRoute строит оптимальный маршрут между двумя вершинами, 
// возвращая его вес и последовательность ребер, составляющих маршрут.
template <typename Weight>
std::optional<typename Router<Weight>::RouteInfo> Router<Weight>::BuildRoute(VertexId from,
                                                                             VertexId to) const {
    // Получаем информацию о маршруте от вершины from к вершине to из внутренней структуры данных маршрутов.
    const auto& route_internal_data = routes_internal_data_.at(from).at(to);
    if (!route_internal_data) {
        return std::nullopt;
    }
    const Weight weight = route_internal_data->weight;
    std::vector<EdgeId> edges;

    // Восстанавливаем последовательность рёбер, составляющих маршрут от вершины from к вершине to,
    // используя информацию о предыдущих рёбрах, которая была сохранена в процессе работы алгоритма Флойда-Уоршелла.
    for (std::optional<EdgeId> edge_id = route_internal_data->prev_edge;
         edge_id;
         edge_id = routes_internal_data_[from][graph_.GetEdge(*edge_id).from]->prev_edge)
    {
        edges.push_back(*edge_id);
    }
    // Поскольку мы восстанавливаем маршрут в обратном порядке (от конечной вершины к начальной),
    // нам нужно перевернуть последовательность рёбер, чтобы она была в правильном порядке от вершины from к вершине to.
    std::reverse(edges.begin(), edges.end());

    return RouteInfo{weight, std::move(edges)};
}

}  // namespace graph