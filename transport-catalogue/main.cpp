#include <iostream>
#include <string>

#include "input_reader.h"
#include "stat_reader.h"

using namespace std;

int main() {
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
