#include "transport_catalogue.h"
#include <unordered_set>
#include <sstream>
#include <iomanip>
#include <algorithm>

// using namespace tc;

void tc::TransportCatalogue::AddStop(const tc::domain::Stop& stop) {
    stops_.push_back(stop);
    stopname_to_stop_[stops_.back().name] =
        &stops_.back(); // Добавляем в хеш-таблицу stopname_to_stop_ пару ключ-значение, где ключ - это название
                        // остановки, а значение - это указатель на эту остановку в deque<Stop> stops_
}

void tc::TransportCatalogue::AddBus(const tc::domain::Bus& bus) {
    buses_.push_back(bus);
    busname_to_bus_[buses_.back().name] =
        &buses_.back(); // Добавляем в хеш-таблицу busname_to_bus_ пару ключ-значение, где ключ - это название маршрута,
                        // а значение - это указатель на этот маршрут в deque<Bus> buses_

    // Для каждой остановки маршрута добавляем указатель на этот маршрут в хеш-таблицу stop_to_buses_
    for (const auto& stop_ptr : buses_.back().stops) {
        if (stop_ptr) { // Если указатель на остановку не равен nullptr, то добавляем указатель на маршрут в множество маршрутов,
                        // проходящих через эту остановку в хеш-таблице stop_to_buses_
            stop_to_buses_[stop_ptr].insert(&buses_.back());
        }
    }
}

const tc::domain::Stop* tc::TransportCatalogue::FindStop(std::string_view name) const {
    auto it = stopname_to_stop_.find(name);
    if (it != stopname_to_stop_.end())
    { // Если ключ найден в хеш-таблице stopname_to_stop_, то возвращаем указатель на остановку, который соответствует
      // этому ключу
        return it->second;
    }
    return nullptr; // Если ключ не найден в хеш-таблице stopname_to_stop_, то возвращаем nullptr, что означает, что
                    // остановка не найдена
}

const tc::domain::Bus* tc::TransportCatalogue::FindBus(std::string_view name) const {
    auto it = busname_to_bus_.find(name);
    if (it != busname_to_bus_.end())
    { //  Если ключ найден в хеш-таблице busname_to_bus_, то возвращаем указатель на маршрут, который соответствует
      //  этому
        return it->second;
    }
    return nullptr; // Если ключ не найден в хеш-таблице busname_to_bus_, то возвращаем nullptr, что означает, что
                    // маршрут не найден
}

// Получает информацию о маршруте
tc::domain::BusInfo tc::TransportCatalogue::GetBusInfo(const std::string_view name) const {
    const tc::domain::Bus* bus = FindBus(name);
    if (!bus) {
        return {0, 0, 0.0, 0.0}; // Если маршрут не найден, возвращаем BusInfo с нулевыми значениями
    }

    std::unordered_set<std::string_view> unique_stops;
    double route_length_fact = 0.0;
    double route_length_geo = 0.0;

    // Проходим по всем остановкам маршрута и добавляем их названия в множество unique_stops для подсчёта количества
    // уникальных остановок.
    for (size_t i = 0; i < bus->stops.size(); ++i) {
        const tc::domain::Stop *stop = bus->stops[i]; // Получаем указатель на остановку по индексу i в векторе stops_ маршрута
        // Если указатель на остановку не равен nullptr, то добавляем название этой остановки в множество unique_stops
        if (stop){ 
            unique_stops.insert(stop->name);
            // Если указатель на остановку не равен nullptr и это не первая остановка маршрута, то вычисляем расстояние
            // от предыдущей остановки до текущей остановки и добавляем это расстояние к общей длине маршрута
            // route_length
            if (i > 0 && bus->stops[i - 1]) {
                // Получаем расстояние от предыдущей остановки до текущей остановки с помощью метода GetDistance
                // и добавляем его к общей длине маршрута route_length. Если расстояние не найдено, то добавляем 0.0
                route_length_fact += GetDistance(bus->stops[i - 1], stop);
                // Вычисляем географическое расстояние от предыдущей остановки до текущей остановки с помощью функции ComputeDistance 
                // из модуля geo и добавляем его к общей географической длине маршрута route_length_geo
                route_length_geo += geo::ComputeDistance(bus->stops[i - 1]->coordinates, stop->coordinates); 
            }
        }
    }

    // Новый формат ответа на запрос информации об автобусе: Bus X: R stops on route, U unique stops, L route length, C curvature
    // C curvature - это извилистость, то есть отношение фактической длины маршрута к географическому расстоянию. 
    // Фактическая длина маршрута — это L. Географическое расстояние — это длина маршрута, 
    // которая вычислялась в предыдущих заданиях. Таким образом, C — вещественное число, как правило, большее единицы. 
    double curvature = route_length_fact / route_length_geo; // Вычисляем извилистость маршрута как отношение фактической длины маршрута к географическому расстоянию

    return {bus->stops.size(), unique_stops.size(), route_length_fact, curvature}; 
}

// Получает множество указателей на маршруты, которые проходят через остановку с данным именем
const std::unordered_set<const tc::domain::Bus*>& tc::TransportCatalogue::GetBusesByStop(std::string_view stop_name) const {
    // Статическая константная переменная для хранения пустого множества указателей на маршруты, 
    // которая возвращается, если остановка не найдена или через неё не проходит ни один маршрут
    static const std::unordered_set<const tc::domain::Bus*> empty_set; 
   
    const tc::domain::Stop* stop = FindStop(stop_name);
    if (!stop) {
        return empty_set;
    }
    auto it = stop_to_buses_.find(stop);
    if (it != stop_to_buses_.end()) {
        return it->second;
    }
    return empty_set;
}

// Устанавливает расстояние от остановки from до остановки to в хеш-таблице stop_distances_
void tc::TransportCatalogue::SetDistance(const tc::domain::Stop* from, const tc::domain::Stop* to, double distance) {
    if (from == nullptr || to == nullptr) {
        return; 
    }
    stop_distances_[{from, to}] = distance;
}

// Получает расстояние от остановки from до остановки to из хеш-таблицы stop_distances_.
// Если расстояние от from до to не найдено, то ищет расстояние от to до from и возвращает его, 
// если оно найдено. Если расстояние не найдено в обоих направлениях, то возвращает 0.0
double tc::TransportCatalogue::GetDistance(const tc::domain::Stop* from, const tc::domain::Stop* to) const {
    auto it = stop_distances_.find({from, to});
    if (it != stop_distances_.end()) {
        return it->second; // Если расстояние от from до to найдено, возвращаем его значение
    }
    it = stop_distances_.find({to, from});
    if (it != stop_distances_.end()) {
        return it->second; // Если расстояние от to до from найдено, возвращаем его значение
    }
    return 0.0; // Если расстояние не найдено в обоих направлениях, возвращаем 0.0
}