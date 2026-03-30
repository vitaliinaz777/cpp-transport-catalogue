/*
 * Код наполнения транспортного справочника данными из JSON,
 * а также код обработки запросов к базе и формирование массива ответов в формате JSON
*/

#include "json_reader.h"
#include <algorithm>
#include <iterator>
#include <sstream>

namespace tc {
namespace json_reader {
JsonReader::JsonReader(tc::TransportCatalogue& catalogue, tc::renderer::MapRenderer& map_renderer)
    : catalogue_(catalogue), map_renderer_(map_renderer) {
}

void JsonReader::ReadJson(std::istream& input) {
    document_ = json::Load(input); // Загружаем JSON-документ из входного потока
    //json::Print(document_, std::cerr); // Выводим JSON-документ в стандартный поток ошибок для проверки корректности загрузки
}

// Наполняет данными транспортный справочник, используя запросы из массива base_requests в JSON-документе document_ 
void JsonReader::ProcessBaseRequests() {
    AddStopsToCatalogue();
    AddBusesToCatalogue();            
}

// Обрабатываем настройки визуализации карты, если они есть в JSON
void JsonReader::ProcessRenderSettings() {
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

        if (render_settings_Dict.at("underlayer_color").IsString()) {
            render_settings_struct.underlayer_color = render_settings_Dict.at("underlayer_color").AsString();
        }
        else if (render_settings_Dict.at("underlayer_color").IsArray()) {
            const auto& color_array = render_settings_Dict.at("underlayer_color").AsArray();
            if (color_array.size() == 3) {
                render_settings_struct.underlayer_color = makeRGB(color_array);
            }
            else if (color_array.size() == 4) {
                render_settings_struct.underlayer_color = makeRGBA(color_array);
            }
        }

        render_settings_struct.underlayer_width = render_settings_Dict.at("underlayer_width").AsDouble();

        for (const auto& color : render_settings_Dict.at("color_palette").AsArray()) {
            if (color.IsString()) {
                render_settings_struct.color_palette.push_back(color.AsString());
            }
            else if (color.IsArray()) {
                const auto& color_array = color.AsArray();
                if (color_array.size() == 3) {
                    render_settings_struct.color_palette.push_back(makeRGB(color_array));
                }
                else if (color_array.size() == 4) {
                    render_settings_struct.color_palette.push_back(makeRGBA(color_array));
                }
            }
        }

        map_renderer_.SetRenderSettings(render_settings_struct);
    }
}

// Обрабатываем настройки маршрутизации, если они есть в JSON, и создаём маршрутизатор
void JsonReader::ProcessRoutingSettings() {
    if (document_.GetRoot().AsMap().count("routing_settings") > 0) {
        const auto& routing_settings_Dict = document_.GetRoot().AsMap().at("routing_settings").AsMap();
        tc::router::RoutingSettings settings;
        settings.bus_wait_time = routing_settings_Dict.at("bus_wait_time").AsInt();
        settings.bus_velocity = routing_settings_Dict.at("bus_velocity").AsDouble();
        transport_router_ = std::make_unique<tc::router::TransportRouter>(settings, catalogue_);
    }
}

// Обрабатываем запросы на получение информации об остановке, маршруте и визуализацию карты.
// Для этого используем json::Builder для формирования каждого ответа на запрос и добавляем
// эти ответы в массив responses, который затем сохраняем в response_doc
void JsonReader::ProcessStatRequests() {
    json::Builder builder; // Используем json::Builder для формирования массива ответов
    builder.StartArray();
    for (const auto& request : document_.GetRoot().AsMap().at("stat_requests").AsArray()) {
        const auto& type = request.AsMap().at("type").AsString();
        int request_id = request.AsMap().at("id").AsInt();

        // Здесь будет код для обработки запросов на получение информации об остановке и формирование ответа в виде JSON
        if (type == "Stop") {
            const auto& stop_name = request.AsMap().at("name").AsString();
            if (catalogue_.FindStop(stop_name) == nullptr) {
                builder.StartDict()
                    .Key("request_id").Value(request_id)
                    .Key("error_message").Value(std::string("not found"))
                    .EndDict();
            }
            else {
                auto buses = catalogue_.GetBusesByStop(stop_name);
                // Собираем имена маршрутов и сортируем их по алфавиту
                std::vector<std::string> sorted_bus_names;
                for (const auto& bus : buses) {
                    sorted_bus_names.push_back(bus->name);
                }
                std::sort(sorted_bus_names.begin(), sorted_bus_names.end());

                builder.StartDict()
                    .Key("request_id").Value(request_id)
                    .Key("buses").StartArray();
                for (const auto& name : sorted_bus_names) {
                    builder.Value(name);
                }
                builder.EndArray()
                    .EndDict();
            }
        }
        // Здесь будет код для обработки запросов на получение информации о маршруте и формирование ответа в виде JSON
        else if (type == "Bus") {
            const auto& bus_name = request.AsMap().at("name").AsString();
            tc::domain::BusInfo bus_info = catalogue_.GetBusInfo(bus_name);
            if (bus_info.stop_count == 0) {
                builder.StartDict()
                    .Key("request_id").Value(request_id)
                    .Key("error_message").Value(std::string("not found"))
                    .EndDict();
            }
            else {
                builder.StartDict()
                    .Key("request_id").Value(request_id)
                    .Key("stop_count").Value(static_cast<int>(bus_info.stop_count))
                    .Key("unique_stop_count").Value(static_cast<int>(bus_info.unique_stop_count))
                    .Key("route_length").Value(bus_info.route_length)
                    .Key("curvature").Value(bus_info.curvature)
                    .EndDict();
            }
        }
        // Здесь будет код для обработки запросов на визуализацию карты и формирование ответа в виде JSON
        else if (type == "Map") {
            std::ostringstream svg_output; // Строковый поток для хранения SVG-кода карты, который будет добавлен в ответ на запрос визуализации карты

            // Рисуем маршруты на карте, добавляя SVG-элементы в svg_document_ внутри map_renderer
            map_renderer_.AddBusesRoutesToSVG();

            // Получаем SVG-документ из map_renderer и выводим его в строковый поток
            map_renderer_.GetSVGDocument().Render(svg_output);

            std::string svg_string = svg_output.str();

            builder.StartDict()
                .Key("request_id").Value(request_id)
                .Key("map").Value(svg_string)
                .EndDict();
        }
        // Обработка запросов на построение маршрута между двумя остановками
        else if (type == "Route") {
            const auto& stop_from = request.AsMap().at("from").AsString();
            const auto& stop_to = request.AsMap().at("to").AsString();

            if (!transport_router_) {
                builder.StartDict()
                    .Key("request_id").Value(request_id)
                    .Key("error_message").Value(std::string("not found"))
                    .EndDict();
            }
            else {
                auto route_result = transport_router_->BuildOptimalRoute(stop_from, stop_to);
                if (!route_result) {
                    builder.StartDict()
                        .Key("request_id").Value(request_id)
                        .Key("error_message").Value(std::string("not found"))
                        .EndDict();
                }
                else {
                    builder.StartDict()
                        .Key("request_id").Value(request_id)
                        .Key("total_time").Value(route_result->total_time)
                        .Key("items").StartArray();

                    for (const auto& item : route_result->items) {
                        if (item.type == tc::router::RouteItem::Type::Wait) {
                            builder.StartDict()
                                .Key("type").Value(std::string("Wait"))
                                .Key("stop_name").Value(item.wait.stop_name)
                                .Key("time").Value(item.wait.time)
                                .EndDict();
                        }
                        else if (item.type == tc::router::RouteItem::Type::Bus) {
                            builder.StartDict()
                                .Key("type").Value(std::string("Bus"))
                                .Key("bus").Value(item.bus.bus_name)
                                .Key("span_count").Value(item.bus.span_count)
                                .Key("time").Value(item.bus.time)
                                .EndDict();
                        }
                    }

                    builder.EndArray()
                        .EndDict();
                }
            }
        }
    }
    response_doc_ = json::Document{ builder.EndArray().Build() };
}

void JsonReader::PrintJson(std::ostream& output) const {
    json::Print(response_doc_, output);
}

svg::Rgb JsonReader::makeRGB(const json::Array& color_array) {
    // если массив имеет 3 элемента, то это RGB-цвет
    if (color_array.size() != 3) {
        throw std::invalid_argument("Invalid RGB color array");
    }
    return svg::Rgb{
        static_cast<uint8_t>(color_array[0].AsInt()),
        static_cast<uint8_t>(color_array[1].AsInt()),
        static_cast<uint8_t>(color_array[2].AsInt())
    };
}

svg::Rgba JsonReader::makeRGBA(const json::Array& color_array) {
    // если массив имеет 4 элемента, то это RGBA-цвет
    if (color_array.size() != 4 || !color_array[3].IsDouble()) {
        throw std::invalid_argument("Invalid RGBA color array");
    }
    return svg::Rgba{
        static_cast<uint8_t>(color_array[0].AsInt()),
        static_cast<uint8_t>(color_array[1].AsInt()),
        static_cast<uint8_t>(color_array[2].AsInt()),
        color_array[3].AsDouble()
    };
}

void JsonReader::AddStopsToCatalogue() {
    // Первый проход по командам Stop для добавления остановок с координатами    
    for (const auto& request : document_.GetRoot().AsMap().at("base_requests").AsArray()) {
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
}

void JsonReader::AddBusesToCatalogue() {
    // Затем обрабатываем все команды Bus, чтобы добавить все маршруты в транспортный справочник.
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
            }
            // Если маршрут не кольцевой, то добавляем остановки в порядке их следования,
            // а затем в обратном порядке, исключая последнюю остановку, которая уже была добавлена
            else { 
                for (const auto& stop_node : stops_array) {
                    const auto& stop_name = stop_node.AsString();
                    const auto* stop_ptr = catalogue_.FindStop(stop_name);
                    if (stop_ptr) {
                        bus.stops.push_back(stop_ptr);
                    }
                    else {
                        bus.stops.push_back(nullptr);
                    }
                }
                for (auto it = stops_array.rbegin() + 1; it != stops_array.rend(); ++it) {
                    const auto& stop_name = it->AsString();
                    const auto* stop_ptr = catalogue_.FindStop(stop_name);
                    if (stop_ptr) {
                        bus.stops.push_back(stop_ptr);
                    }
                    else {
                        bus.stops.push_back(nullptr);
                    }
                }
            }
            catalogue_.AddBus(std::move(bus));
        }
    }
}
} // namespace json_reader
} // namespace tc