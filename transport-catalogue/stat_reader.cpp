#include "stat_reader.h"
#include <sstream> // для std::istringstream
#include <cctype> // для std::isspace
#include <algorithm>

void tc::stat_reader::ParseAndPrintStat(const TransportCatalogue& transport_catalogue, std::string_view request,
                       std::ostream& output) {
    // Реализуйте самостоятельно эту функцию, которая будет парсить строку запроса на получение информации о маршруте или остановке и
    // выводить результат в поток output.
    std::istringstream iss{std::string{request}}; // Создаем строковый поток для парсинга запроса
    std::string command; // Команда из запроса (например, "Bus" или "Stop")
    std::string name; // Название маршрута или остановки из запроса
    
    // Считываем команду и название из запроса. Команда - это первое слово в запросе, а название - это всё остальное после команды.
    iss >> command; // Считываем команду из запроса
    std::getline(iss, name); // Считываем название из запроса (всё остальное после команды)
    
    // Удаляем ведущие пробелы из названия, если они есть
    while (!name.empty() && std::isspace(name.front())) {
        name.erase(name.begin());
    }

    if (command == "Bus") {
        // Получаем информацию о маршруте и выводим её в поток output
        tc::BusInfo bus_info = transport_catalogue.GetBusInfo(name); // Получаем информацию о маршруте с помощью метода GetBusInfo
        
        if (bus_info.stop_count == 0) { // Если количество остановок на маршруте равно нулю, значит маршрут не найден
            output << "Bus " << name << ": not found" << std::endl; // Выводим сообщение о том, что маршрут не найден
        } 
        else {  // Если маршрут найден, выводим информацию о маршруте в формате: 
                // "Bus {name}: {stop_count} stops on route, {unique_stop_count} unique stops, {route_length} route length, {curvature} curvature"
            output << "Bus " << name << ": "
                   << bus_info.stop_count << " stops on route, "
                   << bus_info.unique_stop_count << " unique stops, "
                   << std::setprecision(6) << bus_info.route_length << " route length, "
                   << std::setprecision(6) << bus_info.curvature << " curvature"
                   << std::endl;
        }
    } else if (command == "Stop") {
        // Получаем информацию об остановке и выводим её в поток output
        tc::StopInfo stop_info = transport_catalogue.GetStopInfo(name); // Получаем информацию об остановке с помощью метода GetStopInfo
        
        if( stop_info.stop == nullptr) { // Если указатель на остановку равен nullptr, значит остановка не найдена
            output << "Stop " << name << ": not found" << std::endl; // Выводим сообщение о том, что остановка не найдена
        } 
        else if (stop_info.buses.empty()) { // Если множество названий маршрутов, проходящих через эту остановку, пустое, значит через неё не проходит ни один маршрут
            output << "Stop " << name << ": no buses" << std::endl; // Выводим сообщение о том, что через эту остановку не проходит ни один маршрут
        } 
        else { // Если через остановку проходят маршруты, выводим информацию об остановке 
            std::vector<std::string_view> sorted_buses(stop_info.buses.begin(), stop_info.buses.end()); // Создаем вектор для сортировки названий маршрутов
            std::sort(sorted_buses.begin(), sorted_buses.end()); // Сортируем названия маршрутов в алфавитном порядке
            
            output << "Stop " << name << ": buses"; // Выводим название остановки и слово "buses"
            for (const auto& bus_name : sorted_buses) {
                output << " " << bus_name;
            }
            output << std::endl;
        }
    }
}
