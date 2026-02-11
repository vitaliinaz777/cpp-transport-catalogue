#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "geo.h"
#include "transport_catalogue.h"

namespace tc {
namespace input_reader {

// Структура для хранения распарсенных данных из строки запроса на создание базы данных
struct CommandDescription {
    // Определяет, задана ли команда (поле command непустое)
    explicit operator bool() const {
        return !command.empty();
    }

    // Определяет, что команда не задана (поле command пустое)
    bool operator!() const {
        return !operator bool();
    }

    std::string command;      // Название команды
    std::string id;           // id маршрута или остановки
    std::string description;  // Параметры команды
};

// Класс для обработки запросов на заполнение транспортного справочника
class InputReader {
public:
    // Парсит строку в структуру CommandDescription и сохраняет результат в буфер commands_
    void ParseLine(std::string_view line);

    // Наполняет данными транспортный справочник, используя команды из буфера commands_
    void ApplyCommands(tc::TransportCatalogue& catalogue) const;

private:
    std::vector<CommandDescription> commands_; // буфер для хранения распарсенных команд на создание базы данных
};

} // namespace input_reader
} // namespace tc
