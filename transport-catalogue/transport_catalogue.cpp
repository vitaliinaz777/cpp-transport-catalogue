#include "transport_catalogue.h"
#include <unordered_set>
#include <sstream>
#include <iomanip>
#include <algorithm>

// using namespace tc;

void tc::TransportCatalogue::AddStop(Stop stop) {
    stops_.push_back(std::move(stop));
    stopname_to_stop_[stops_.back().name_] =
        &stops_.back(); // Добавляем в хеш-таблицу stopname_to_stop_ пару ключ-значение, где ключ - это название
                        // остановки, а значение - это указатель на эту остановку в deque<Stop> stops_
}

void tc::TransportCatalogue::AddBus(Bus bus) {
    buses_.push_back(std::move(bus));
    busname_to_bus_[buses_.back().name_] =
        &buses_.back(); // Добавляем в хеш-таблицу busname_to_bus_ пару ключ-значение, где ключ - это название маршрута,
                        // а значение - это указатель на этот маршрут в deque<Bus> buses_

    // Для каждой остановки маршрута добавляем указатель на этот маршрут в хеш-таблицу stop_to_buses_
    for (const auto& stop_ptr : buses_.back().stops_) {
        if (stop_ptr) { // Если указатель на остановку не равен nullptr, то добавляем указатель на маршрут в множество маршрутов,
                        // проходящих через эту остановку в хеш-таблице stop_to_buses_
            stop_to_buses_[stop_ptr].insert(&buses_.back());
        }
    }
}

const tc::Stop* tc::TransportCatalogue::FindStop(std::string name) const {
    auto it = stopname_to_stop_.find(name);
    if (it != stopname_to_stop_.end())
    { // Если ключ найден в хеш-таблице stopname_to_stop_, то возвращаем указатель на остановку, который соответствует
      // этому ключу
        return it->second;
    }
    return nullptr; // Если ключ не найден в хеш-таблице stopname_to_stop_, то возвращаем nullptr, что означает, что
                    // остановка не найдена
}

const tc::Bus* tc::TransportCatalogue::FindBus(std::string name) const {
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
std::string tc::TransportCatalogue::GetBusInfo(std::string name) const {
    const tc::Bus* bus = FindBus(name);
    if (!bus) {
        return "Bus " + name + ": not found";
    }

    std::unordered_set<std::string_view> unique_stops;
    double route_length = 0.0;

    // Проходим по всем остановкам маршрута и добавляем их названия в множество unique_stops для подсчёта количества
    // уникальных остановок.
    for (size_t i = 0; i < bus->stops_.size(); ++i) {
        const Stop *stop = bus->stops_[i]; // Получаем указатель на остановку по индексу i в векторе stops_ маршрута
        // Если указатель на остановку не равен nullptr, то добавляем название этой остановки в множество unique_stops
        if (stop){ 
            unique_stops.insert(stop->name_);
            // Если указатель на остановку не равен nullptr и это не первая остановка маршрута, то вычисляем расстояние
            // от предыдущей остановки до текущей остановки и добавляем это расстояние к общей длине маршрута
            // route_length
            if (i > 0 && bus->stops_[i - 1]) { 
                route_length += geo::ComputeDistance(bus->stops_[i - 1]->coordinates_, stop->coordinates_);
            }
        }
    }

    std::ostringstream oss;
    oss << "Bus " << name << ": "
        << bus->stops_.size() << " stops on route, "
        << unique_stops.size() << " unique stops, "
        << std::setprecision(6) << route_length << " route length";
    return oss.str();
}

// Получает множество указателей на маршруты, которые проходят через остановку с данным именем
std::unordered_set<const tc::Bus*> tc::TransportCatalogue::GetBusesByStop(std::string stop_name) const {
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
std::string tc::TransportCatalogue::GetStopInfo(std::string name) const {
    const tc::Stop* stop = FindStop(name); // Получаем указатель на остановку по её названию с помощью метода FindStop
    if (!stop) {
        return "Stop " + name + ": not found";
    }

    auto buses = GetBusesByStop(name); // Получаем множество указателей на маршруты, которые проходят через эту остановку с помощью метода GetBusesByStop
    if (buses.empty()) {
        return "Stop " + name + ": no buses";
    }

    std::vector<std::string_view> bus_names; // Создаём вектор для хранения названий маршрутов, которые проходят через эту остановку
    for (const auto& bus : buses) {
        bus_names.push_back(bus->name_);
    }
    std::sort(bus_names.begin(), bus_names.end()); // Сортируем названия маршрутов в алфавитном порядке

    std::ostringstream oss; // Создаём поток для формирования строки с информацией об остановке
    oss << "Stop " << name << ": buses";
    for (const auto& bus_name : bus_names) {
        oss << " " << bus_name;
    }
    return oss.str();
}
