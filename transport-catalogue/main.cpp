#include <iostream>
#include <string>
#include "json_reader.h"
#include "request_handler.h"
//#include "input_reader.h"
//#include "stat_reader.h"


using namespace std;

/*
    * Примерная структура программы:
    *
    * Считать JSON из stdin
    * Построить на его основе JSON базу данных транспортного справочника
    * Выполнить запросы к справочнику, находящиеся в массива "stat_requests", построив JSON-массив
    * с ответами Вывести в stdout ответы в виде JSON
    */

/*
void TestOldInput() {
    tc::TransportCatalogue catalogue; // Класс транспортного справочника, который будет хранить данные об остановках и маршрутах

    int base_request_count; // Количество запросов на создание базы данных
    cin >> base_request_count >> ws; // Считываем количество запросов и пропускаем пробельные символы после числа

    // Читаем запросы на создание базы данных и заполняем транспортный справочник
    {
        tc::input_reader::InputReader reader; // Класс для чтения и обработки запросов на создание базы данных

        // Считываем запросы на создание базы данных и передаем их в InputReader для обработки
        for (int i = 0; i < base_request_count; ++i) {
            string line; // строка с запросом
            getline(cin, line); // Читаем запрос на создание базы данных
            reader.ParseLine(line); // Передаем строку в InputReader для парсинга и сохранения данных о маршрутах и остановках в векторе commands_
        }
        reader.ApplyCommands(catalogue);
    }

    int stat_request_count; // Количество запросов на получение статистики
    cin >> stat_request_count >> ws; // Считываем количество запросов и пропускаем пробельные символы после числа

    // Читаем запросы на получение статистики и выводим информацию о маршрутах
    for (int i = 0; i < stat_request_count; ++i) {
        string line; // Считываем строку с запросом на получение статистики
        getline(cin, line); // Читаем запрос на получение статистики
        tc::stat_reader::ParseAndPrintStat(catalogue, line, cout); // Передаем строку в функцию для парсинга запроса и вывода информации о маршруте

    }
}
*/

int main() {
    //TestOldInput(); // Тестирование старого ввода для проверки корректности работы транспортного справочника и обработки запросов

    // Чтение JSON из stdin, построение базы данных и выполнение запросов к справочнику
    tc::TransportCatalogue catalogue; // Класс транспортного справочника, который будет хранить данные об остановках и маршрутах
    tc::renderer::MapRenderer map_renderer(catalogue); // Класс для визуализации карты маршрутов
    tc::json_reader::JsonReader json_reader(catalogue, map_renderer); // Класс для чтения и обработки JSON-данных
        
    json_reader.ReadJson(cin); // Считываем JSON из стандартного ввода
    json_reader.ProcessBaseRequests(); // Обрабатываем запросы на создание базы данных и заполняем транспортный справочник
    json_reader.ProcessRenderSettings(); // Обрабатываем настройки визуализации карты, если они есть в JSON
    json_reader.ProcessStatRequests(); // Обрабатываем запросы на получение статистики и формируем ответы в виде JSON
    json_reader.PrintJson(cout); // Выводим ответы в виде JSON в стандартный вывод

    //std::cout << std::endl; // Печатаем пустую строку для разделения JSON-ответов и SVG-карты
        
    //map_renderer.AddBusesRoutesToSVG(); // Добавляем линии маршрутов на SVG-карту
    //const svg::Document& map_svg = map_renderer.GetSVGDocument(); // Получаем SVG-документ с визуализацией карты маршрутов
    //map_svg.Render(cout); // Выводим SVG-карту в стандартный вывод                
}