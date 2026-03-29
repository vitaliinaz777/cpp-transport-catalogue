/*
* PROJECT: Yandex Practicum C++ Developer Course Transport Catalogue
Текущее задание TASK10, которое нужно выполнить, лежит в файле task10.txt в папке tasks.
Тесты лежат в папеке tests:
s12_final_opentest_1.json
s12_final_opentest_1_answer.json
s12_final_opentest_2.json
s12_final_opentest_2_answer.json
s12_final_opentest_3.json
s12_final_opentest_3_answer.json
*/

#include <iostream>
#include <string>
#include "json_reader.h"
#include "request_handler.h"

using namespace std;

/*
    * Примерная структура программы:
    *
    * Считать JSON из stdin
    * Построить на его основе JSON базу данных транспортного справочника
    * Выполнить запросы к справочнику, находящиеся в массива "stat_requests", построив JSON-массив
    * с ответами Вывести в stdout ответы в виде JSON
    *
*/

int main() {
    // Чтение JSON из stdin, построение базы данных и выполнение запросов к справочнику
    tc::TransportCatalogue catalogue; // Класс транспортного справочника, который будет хранить данные об остановках и маршрутах
    tc::renderer::MapRenderer map_renderer(catalogue); // Класс для визуализации карты маршрутов
    tc::json_reader::JsonReader json_reader(catalogue, map_renderer); // Класс для чтения и обработки JSON-данных
        
    json_reader.ReadJson(cin); // Считываем JSON из стандартного ввода
    json_reader.ProcessBaseRequests(); // Обрабатываем запросы на создание базы данных и заполняем транспортный справочник
    json_reader.ProcessRenderSettings(); // Обрабатываем настройки визуализации карты, если они есть в JSON
    json_reader.ProcessRoutingSettings(); // Обрабатываем настройки маршрутизации и строим граф для поиска оптимальных маршрутов
    json_reader.ProcessStatRequests(); // Обрабатываем запросы на получение статистики и формируем ответы в виде JSON
    json_reader.PrintJson(cout); // Выводим ответы в виде JSON в стандартный вывод

    //std::cout << std::endl; // Печатаем пустую строку для разделения JSON-ответов и SVG-карты
        
    //map_renderer.AddBusesRoutesToSVG(); // Добавляем линии маршрутов на SVG-карту
    //const svg::Document& map_svg = map_renderer.GetSVGDocument(); // Получаем SVG-документ с визуализацией карты маршрутов
    //map_svg.Render(cout); // Выводим SVG-карту в стандартный вывод                
}