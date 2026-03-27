#pragma once

#include <iterator>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace ranges {

// Класс Range представляет собой обертку над парой итераторов,
// которая позволяет использовать его в диапазонных циклах и алгоритмах STL.
// Он предоставляет методы begin() и end(), которые возвращают соответствующие итераторы, 
// что позволяет использовать Range в контексте стандартных алгоритмов и конструкций языка C++. 
template <typename It>
class Range {
public:
    using ValueType = typename std::iterator_traits<It>::value_type; // Тип элементов, на которые указывают итераторы.

    Range(It begin, It end)
        : begin_(begin)
        , end_(end) {
    }
    It begin() const {
        return begin_;
    }
    It end() const {
        return end_;
    }

private:
    It begin_; // Итератор, указывающий на начало диапазона.
    It end_; // Итератор, указывающий на конец диапазона (не включительно).
};

// Функция AsRange принимает контейнер и возвращает объект Range, который оборачивает пару итераторов begin() и end() этого контейнера.
template <typename C>
auto AsRange(const C& container) {
    return Range{container.begin(), container.end()};
}

}  // namespace ranges