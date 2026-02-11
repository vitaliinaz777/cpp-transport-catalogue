#include "stat_reader.h"
#include <sstream> // для std::istringstream
#include <cctype> // для std::isspace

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
        output << transport_catalogue.GetBusInfo(name) << std::endl; // Получаем информацию о маршруте и выводим её в поток output
    } else if (command == "Stop") {
        output << transport_catalogue.GetStopInfo(name) << std::endl; // Получаем информацию об остановке и выводим её в поток output
    }
}
