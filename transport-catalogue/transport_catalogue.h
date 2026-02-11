#pragma once
#include <deque>
#include <string>
#include <vector>
 
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <optional>
 
#include <unordered_map>
#include <unordered_set>
 
#include "geo.h"

namespace tc {

// Остановка
struct Stop {
	std::string name_;
	geo::Coordinates coordinates_;
};

// Маршрут
struct Bus
{
	std::string name_; // название маршрута

	// Вектор указателей на остановки маршрута в порядке следования.
	// Для некольцевого маршрута последние остановки дублируются в обратном порядке.
	// Сами остановки хранятся в TransportCatalogue в deque<Stop> stops_;
	std::vector<const Stop*> stops_; 
	bool is_roundtrip_{false}; // признак кольцевого маршрута
};


class TransportCatalogue {
	public:
	// Добавляет структуру Stop в базу
	void AddStop( Stop stop);

	// Добавляет структуру Bus в базу
	void AddBus(Bus bus);

	// Ищет остановку по имени, возвращает указатель на остановку или nullptr, если остановка не найдена
	const Stop* FindStop(std::string name) const;

	// Ищет маршрут по имени, возвращает указатель на маршрут или nullptr, если маршрут не найден
	const Bus* FindBus(std::string name) const;

	// Получает множество указателей на маршруты, которые проходят через остановку с данным именем
	std::unordered_set<const Bus*> GetBusesByStop(std::string stop_name) const;

	// Получает информацию о маршруте
	std::string GetBusInfo(std::string name) const;

	// Получает информацию об остановке
	std::string GetStopInfo(std::string name) const;



	private:
	// Все остановки хранятся в deque, чтобы указатели на них не инвалидировались 
	// при добавлении новых остановок
	std::deque<Stop> stops_;
	
	// Все маршруты хранятся в deque, чтобы указатели на них не инвалидировались 
	// при добавлении новых маршрутов
	std::deque<Bus> buses_; 
	
	/*
	std::string_view должен всегда ссылаться на существующую строку, которая не изменится и
	не будет удалена, пока используется string_view. В данном случае, строки, 
	на которые ссылаются string_view, хранятся в полях name_ структур Stop и Bus, 
	которые находятся в deque<Stop> stops_ и deque<Bus> buses_ соответственно. 
	Поскольку deque гарантирует, что добавление новых элементов не инвалидирует ссылки и 
	указатели на существующие элементы, мы можем безопасно использовать string_view 
	для ссылок на названия остановок и маршрутов.
	*/

	// Хеш-таблица для быстрого поиска остановки по имени.
	// Ключ - название остановки, конструируется из строки в поле name_ структуры Stop,
	// которая хранится в deque<Stop> stops_,
	// Значение - указатель на остановку(структура Stop) в deque<Stop> stops_, const означает, 
	// что указатель не может быть использован для изменения данных остановки.
	std::unordered_map<std::string_view, const Stop*> stopname_to_stop_; 

	// Хеш-таблица для быстрого поиска маршрута по имени.
	// Ключ - название маршрута, конструируется из строки в поле name_ структуры Bus, 
	// которая хранится в deque<Bus> buses_,
	// Значение - указатель на маршрут(структура Bus) в deque<Bus> buses_, const означает, 
	// что указатель не может быть использован для изменения данных маршрута.
	std::unordered_map<std::string_view, const Bus*> busname_to_bus_;

	// Хеш-таблица для быстрого поиска маршрутов, проходящих через остановку.
	// Ключ - указатель на остановку (структура Stop) в deque<Stop> stops_,
	// Значение - множество указателей на маршруты (структура Bus) в deque<Bus> buses_,
	// которые проходят через эту остановку.
	std::unordered_map<const Stop*, std::unordered_set<const Bus*>> stop_to_buses_;
};

} // namespace transport_catalogue
