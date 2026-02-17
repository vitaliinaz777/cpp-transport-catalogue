#include "stat_reader.h"
#include <sstream> // для std::istringstream
#include <cctype> // для std::isspace
#include <algorithm>

void tc::stat_reader::ParseAndPrintStat(const TransportCatalogue& transport_catalogue, std::string_view request,
                       std::ostream& output) {
    std::istringstream iss{std::string{request}}; // Создаем строковый поток для парсинга запроса
    std::string command; // Команда из запроса (например, "Bus" или "Stop")
    std::string name; // Название маршрута или остановки из запроса
    
    // Считываем команду и название из запроса. 
    //Команда - это первое слово в запросе, а название - это всё остальное после команды.
    iss >> command;
    std::getline(iss, name);
    
    // Удаляем ведущие пробелы из названия, если они есть
    while (!name.empty() && std::isspace(name.front())) {
        name.erase(name.begin());
    }

    if (command == "Bus") {
        tc::BusInfo bus_info = transport_catalogue.GetBusInfo(name);
        // Если количество остановок на маршруте равно нулю, значит маршрут не найден
        if (bus_info.stop_count == 0) { 
            output << "Bus " << name << ": not found" << std::endl;
        }
        // Если маршрут найден, выводим информацию о маршруте в формате: 
        // "Bus {name}: {stop_count} stops on route, {unique_stop_count} unique stops, {route_length} route length, {curvature} curvature"
        else {
            output << "Bus " << name << ": "
                   << bus_info.stop_count << " stops on route, "
                   << bus_info.unique_stop_count << " unique stops, "
                   << std::setprecision(6) << bus_info.route_length << " route length, "
                   << std::setprecision(6) << bus_info.curvature << " curvature"
                   << std::endl;
        }
    } else if (command == "Stop") {
        // Если остановка не найдена, то FindStop вернет nullptr и мы выведем сообщение о том, что остановка не найдена
        if( transport_catalogue.FindStop(name) == nullptr){ 
            output << "Stop " << name << ": not found" << std::endl; 
        }
        // Если множество названий маршрутов, проходящих через эту остановку, пустое, значит через неё не проходит ни один маршрут
        else if (transport_catalogue.GetBusesByStop(name).empty()) { 
            output << "Stop " << name << ": no buses" << std::endl;
        }
        // Если через остановку проходят маршруты, выводим информацию об остановке
        else {
            // Получаем множество указателей на маршруты, которые проходят через эту остановку
            auto buses = transport_catalogue.GetBusesByStop(name); 
            
            // Создаём множество для хранения названий маршрутов, которые проходят через эту остановку
            std::unordered_set<std::string_view> bus_names;
            for (const auto& bus : buses) {
                bus_names.insert(bus->name);
            }

            std::vector<std::string_view> sorted_buses(bus_names.begin(), bus_names.end()); 
            std::sort(sorted_buses.begin(), sorted_buses.end()); 
            
            output << "Stop " << name << ": buses";
            for (const auto& bus_name : sorted_buses) {
                output << " " << bus_name;
            }
            output << std::endl;
        }
    }
}
