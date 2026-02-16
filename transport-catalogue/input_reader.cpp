#include "input_reader.h"

#include <algorithm>
#include <cassert>
#include <iterator>

namespace tc {
namespace input_reader {
namespace detail {


/**
 * Парсит строку вида "10.123,  -30.1837" и возвращает пару координат (широта, долгота)
 */
geo::Coordinates ParseCoordinates(std::string_view str) {
    static const double nan = std::nan("");

    auto not_space = str.find_first_not_of(' ');
    auto comma = str.find(',');

    if (comma == str.npos) {
        return {nan, nan};
    }

    auto not_space2 = str.find_first_not_of(' ', comma + 1);

    double lat = std::stod(std::string(str.substr(not_space, comma - not_space)));
    double lng = std::stod(std::string(str.substr(not_space2)));

    return {lat, lng};
}

/**
 * Удаляет пробелы в начале и конце строки
 */
std::string_view Trim(std::string_view string) {
    const auto start = string.find_first_not_of(' ');
    if (start == string.npos) {
        return {};
    }
    return string.substr(start, string.find_last_not_of(' ') + 1 - start);
}

/**
 * Разбивает строку string на n строк, с помощью указанного символа-разделителя delim
 */
std::vector<std::string_view> Split(std::string_view string, char delim) {
    std::vector<std::string_view> result;

    size_t pos = 0;
    while ((pos = string.find_first_not_of(' ', pos)) < string.length()) {
        auto delim_pos = string.find(delim, pos);
        if (delim_pos == string.npos) {
            delim_pos = string.size();
        }
        if (auto substr = Trim(string.substr(pos, delim_pos - pos)); !substr.empty()) {
            result.push_back(substr);
        }
        pos = delim_pos + 1;
    }

    return result;
}

/**
 * Парсит маршрут.
 * Для кольцевого маршрута (A>B>C>A) возвращает массив названий остановок [A,B,C,A]
 * Для некольцевого маршрута (A-B-C-D) возвращает массив названий остановок [A,B,C,D,C,B,A]
 */
std::vector<std::string_view> ParseRoute(std::string_view route) {
    if (route.find('>') != route.npos) {
        return Split(route, '>');
    }

    auto stops = Split(route, '-');
    std::vector<std::string_view> results(stops.begin(), stops.end());
    results.insert(results.end(), std::next(stops.rbegin()), stops.rend());

    return results;
}

// Парсит строку вида "Bus 256: Biryulyovo Zapadnoye > Biryusinka > Universam > Biryulyovo Tovarnaya > Biryulyovo Passazhirskaya > Biryulyovo Zapadnoye"
// или "Stop Biryulyovo Zapadnoye: 55.574371, 37.651700" и возвращает структуру CommandDescription с распарсенными данными
tc::input_reader::CommandDescription ParseCommandDescription(std::string_view line) {
    auto colon_pos = line.find(':'); // Находит позицию двоеточия, которое отделяет название команды от её параметров
    if (colon_pos == line.npos) { // Если двоеточия нет, то строка не соответствует формату и возвращаем пустой CommandDescription
        return {};
    }

    auto space_pos = line.find(' '); // Находит позицию первого пробела, который отделяет название команды от её идентификатора
    if (space_pos >= colon_pos) { // Если пробела нет или он находится после двоеточия, то строка не соответствует формату и возвращаем пустой CommandDescription
        return {};
    }

    auto not_space = line.find_first_not_of(' ', space_pos); // Находит позицию первого непробельного символа после пробела, который отделяет название команды от её идентификатора
    if (not_space >= colon_pos) { // Если непробельного символа нет или он находится после двоеточия, то строка не соответствует формату и возвращаем пустой CommandDescription
        return {};
    }

    // Если все проверки пройдены, то строка соответствует формату и возвращаем CommandDescription с распарсенными данными
    // command - это название команды (Bus или Stop)
    // id - это идентификатор маршрута или остановки (например, 256 для Bus 256 или Biryulyovo Zapadnoye для Stop Biryulyovo Zapadnoye)
    // description - это параметры команды (например, "Biryulyovo Zapadnoye > Biryusinka > Universam > Biryulyovo Tovarnaya > Biryulyovo Passazhirskaya > Biryulyovo Zapadnoye" для Bus 256 или "55.574371, 37.651700" для Stop Biryulyovo Zapadnoye)
    // В данном случае мы используем std::string для хранения данных в CommandDescription, чтобы избежать проблем с жизненным циклом строковых представлений (string_view), которые могут ссылаться на временные объекты или объекты, которые будут изменены после парсинга.
    // Если в будущем будет необходимо оптимизировать использование памяти, можно будет рассмотреть возможность использования string_view с правильным управлением жизненным циклом строк, на которые они ссылаются.
    // Важно отметить, что в данном случае мы не используем std::move для строк, так как они уже являются временными объектами, созданными в процессе парсинга, и их перемещение не даст дополнительной оптимизации.
    // Однако, если бы мы использовали строки, которые были созданы ранее и могли бы быть перемещены, то использование std::move было бы оправдано для оптимизации производительности.
    return {std::string(line.substr(0, space_pos)),
            std::string(line.substr(not_space, colon_pos - not_space)),
            std::string(line.substr(colon_pos + 1))};
}

} // namespace detail
} // namespace input_reader
} // namespace tc

// Парсит строку в структуру CommandDescription и сохраняет результат в commands_
void tc::input_reader::InputReader::ParseLine(std::string_view line) {
    auto command_description = detail::ParseCommandDescription(line); // Парсим строку и получаем CommandDescription с распарсенными данными
    if (command_description) { // Если команда задана (поле command не пустое), то сохраняем её в векторе commands_
        commands_.push_back(std::move(command_description));
    }
}


// Наполняет данными транспортный справочник, используя команды из commands_
void tc::input_reader::InputReader::ApplyCommands([[maybe_unused]] tc::TransportCatalogue& catalogue) const {
    // Сначала обрабатываем все команды Stop, чтобы добавить все остановки в транспортный справочник
    // Это необходимо, чтобы при обработке команд Bus все остановки уже были добавлены в транспортный справочник 
    // и можно было найти их указатели по названию для заполнения вектора stops_ маршрута
    // Проходим в два прохода по командам Stop, чтобы сначала добавить все остановки с координатами, а затем добавить расстояния до соседних остановок, которые могут быть определены позже в командах Stop
    
    // Первый проход по командам Stop для добавления остановок с координатами
    for(const auto& command : commands_) {
        if (command.command == "Stop") {
            // Парсим параметры команды Stop
            auto colon_pos = command.description.find(','); // Находим позицию запятой, которая отделяет широту от долготы
            if (colon_pos == command.description.npos) {
                continue; // Если запятой нет, то параметры команды некорректны и пропускаем эту команду
            }

            // Используем string_view на command.description напрямую, чтобы избежать
            // создания временных строк, на которые string_view из Trim может ссылаться
            // (dangling string_view при использовании substr(), который возвращает временную строку)
            std::string_view desc_view = command.description;
            auto lat_str = detail::Trim(desc_view.substr(0, colon_pos)); // Получаем строку с широтой и удаляем пробелы
            auto lng_str = detail::Trim(desc_view.substr(colon_pos + 1)); // Получаем строку с долготой и удаляем пробелы

            double lat = std::stod(std::string(lat_str)); // Преобразуем строку с широтой в число
            double lng = std::stod(std::string(lng_str)); // Преобразуем строку с долготой в число

            Stop stop{command.id, {lat, lng}}; // Создаем структуру Stop с распарсенными данными
            catalogue.AddStop(std::move(stop)); // Добавляем остановку в транспортный справочник
        }
    }

    // Второй проход по командам Stop для добавления расстояний до соседних остановок
    for(const auto& command : commands_) {
        if (command.command == "Stop") {
            // Парсим параметры команды Stop для получения расстояний до соседних остановок
            auto desc_view = std::string_view(command.description);
            auto distances_str = detail::Trim(desc_view.substr(desc_view.find(',') + 1)); // Получаем строку с расстояниями до соседних остановок и удаляем пробелы

            // Разбиваем строку с расстояниями на отдельные части вида "3900m to Marushkino"
            auto distance_parts = detail::Split(distances_str, ',');
            for (const auto& part : distance_parts) {
                auto to_pos = part.find("to"); // Находим позицию слова "to", которое отделяет расстояние от названия соседней остановки
                if (to_pos == part.npos) {
                    continue; // Если слова "to" нет, то часть строки некорректна и пропускаем её
                }

                auto distance_str = detail::Trim(part.substr(0, to_pos)); // Получаем строку с расстоянием и удаляем пробелы
                auto stop_name_str = detail::Trim(part.substr(to_pos + 2)); // Получаем строку с названием соседней остановки и удаляем пробелы

                double distance = std::stod(std::string(distance_str.substr(0, distance_str.size() - 1))); // Преобразуем строку с расстоянием в число, удаляя последний символ 'm'
                const Stop* from_stop = catalogue.FindStop(command.id); // Находим указатель на текущую остановку по её названию
                const Stop* to_stop = catalogue.FindStop(std::string(stop_name_str)); // Находим указатель на соседнюю остановку по её названию

                if (from_stop && to_stop) { // Если обе остановки найдены, то добавляем расстояние между ними в транспортный справочник
                    catalogue.SetDistance(from_stop, to_stop, distance); // Устанавливаем расстояние от from_stop до to_stop
                }
            }
        }
    }

    // Затем обрабатываем все команды Bus, чтобы добавить все маршруты в транспортный справочник
    for (const auto &command : commands_){
        if (command.command == "Bus"){
            // Парсим параметры команды Bus
            auto route_stops = detail::ParseRoute(command.description); // Разбиваем строку с описанием маршрута на названия остановок

            Bus bus;
            bus.name = command.id; // Устанавливаем название маршрута

            // Определяем, является ли маршрут кольцевым
            bool is_roundtrip = false;
            if (route_stops.size() >= 2 && route_stops.front() == route_stops.back() &&
                !std::equal(route_stops.begin(), route_stops.end(),
                            route_stops.rbegin())) // Если первая и последняя остановки совпадают, но маршрут не
                                                   // является палиндромом, то это кольцевой маршрут
            {
                is_roundtrip = true;
            }
            bus.is_roundtrip = is_roundtrip;

            // Заполняем вектор указателей на остановки маршрута
            for (const auto &stop_name : route_stops){
                auto stop_ptr = catalogue.FindStop(std::string(stop_name)); // Находим указатель на остановку по её названию
                if (stop_ptr){
                    bus.stops.push_back(stop_ptr); // Если остановка найдена, добавляем её указатель в вектор stops_ маршрута
                }else{
                    bus.stops.push_back(nullptr); // Если остановка не найдена, добавляем nullptr в вектор stops_ маршрута
                }
            }

            catalogue.AddBus(std::move(bus)); // Добавляем маршрут в транспортный справочник
        }
    }
}
