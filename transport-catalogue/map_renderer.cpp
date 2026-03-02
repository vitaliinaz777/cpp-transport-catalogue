/*
 * Код, отвечающий за визуализацию карты маршрутов в формате SVG.
 */
#include "map_renderer.h"
#include <map>

namespace tc {
namespace renderer {

// points_begin и points_end задают начало и конец интервала элементов geo::Coordinates
template <typename PointInputIt>
SphereProjector::SphereProjector(PointInputIt points_begin, PointInputIt points_end,
    double max_width, double max_height, double padding)
    : padding_(padding) //
{
    // Если точки поверхности сферы не заданы, вычислять нечего
    if (points_begin == points_end) {
        return;
    }

    // Находим точки с минимальной и максимальной долготой
    const auto [left_it, right_it] = std::minmax_element(
        points_begin, points_end,
        [](auto lhs, auto rhs) { return lhs.lng < rhs.lng; });
    min_lon_ = left_it->lng;
    const double max_lon = right_it->lng;

    // Находим точки с минимальной и максимальной широтой
    const auto [bottom_it, top_it] = std::minmax_element(
        points_begin, points_end,
        [](auto lhs, auto rhs) { return lhs.lat < rhs.lat; });
    const double min_lat = bottom_it->lat;
    max_lat_ = top_it->lat;

    // Вычисляем коэффициент масштабирования вдоль координаты x
    std::optional<double> width_zoom;
    if (!IsZero(max_lon - min_lon_)) {
        width_zoom = (max_width - 2 * padding) / (max_lon - min_lon_);
    }

    // Вычисляем коэффициент масштабирования вдоль координаты y
    std::optional<double> height_zoom;
    if (!IsZero(max_lat_ - min_lat)) {
        height_zoom = (max_height - 2 * padding) / (max_lat_ - min_lat);
    }

    if (width_zoom && height_zoom) {
        // Коэффициенты масштабирования по ширине и высоте ненулевые,
        // берём минимальный из них
        zoom_coeff_ = std::min(*width_zoom, *height_zoom);
    }
    else if (width_zoom) {
        // Коэффициент масштабирования по ширине ненулевой, используем его
        zoom_coeff_ = *width_zoom;
    }
    else if (height_zoom) {
        // Коэффициент масштабирования по высоте ненулевой, используем его
        zoom_coeff_ = *height_zoom;
    }
}


// Проецирует широту и долготу в координаты внутри SVG-изображения
svg::Point SphereProjector::operator()(geo::Coordinates coords) const {
    return {
        (coords.lng - min_lon_) * zoom_coeff_ + padding_,
        (max_lat_ - coords.lat) * zoom_coeff_ + padding_
    };
}

MapRenderer::MapRenderer(tc::TransportCatalogue& catalogue)
    : catalogue_(catalogue) {
}

void MapRenderer::SetRenderSettings(RenderSettings render_settings) {
    render_settings_ = render_settings;
}

void MapRenderer::AddBusesRoutesToSVG() {
    AddPolylines();
    AddBusLabels();
    AddStopCircles();
    AddStopLabels();
}

const svg::Document& MapRenderer::GetSVGDocument() const {
    return svg_document_;
}

void MapRenderer::AddPolylines() {
    const auto& buses = catalogue_.GetBuses();
    // Отсортировать маршруты в лексикографическом порядке по названиям
    std::deque<tc::domain::Bus> sorted_buses(buses.begin(), buses.end());
    std::sort(sorted_buses.begin(), sorted_buses.end(),
        [](const tc::domain::Bus& lhs, const tc::domain::Bus& rhs) {
            return lhs.name < rhs.name;
        });

    // Собираем координаты всех остановок всех маршрутов для единого проектора
    std::vector<geo::Coordinates> all_geo_coords;
    for (const auto& bus : sorted_buses) {
        for (const auto& stop : bus.stops) {
            if (stop) {
                all_geo_coords.push_back(stop->coordinates);
            }
        }
    }

    // Создаём единый проектор сферических координат на карту
    const SphereProjector proj{
        all_geo_coords.begin(), all_geo_coords.end(), render_settings_.width, render_settings_.height, render_settings_.padding
    };

    size_t color_index = 0; // Индекс цвета в палитре, увеличивается только для непустых маршрутов
    for (const auto& bus : sorted_buses) {
        if (bus.stops.empty()) {
            continue; // Не рисуем маршруты без остановок
        }

        // Проецируем и добавляем линии маршрута в svg_document_
        svg::Polyline route_line;
        for (const auto& stop : bus.stops) {
            if (stop) {
                const svg::Point screen_coord = proj(stop->coordinates);
                route_line.AddPoint(screen_coord);
            }
        }
        // Устанавливаем цвет и толщину линии маршрута
        const auto& color = render_settings_.color_palette[color_index % render_settings_.color_palette.size()];


        route_line.SetStrokeColor(color)
            .SetFillColor("none")
            .SetStrokeWidth(render_settings_.line_width)
            .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
            .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
        svg_document_.Add(route_line);
        ++color_index;
    }
}

void MapRenderer::AddBusLabels(){
    const auto& buses = catalogue_.GetBuses();
    std::deque<tc::domain::Bus> sorted_buses(buses.begin(), buses.end());
    std::sort(sorted_buses.begin(), sorted_buses.end(),
        [](const tc::domain::Bus& lhs, const tc::domain::Bus& rhs) {
            return lhs.name < rhs.name;
        });

    // Собираем координаты всех остановок всех маршрутов для единого проектора
    std::vector<geo::Coordinates> all_geo_coords;
    for (const auto& bus : sorted_buses) {
        for (const auto& stop : bus.stops) {
            if (stop) {
                all_geo_coords.push_back(stop->coordinates);
            }
        }
    }

    // Создаём единый проектор сферических координат на карту
    const SphereProjector proj{
        all_geo_coords.begin(), all_geo_coords.end(),
        render_settings_.width, render_settings_.height, render_settings_.padding
    };

    size_t color_index = 0;
    for (const auto& bus : sorted_buses) {
        if (bus.stops.empty()) {
            continue;
        }

        const auto& color = render_settings_.color_palette[color_index % render_settings_.color_palette.size()];

        // Лямбда для добавления пары подложка + надпись
        auto render_bus_label = [&](const svg::Point& point) {
            // Подложка
            svg::Text underlayer;
            underlayer.SetPosition(point)
                .SetOffset({ render_settings_.bus_label_offset.x, render_settings_.bus_label_offset.y })
                .SetFontSize(render_settings_.bus_label_font_size)
                .SetFontFamily("Verdana")
                .SetFontWeight("bold")
                .SetData(bus.name)
                .SetFillColor(render_settings_.underlayer_color)
                .SetStrokeColor(render_settings_.underlayer_color)
                .SetStrokeWidth(render_settings_.underlayer_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
            svg_document_.Add(underlayer);

            // Надпись
            svg::Text label;
            label.SetPosition(point)
                .SetOffset({ render_settings_.bus_label_offset.x, render_settings_.bus_label_offset.y })
                .SetFontSize(render_settings_.bus_label_font_size)
                .SetFontFamily("Verdana")
                .SetFontWeight("bold")
                .SetData(bus.name)
                .SetFillColor(color);
            svg_document_.Add(label);
        };

        // Первая конечная остановка — всегда первая остановка маршрута
        const svg::Point first_stop_point = proj(bus.stops.front()->coordinates);
        render_bus_label(first_stop_point);

        // Для некольцевого маршрута — вторая конечная (последняя остановка оригинального маршрута)
        if (!bus.is_roundtrip) {
            // В некольцевом маршруте stops содержит прямой + обратный путь,
            // поэтому последняя остановка прямого маршрута находится в середине
            const auto& second_terminal = bus.stops[bus.stops.size() / 2];
            if (second_terminal->name != bus.stops.front()->name) {
                const svg::Point second_stop_point = proj(second_terminal->coordinates);
                render_bus_label(second_stop_point);
            }
        }

        ++color_index;
    }
}

void MapRenderer::AddStopCircles(){
    const auto& buses = catalogue_.GetBuses();

    // Собираем все уникальные остановки, через которые проходит хотя бы один маршрут
    std::map<std::string_view, const tc::domain::Stop*> unique_stops;
    for (const auto& bus : buses) {
        if (bus.stops.empty()) {
            continue;
        }
        for (const auto& stop : bus.stops) {
            if (stop) {
                unique_stops[stop->name] = stop;
            }
        }
    }

    // Собираем координаты всех остановок для проектора
    std::vector<geo::Coordinates> all_geo_coords;
    for (const auto& [name, stop] : unique_stops) {
        all_geo_coords.push_back(stop->coordinates);
    }

    // Создаём единый проектор сферических координат на карту
    const SphereProjector proj{
        all_geo_coords.begin(), all_geo_coords.end(),
        render_settings_.width, render_settings_.height, render_settings_.padding
    };

    // Выводим кружки в порядке возрастания названия остановки (map уже отсортирован)
    for (const auto& [name, stop] : unique_stops) {
        const svg::Point point = proj(stop->coordinates);
        svg::Circle circle;
        circle.SetCenter(point)
            .SetRadius(render_settings_.stop_radius)
            .SetFillColor("white");
        svg_document_.Add(circle);
    }
}

void MapRenderer::AddStopLabels(){
    const auto& buses = catalogue_.GetBuses();

    // Собираем все уникальные остановки, через которые проходит хотя бы один маршрут
    std::map<std::string_view, const tc::domain::Stop*> unique_stops;
    for (const auto& bus : buses) {
        if (bus.stops.empty()) {
            continue;
        }
        for (const auto& stop : bus.stops) {
            if (stop) {
                unique_stops[stop->name] = stop;
            }
        }
    }

    // Собираем координаты всех остановок для проектора
    std::vector<geo::Coordinates> all_geo_coords;
    for (const auto& [name, stop] : unique_stops) {
        all_geo_coords.push_back(stop->coordinates);
    }

    // Создаём единый проектор сферических координат на карту
    const SphereProjector proj{
        all_geo_coords.begin(), all_geo_coords.end(),
        render_settings_.width, render_settings_.height, render_settings_.padding
    };

    // Выводим названия остановок в лексикографическом порядке (map уже отсортирован)
    for (const auto& [name, stop] : unique_stops) {
        const svg::Point point = proj(stop->coordinates);

        // Подложка
        svg::Text underlayer;
        underlayer.SetPosition(point)
            .SetOffset({ render_settings_.stop_label_offset.x, render_settings_.stop_label_offset.y })
            .SetFontSize(render_settings_.stop_label_font_size)
            .SetFontFamily("Verdana")
            .SetData(std::string(name))
            .SetFillColor(render_settings_.underlayer_color)
            .SetStrokeColor(render_settings_.underlayer_color)
            .SetStrokeWidth(render_settings_.underlayer_width)
            .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
            .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
        svg_document_.Add(underlayer);

        // Надпись
        svg::Text label;
        label.SetPosition(point)
            .SetOffset({ render_settings_.stop_label_offset.x, render_settings_.stop_label_offset.y })
            .SetFontSize(render_settings_.stop_label_font_size)
            .SetFontFamily("Verdana")
            .SetData(std::string(name))
            .SetFillColor("black");
        svg_document_.Add(label);
    }
}

} // namespace renderer
} // namespace tc

