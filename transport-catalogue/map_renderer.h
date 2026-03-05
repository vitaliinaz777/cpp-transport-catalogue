#pragma once
/*
 * Код, отвечающий за визуализацию карты маршрутов в формате SVG.
 * Визуализация маршртутов вам понадобится во второй части итогового проекта.
 * Пока можете оставить файл пустым.
 */

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <vector>
#include <unordered_set>
#include "geo.h"
#include "svg.h"
#include "domain.h"
#include "transport_catalogue.h"

namespace tc {
namespace renderer {

inline const double EPSILON = 1e-6;
inline bool IsZero(double value) {
    return std::abs(value) < EPSILON;
}

class SphereProjector {
public:
    // points_begin и points_end задают начало и конец интервала элементов geo::Coordinates
    template <typename PointInputIt>
    SphereProjector(PointInputIt points_begin, PointInputIt points_end,
        double max_width, double max_height, double padding);

    // Проецирует широту и долготу в координаты внутри SVG-изображения
    svg::Point operator()(geo::Coordinates coords) const;

private:
    double padding_;
    double min_lon_ = 0;
    double max_lat_ = 0;
    double zoom_coeff_ = 0;
};

struct RenderSettings {
    double width = 0.0;
    double height = 0.0;
    double padding = 0.0;
    double stop_radius = 0.0;
    double line_width = 0.0;
    int bus_label_font_size = 0;
    svg::Point bus_label_offset{0.0, 0.0};
    int stop_label_font_size = 0;
    svg::Point stop_label_offset{0.0, 0.0};
    svg::Color underlayer_color;
    double underlayer_width = 0.0;
    std::vector<svg::Color> color_palette;
};

class MapRenderer {
public:
    MapRenderer(tc::TransportCatalogue& catalogue);

    void SetRenderSettings(RenderSettings render_settings);
    void AddBusesRoutesToSVG();
    const svg::Document& GetSVGDocument() const;

private:
    void AddPolylines();
    svg::Text MakeUnderlayer(const svg::Point& position, const svg::Point& offset, uint32_t font_size, const std::string& font_family, const std::string& data, const std::string& font_weight) const;
    svg::Text MakeLabel(const svg::Point& position, const svg::Point& offset, uint32_t font_size, const std::string& font_family, const std::string& data, const svg::Color& fill_color, const std::string& font_weight) const;
    void AddBusLabels();
    void AddStopCircles();
    void AddStopLabels();

    // Структура, которая хранит настройки визуализации карты
    RenderSettings render_settings_;
    svg::Document svg_document_;
    tc::TransportCatalogue& catalogue_;
};

} // namespace renderer
} // namespace tc