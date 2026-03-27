#pragma once

#include "ranges.h"

#include <cstdlib>
#include <vector>

namespace graph {

using VertexId = size_t; // Идентификатор вершины. Вершины нумеруются от нуля до количества вершин минус один в соответствии с пользовательской логикой.
using EdgeId = size_t; // Идентификатор ребра. 

// Структура ребра графа. Веса ребер должны быть неотрицательными. Это необходимо для корректной работы алгоритма Дейкстры, который используется в реализации маршрутизатора.
template <typename Weight>
struct Edge {
    VertexId from;
    VertexId to;
    Weight weight;
};

// Класс, реализующий взвешенный ориентированный граф. Вершины нумеруются от нуля до количества вершин
// минус один в соответствии с пользовательской логикой. Ребра хранятся в виде списка смежности,
// что обеспечивает эффективный доступ к инцидентным ребрам каждой вершины.
template <typename Weight>
class DirectedWeightedGraph {
private:
    // Список инцидентных ребер для каждой вершины. Каждый элемент списка содержит идентификатор ребра, 
    // исходящего из данной вершины.
    using IncidenceList = std::vector<EdgeId>;

    // Диапазон инцидентных ребер для каждой вершины. Позволяет эффективно итерироваться 
    // по инцидентным ребрам, не раскрывая внутреннюю структуру хранения.
    using IncidentEdgesRange = ranges::Range<typename IncidenceList::const_iterator>; 

public:
    DirectedWeightedGraph() = default;
    explicit DirectedWeightedGraph(size_t vertex_count);
    EdgeId AddEdge(const Edge<Weight>& edge);

    size_t GetVertexCount() const;
    size_t GetEdgeCount() const;
    const Edge<Weight>& GetEdge(EdgeId edge_id) const;
    IncidentEdgesRange GetIncidentEdges(VertexId vertex) const;

private:
    // Список всех ребер графа. Ребра хранятся в порядке их добавления, 
    // что обеспечивает стабильные идентификаторы ребер.
    std::vector<Edge<Weight>> edges_;

    // Список инцидентных ребер для каждой вершины. Каждый элемент списка содержит идентификаторы ребер,
    // исходящих из данной вершины.
    std::vector<IncidenceList> incidence_lists_; 
};

// Реализация методов класса DirectedWeightedGraph. Методы обеспечивают добавление ребер, 
// получение количества вершин и ребер, а также доступ к конкретным ребрам и инцидентным ребрам для каждой вершины. 

// Конструктор, который инициализирует список инцидентных ребер для каждой вершины.
template <typename Weight>
DirectedWeightedGraph<Weight>::DirectedWeightedGraph(size_t vertex_count)
    : incidence_lists_(vertex_count) {
}

// Метод для добавления ребра в граф. Ребро добавляется в список всех ребер, 
// а его идентификатор сохраняется в списке инцидентных ребер для вершины-источника.
template <typename Weight>
EdgeId DirectedWeightedGraph<Weight>::AddEdge(const Edge<Weight>& edge) {
    edges_.push_back(edge); // Идентификатор ребра определяется его позицией в списке всех ребер.
    const EdgeId id = edges_.size() - 1;
    incidence_lists_.at(edge.from).push_back(id); // Добавляем идентификатор ребра в список инцидентных ребер для вершины-источника.
    return id;
}

// Метод для получения количества вершин в графе. Количество вершин определяется размером списка инцидентных ребер.
template <typename Weight>
size_t DirectedWeightedGraph<Weight>::GetVertexCount() const {
    return incidence_lists_.size();
}

// Метод для получения количества ребер в графе. Количество ребер определяется размером списка всех ребер.
template <typename Weight>
size_t DirectedWeightedGraph<Weight>::GetEdgeCount() const {
    return edges_.size();
}

// Метод для получения ребра по его идентификатору. Позволяет получить доступ к конкретному ребру.
template <typename Weight>
const Edge<Weight>& DirectedWeightedGraph<Weight>::GetEdge(EdgeId edge_id) const {
    return edges_.at(edge_id);
}

// Метод для получения инцидентных ребер для заданной вершины. Позволяет эффективно итерироваться по инцидентным ребрам.
template <typename Weight>
typename DirectedWeightedGraph<Weight>::IncidentEdgesRange
DirectedWeightedGraph<Weight>::GetIncidentEdges(VertexId vertex) const {
    return ranges::AsRange(incidence_lists_.at(vertex)); // Возвращаем диапазон инцидентных ребер для заданной вершины.
}
}  // namespace graph