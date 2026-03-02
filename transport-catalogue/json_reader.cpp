/*
 * Код наполнения транспортного справочника данными из JSON,
 * а также код обработки запросов к базе и формирование массива ответов в формате JSON
*/
#include "json_reader.h"
#include <algorithm>
#include <iterator>
#include <sstream> // Add this at the top of the file to fix E0070

namespace tc {
    namespace json_reader {
        JsonReader::JsonReader(tc::TransportCatalogue& catalogue, tc::renderer::MapRenderer& map_renderer)
            : catalogue_(catalogue), map_renderer_(map_renderer) {
        }

        /* Пример input.json:
        {
          "base_requests": [
            {
              "type": "Bus",
              "name": "114",
              "stops": ["Морской вокзал", "Ривьерский мост"],
              "is_roundtrip": false
            },
            {
              "type": "Stop",
              "name": "Ривьерский мост",
              "latitude": 43.587795,
              "longitude": 39.716901,
              "road_distances": {"Морской вокзал": 850}
            },
            {
              "type": "Stop",
              "name": "Морской вокзал",
              "latitude": 43.581969,
              "longitude": 39.719848,
              "road_distances": {"Ривьерский мост": 850}
            }
          ],
          "stat_requests": [
            { "id": 1, "type": "Stop", "name": "Ривьерский мост" },
            { "id": 2, "type": "Bus", "name": "114" }
          ]
        }
        */
        void JsonReader::ReadJson(std::istream& input) {
            document_ = json::Load(input); // Загружаем JSON-документ из входного потока
            //json::Print(document_, std::cerr); // Выводим JSON-документ в стандартный поток ошибок для проверки корректности загрузки
        }

        // Здесь будет код для обработки запросов на создание базы данных и заполнения транспортного справочника
        // Массив base_requests содержит информацию об автобусных маршрутах и остановках в произвольном порядке. 
        // Обработайте его в два прохода: сначала описания остановок, а затем — описания маршрутов.
        // Наполняет данными транспортный справочник, используя запросы из массива base_requests в JSON-документе document_ 
        void JsonReader::ProcessBaseRequests() {
            // Первый проход по командам Stop для добавления остановок с координатами    
            for(const auto& request : document_.GetRoot().AsMap().at("base_requests").AsArray()) {
                const auto& type = request.AsMap().at("type").AsString();
                if (type == "Stop") {
                    // Здесь будет код для обработки запросов на создание остановок и добавление их в транспортный справочник
                    tc::domain::Stop stop{
                        request.AsMap().at("name").AsString(),
                        {
                            request.AsMap().at("latitude").AsDouble(),
                            request.AsMap().at("longitude").AsDouble()
                        }
                    };
                    catalogue_.AddStop(std::move(stop));
                }
            }

            // Второй проход по командам Stop для добавления расстояний до соседних остановок
            for (const auto& request : document_.GetRoot().AsMap().at("base_requests").AsArray()) {
                const auto& type = request.AsMap().at("type").AsString();
                if (type == "Stop") {
                    const auto& stop_name = request.AsMap().at("name").AsString();
                    const auto* stop_ptr = catalogue_.FindStop(stop_name);
                    if (!stop_ptr) {
                        continue; // Если остановка не найдена, пропускаем эту команду
                    }
                    const auto& road_distances = request.AsMap().at("road_distances").AsMap();
                    for (const auto& [neighbor_stop_name, distance_node] : road_distances) {
                        const auto* neighbor_stop_ptr = catalogue_.FindStop(neighbor_stop_name);
                        if (!neighbor_stop_ptr) {
                            continue; // Если соседняя остановка не найдена, пропускаем эту часть данных
                        }
                        double distance = distance_node.AsDouble();
                        catalogue_.SetDistance(stop_ptr, neighbor_stop_ptr, distance);
                    }
                }
            }

            // Затем обрабатываем все команды Bus, чтобы добавить все маршруты в транспортный справочник
            for (const auto& request : document_.GetRoot().AsMap().at("base_requests").AsArray()) {
                const auto& type = request.AsMap().at("type").AsString();
                if (type == "Bus") {
                    // Здесь будет код для обработки запросов на создание маршрутов и добавление их в транспортный справочник
                    tc::domain::Bus bus{
                        request.AsMap().at("name").AsString(),
                        {},
                        request.AsMap().at("is_roundtrip").AsBool()
                    };
                    const auto& stops_array = request.AsMap().at("stops").AsArray();

                    // Заполняем вектор указателей на остановки маршрута
                    // Если маршрут кольцевой, то добавляем остановки в порядке их следования
                    if (request.AsMap().at("is_roundtrip").AsBool()) { 
                        for (const auto& stop_node : stops_array) {
                            const auto& stop_name = stop_node.AsString();
                            const auto* stop_ptr = catalogue_.FindStop(stop_name);
                            if (stop_ptr) {
                                bus.stops.push_back(stop_ptr); // Если остановка найдена, добавляем её указатель в вектор stops_ маршрута
                            }
                            else {
                                bus.stops.push_back(nullptr); // Если остановка не найдена, добавляем nullptr в вектор stops_ маршрута
                            }
                        }
                    } else { // Если маршрут не кольцевой, то добавляем остановки в порядке их следования,
                    // а затем в обратном порядке, исключая последнюю остановку, которая уже была добавлена
                        for (const auto& stop_node : stops_array) {
                            const auto& stop_name = stop_node.AsString();
                            const auto* stop_ptr = catalogue_.FindStop(stop_name);
                            if (stop_ptr) {
                                bus.stops.push_back(stop_ptr);
                            } else {
                                bus.stops.push_back(nullptr);
                            }
                        }
                        for (auto it = stops_array.rbegin() + 1; it != stops_array.rend(); ++it) {
                            const auto& stop_name = it->AsString();
                            const auto* stop_ptr = catalogue_.FindStop(stop_name);
                            if (stop_ptr) {
                                bus.stops.push_back(stop_ptr);
                            } else {
                                bus.stops.push_back(nullptr);
                            }
                        }
                    }
                    catalogue_.AddBus(std::move(bus));
                }
            }
        }

        // Обрабатываем настройки визуализации карты, если они есть в JSON
        void JsonReader::ProcessRenderSettings(){
            /* JsonReader::ProcessRenderSettings() должен считать из словаря render_settings настройки визуализации,
            нужные модулю map_renderer. Настройки визуализации нужны только map_renderer. 
            Поэтому структуру, которая их хранит, следует разместить в map_renderer.
            Тогда его не придётся изменять, если решите сменить формат хранения настроек с JSON на XML.
            Нет зависимости — нет причин для изменений.
            
            Структура словаря render_settings:
            {
                "width": 600,
                "height": 400,
                "padding": 50,
                "stop_radius": 5,
                "line_width": 14,
                "bus_label_font_size": 20,
                "bus_label_offset": [
                  7,
                  15
                ],
                "stop_label_font_size": 20,
                "stop_label_offset": [
                  7,
                  -3
                ],
                "underlayer_color": [
                  255,
                  255,
                  255,
                  0.85
                ],
                "underlayer_width": 3,
                "color_palette": [
                  "green",
                  [255, 160, 0],
                  "red"
                ]
            }

            width и height — ширина и высота изображения в пикселях. Вещественное число в диапазоне от 0 до 100000.
            padding — отступ краёв карты от границ SVG-документа. Вещественное число не меньше 0 и меньше min(width, height)/2.
            stop_radius — радиус окружностей, которыми обозначаются остановки. Вещественное число в диапазоне от 0 до 100000.
            line_width — толщина линий, которыми рисуются автобусные маршруты. Вещественное число в диапазоне от 0 до 100000.            
            bus_label_font_size — размер текста, которым написаны названия автобусных маршрутов. Целое число в диапазоне от 0 до 100000.
            bus_label_offset — смещение надписи с названием маршрута относительно координат конечной остановки на карте. Массив из двух элементов типа double. Задаёт значения свойств dx и dy SVG-элемента <text>. Элементы массива — числа в диапазоне от –100000 до 100000.
            stop_label_font_size — размер текста, которым отображаются названия остановок. Целое число в диапазоне от 0 до 100000.
            stop_label_offset — смещение названия остановки относительно её координат на карте. Массив из двух элементов типа double. Задаёт значения свойств dx и dy SVG-элемента <text>. Числа в диапазоне от –100000 до 100000.
            underlayer_color — цвет подложки под названиями остановок и маршрутов. Формат хранения цвета будет ниже.
            underlayer_width — толщина подложки под названиями остановок и маршрутов. Задаёт значение атрибута stroke-width элемента <text>. Вещественное число в диапазоне от 0 до 100000.
            color_palette — цветовая палитра. Непустой массив.
            
            Цвет можно указать в одном из следующих форматов:
            - в виде строки, например, "red" или "black";
            - в массиве из трёх целых чисел диапазона [0, 255]. Они определяют r, g и b компоненты цвета в формате svg::Rgb. Цвет [255, 16, 12] нужно вывести в SVG как rgb(255,16,12);
            - в массиве из четырёх элементов: три целых числа в диапазоне от [0, 255] и одно вещественное число в диапазоне от [0.0, 1.0]. Они задают составляющие red, green, blue и opacity цвета формата svg::Rgba. Цвет, заданный как [255, 200, 23, 0.85], должен быть выведен в SVG как rgba(255,200,23,0.85).
            
            Гарантируется, что каждый цвет задан в одном из этих трёх форматов.
            */
            if (document_.GetRoot().AsMap().count("render_settings") > 0) {
                const auto& render_settings_Dict = document_.GetRoot().AsMap().at("render_settings").AsMap();
                renderer::RenderSettings render_settings_struct; // Создаем структуру для хранения настроек визуализации карты, которая будет передана в map_renderer
                
                render_settings_struct.width = render_settings_Dict.at("width").AsDouble();
                render_settings_struct.height = render_settings_Dict.at("height").AsDouble();
                render_settings_struct.padding = render_settings_Dict.at("padding").AsDouble();
                render_settings_struct.stop_radius = render_settings_Dict.at("stop_radius").AsDouble();
                render_settings_struct.line_width = render_settings_Dict.at("line_width").AsDouble();                
                render_settings_struct.bus_label_font_size = render_settings_Dict.at("bus_label_font_size").AsInt();
                render_settings_struct.bus_label_offset = {
                    render_settings_Dict.at("bus_label_offset").AsArray()[0].AsDouble(),
                    render_settings_Dict.at("bus_label_offset").AsArray()[1].AsDouble()
                };
                render_settings_struct.stop_label_font_size = render_settings_Dict.at("stop_label_font_size").AsInt();
                render_settings_struct.stop_label_offset = {
                    render_settings_Dict.at("stop_label_offset").AsArray()[0].AsDouble(),
                    render_settings_Dict.at("stop_label_offset").AsArray()[1].AsDouble()
                };
                
                if(render_settings_Dict.at("underlayer_color").IsString()) {
                    render_settings_struct.underlayer_color = render_settings_Dict.at("underlayer_color").AsString();
                } else if(render_settings_Dict.at("underlayer_color").IsArray()) {
                    const auto& color_array = render_settings_Dict.at("underlayer_color").AsArray();
                    if(color_array.size() == 3) {
                        render_settings_struct.underlayer_color = svg::Rgb{
                            static_cast<uint8_t>(color_array[0].AsInt()),
                            static_cast<uint8_t>(color_array[1].AsInt()),
                            static_cast<uint8_t>(color_array[2].AsInt())
                        };
                    } else if(color_array.size() == 4) {
                        render_settings_struct.underlayer_color = svg::Rgba{
                            static_cast<uint8_t>(color_array[0].AsInt()),
                            static_cast<uint8_t>(color_array[1].AsInt()),
                            static_cast<uint8_t>(color_array[2].AsInt()),
                            color_array[3].AsDouble()
                        };
                    }
                }

                render_settings_struct.underlayer_width = render_settings_Dict.at("underlayer_width").AsDouble();
                
                for (const auto& color : render_settings_Dict.at("color_palette").AsArray()) {
                    if(color.IsString()) {
                        render_settings_struct.color_palette.push_back(color.AsString());
                    } else if(color.IsArray()) {
                        const auto& color_array = color.AsArray();
                        if(color_array.size() == 3) {
                            render_settings_struct.color_palette.push_back(svg::Rgb{
                                static_cast<uint8_t>(color_array[0].AsInt()),
                                static_cast<uint8_t>(color_array[1].AsInt()),
                                static_cast<uint8_t>(color_array[2].AsInt())
                            });
                        } else if(color_array.size() == 4) {
                            render_settings_struct.color_palette.push_back(svg::Rgba{
                                static_cast<uint8_t>(color_array[0].AsInt()),
                                static_cast<uint8_t>(color_array[1].AsInt()),
                                static_cast<uint8_t>(color_array[2].AsInt()),
                                color_array[3].AsDouble()
                            });
                        }
                    }
                }

                map_renderer_.SetRenderSettings(render_settings_struct); 
            }


        }

        void JsonReader::ProcessStatRequests() {
            /* Пример output.json:
            [
                {
                    "buses": [
                        "114"
                    ],
                    "request_id": 1
                },
                {
                    "curvature": 1.23199,
                    "request_id": 2,
                    "route_length": 1700,
                    "stop_count": 3,
                    "unique_stop_count": 2
                }
            ]
            */
            // Здесь будет код для обработки запросов на получение статистики и формирования ответов в виде JSON
            // В выходном JSON-массиве на каждый запрос stat_requests должен быть ответ в виде словаря с обязательным ключом request_id. 
            // Значение ключа должно быть равно id соответствующего запроса. В словаре возможны и другие ключи, специфичные для конкретного типа ответа.
            // Порядок следования ответов на запросы в выходном массиве должен совпадать с порядком запросов в массиве stat_requests.

            std::vector<json::Node> responses; // массив ответов в JSON-документе
            for (const auto& request : document_.GetRoot().AsMap().at("stat_requests").AsArray()) {
                const auto& type = request.AsMap().at("type").AsString();
                int request_id = request.AsMap().at("id").AsInt();
                
                // Здесь будет код для обработки запросов на получение информации об остановке и формирование ответа в виде JSON
                if (type == "Stop") {                    
                    json::Dict response;
                    response["request_id"] = request_id;
                    const auto& stop_name = request.AsMap().at("name").AsString();
                    if (catalogue_.FindStop(stop_name) == nullptr) {
                        // add Not found error message to response
                        std::string error_message = "not found";
                        response["error_message"] = error_message;
                    }
                    else {
                        auto buses = catalogue_.GetBusesByStop(stop_name);
                        if (buses.empty()) {
                            response["buses"] = json::Array{}; // Пустой массив, если через остановку не проходит ни один маршрут
                        }
                        else {
                            // Собираем имена маршрутов и сортируем их по алфавиту
                            std::vector<std::string> sorted_bus_names;
                            for (const auto& bus : buses) {
                                sorted_bus_names.push_back(bus->name);
                            }
                            std::sort(sorted_bus_names.begin(), sorted_bus_names.end());

                            json::Array bus_names;
                            for (const auto& name : sorted_bus_names) {
                                bus_names.push_back(name);
                            }
                            response["buses"] = bus_names; // Массив названий маршрутов, проходящих через эту остановку
                        }
                    }
                    responses.push_back(response); // Добавляем ответ в массив ответов
                }
                // Здесь будет код для обработки запросов на получение информации о маршруте и формирование ответа в виде JSON
                else if (type == "Bus") {                    
                    json::Dict response;
                    response["request_id"] = request_id;
                    const auto& bus_name = request.AsMap().at("name").AsString();
                    tc::domain::BusInfo bus_info = catalogue_.GetBusInfo(bus_name);
                    if (bus_info.stop_count == 0) {
                        std::string error_message = "not found";
                        response["error_message"] = error_message;
                    }
                    else {
                        response["stop_count"] = static_cast<int>(bus_info.stop_count);
                        response["unique_stop_count"] = static_cast<int>(bus_info.unique_stop_count);
                        response["route_length"] = bus_info.route_length;
                        response["curvature"] = bus_info.curvature;
                    }
                    responses.push_back(response); // Добавляем ответ в массив ответов
                }
                // Здесь будет код для обработки запросов на визуализацию карты и формирование ответа в виде JSON
                else if (type == "Map") {
                    json::Dict response;
                    response["request_id"] = request_id;
                    std::ostringstream svg_output; // Строковый поток для хранения SVG-кода карты, который будет добавлен в ответ на запрос визуализации карты

                    // Рисуем маршруты на карте, добавляя SVG-элементы в svg_document_ внутри map_renderer
                    map_renderer_.AddBusesRoutesToSVG();

                    // Получаем SVG-документ из map_renderer и выводим его в строковый поток
                    map_renderer_.GetSVGDocument().Render(svg_output);
                    
                    // Получаем строку с SVG-кодом из строкового потока. 
                    // Следующие спецсимволы при выводе строк в JSON нужно экранировать: 
                    std::string svg_string = svg_output.str();
                    
                    // Добавляем SVG-код карты в ответ, экранируя специальные символы для корректного отображения 
                    // в JSON (двойные кавычки ", обратный слэш \, символы возврата каретки и перевода строки)
                    response["map"] = json::Node(svg_string); 
                    
                    responses.push_back(response); // Добавляем ответ в массив ответов
                }
            }
            response_doc = json::Document{responses};
        }
             
        // Здесь будет код для вывода ответов в виде JSON в выходной поток
        void JsonReader::PrintJson(std::ostream & output) const {
            json::Print(response_doc, output); // Выводим JSON-документ в указанный выходной поток
        }
    } // namespace json_reader
} // namespace tc