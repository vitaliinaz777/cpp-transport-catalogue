#pragma once
/*
 * Код наполнения транспортного справочника данными из JSON,
 * а также код обработки запросов к базе и формирование массива ответов в формате JSON
 */

#include "transport_catalogue.h"
#include "json.h"
#include "map_renderer.h"
#include "json_builder.h"
#include "transport_router.h"

#include <memory>

namespace tc {
    namespace json_reader {
        class JsonReader {
        public:
            JsonReader() = delete; // Удаляем конструктор по умолчанию, чтобы нельзя было создать объект JsonReader без передачи TransportCatalogue и MapRenderer
            explicit JsonReader(tc::TransportCatalogue& catalogue, tc::renderer::MapRenderer& map_renderer);

            void ReadJson(std::istream& input);
            void ProcessBaseRequests();
            void ProcessRenderSettings(); // Обрабатываем настройки визуализации карты, если они есть в JSON
            void ProcessRoutingSettings(); // Обрабатываем настройки маршрутизации, если они есть в JSON
            void ProcessStatRequests();
            void PrintJson(std::ostream& output) const;
        private:
            svg::Rgb makeRGB(const json::Array& color_array);
            svg::Rgba makeRGBA(const json::Array& color_array);

            void AddStopsToCatalogue();
            void AddBusesToCatalogue();

            json::Document document_; // JSON-документ, который будет хранить данные из входного JSON
            TransportCatalogue& catalogue_; // Транспортный справочник, который будет хранить данные об остановках и маршрутах
            json::Document response_doc_; // Создаем JSON-документ для хранения массива ответов
            // Ссылка на класс для визуализации карты маршрутов, который может понадобиться для обработки запросов на визуализацию карты
            tc::renderer::MapRenderer& map_renderer_;
            std::unique_ptr<tc::router::TransportRouter> transport_router_; // Маршрутизатор для построения оптимальных маршрутов
        };
    } // namespace json_reader
} // namespace tc