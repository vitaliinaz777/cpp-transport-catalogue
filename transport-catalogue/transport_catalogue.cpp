#include "transport_catalogue.h"
#include <unordered_set>
#include <sstream>
#include <iomanip>
#include <algorithm>

// using namespace tc;

void tc::TransportCatalogue::AddStop(const Stop& stop) {
    stops_.push_back(stop);
    stopname_to_stop_[stops_.back().name] =
        &stops_.back(); // Добавляем в хеш-таблицу stopname_to_stop_ пару ключ-значение, где ключ - это название
                        // остановки, а значение - это указатель на эту остановку в deque<Stop> stops_
}

void tc::TransportCatalogue::AddBus(const Bus& bus) {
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

const tc::Stop* tc::TransportCatalogue::FindStop(std::string_view name) const {
    auto it = stopname_to_stop_.find(name);
    if (it != stopname_to_stop_.end())
    { // Если ключ найден в хеш-таблице stopname_to_stop_, то возвращаем указатель на остановку, который соответствует
      // этому ключу
        return it->second;
    }
    return nullptr; // Если ключ не найден в хеш-таблице stopname_to_stop_, то возвращаем nullptr, что означает, что
                    // остановка не найдена
}

const tc::Bus* tc::TransportCatalogue::FindBus(std::string_view name) const {
    auto it = busname_to_bus_.find(name);
    if (it != busname_to_bus_.end())
    { //  Если ключ найден в хеш-таблице busname_to_bus_, то возвращаем указатель на маршрут, который соответствует
      //  этому
        return it->second;
    }
    return nullptr; // Если ключ не найден в хеш-таблице busname_to_bus_, то возвращаем nullptr, что означает, что
                    // маршрут не найден
}

// Получает информацию о маршруте, setprecision(6) для 6 значащих цифр
tc::BusInfo tc::TransportCatalogue::GetBusInfo(const std::string_view name) const {
    const tc::Bus* bus = FindBus(name);
    if (!bus) {
        return {nullptr, 0, 0, 0.0}; // Если маршрут не найден, возвращаем структуру BusInfo с нулевыми значениями для, указателя количества
                         // остановок, уникальных остановок и длины маршрута
    }

    std::unordered_set<std::string_view> unique_stops;
    double route_length = 0.0;

    // Проходим по всем остановкам маршрута и добавляем их названия в множество unique_stops для подсчёта количества
    // уникальных остановок.
    for (size_t i = 0; i < bus->stops.size(); ++i) {
        const Stop *stop = bus->stops[i]; // Получаем указатель на остановку по индексу i в векторе stops_ маршрута
        // Если указатель на остановку не равен nullptr, то добавляем название этой остановки в множество unique_stops
        if (stop){ 
            unique_stops.insert(stop->name);
            // Если указатель на остановку не равен nullptr и это не первая остановка маршрута, то вычисляем расстояние
            // от предыдущей остановки до текущей остановки и добавляем это расстояние к общей длине маршрута
            // route_length
            if (i > 0 && bus->stops[i - 1]) { 
                route_length += geo::ComputeDistance(bus->stops[i - 1]->coordinates, stop->coordinates);
            }
        }
    }

    return {bus, bus->stops.size(), unique_stops.size(), route_length};
}

// Получает множество указателей на маршруты, которые проходят через остановку с данным именем
std::unordered_set<const tc::Bus*> tc::TransportCatalogue::GetBusesByStop(const std::string_view stop_name) const {
    const Stop* stop = FindStop(stop_name);
    if (!stop) {
        return {};
    }
    auto it = stop_to_buses_.find(stop);
    if (it != stop_to_buses_.end()) {
        return it->second;
    }
    return {};
}

// Получает информацию об остановке
tc::StopInfo tc::TransportCatalogue::GetStopInfo(const std::string_view name) const {
    const tc::Stop* stop = FindStop(name); // Получаем указатель на остановку по её названию с помощью метода FindStop
    if (!stop) {
        return {nullptr, {}}; // Если остановка не найдена, возвращаем структуру StopInfo с пустым названием и пустым множеством названий маршрутов
    }

    auto buses = GetBusesByStop(name);
    if (buses.empty()) {
        return {stop, {}}; // Если через остановку не проходит ни один маршрут, возвращаем структуру StopInfo с пустым множеством названий маршрутов
    }

    // Создаём хеш-таблицу для хранения названий маршрутов, которые проходят через эту остановку
    std::unordered_set<std::string_view> bus_names; 
    for (const auto& bus : buses) {
        bus_names.insert(bus->name); // Добавляем название маршрута в множество bus_names
    }

    return {stop, bus_names}; // Возвращаем структуру StopInfo с названием остановки и множеством названий маршрутов, которые проходят через эту остановку
}
