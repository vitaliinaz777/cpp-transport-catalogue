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
#include "domain.h"

namespace tc {

class TransportCatalogue {
public:
	// Добавляет структуру Stop в базу, принимает объект Stop по константной ссылке, 
	// что позволяет избежать лишнего копирования при добавлении остановки в контейнер stops_.
	// Также при добавлении остановки обновляет хеш-таблицу stopname_to_stop_, 
	// которая хранит информацию о том, какие остановки есть в базе данных и позволяет быстро находить их по имени.
	void AddStop(const tc::domain::Stop& stop);

	// Добавляет структуру Bus в базу, принимает объект Bus по константной ссылке, 
	// что позволяет избежать лишнего копирования при добавлении маршрута в контейнер buses_.
	// Также при добавлении маршрута обновляет хеш-таблицу stop_to_buses_, 
	// которая хранит информацию о том, какие маршруты проходят через каждую остановку.
	void AddBus(const tc::domain::Bus& bus);

	// Ищет остановку по имени, возвращает указатель на остановку или nullptr, если остановка не найдена
	const tc::domain::Stop* FindStop(std::string_view name) const;

	// Ищет маршрут по имени, возвращает указатель на маршрут или nullptr, если маршрут не найден
	const tc::domain::Bus* FindBus(std::string_view name) const;

	// Получает множество указателей на маршруты, которые проходят через остановку с данным именем
	const std::unordered_set<const tc::domain::Bus*>& GetBusesByStop(const std::string_view stop_name) const;

	// Получает информацию о маршруте
	tc::domain::BusInfo GetBusInfo(const std::string_view name) const;

	// Устанавливает расстояние от остановки from до остановки to в хеш-таблице stop_distances_
	void SetDistance(const tc::domain::Stop* from, const tc::domain::Stop* to, double distance);

	// Получает расстояние от остановки from до остановки to из хеш-таблицы stop_distances_.
	// Если расстояние от from до to не найдено, то ищет расстояние от to до from и возвращает его, если оно найдено. Если расстояние не найдено в обоих направлениях, то возвращает std::nullopt.
	double GetDistance(const tc::domain::Stop* from, const tc::domain::Stop* to) const;

	const std::deque<tc::domain::Stop>& GetStops() const { return stops_; }
    const std::deque<tc::domain::Bus>& GetBuses() const { return buses_; }

private:
	// Хешер для пары указателей на остановки, который используется в хеш-таблице stop_distances_ для хранения расстояний между остановками
	// Он объединяет хеши двух указателей, используя XOR и сдвиг, чтобы получить уникальный хеш для каждой пары остановок
	struct PairHasher
	{
		std::size_t operator()(const std::pair<const tc::domain::Stop*, const tc::domain::Stop*>& p) const {
			auto h1 = std::hash<const tc::domain::Stop*>()(p.first);
			auto h2 = std::hash<const tc::domain::Stop*>()(p.second);
			return h1 ^ (h2 << 1);
		}
	};
	
	// Все остановки хранятся в deque, чтобы указатели на них не инвалидировались 
	// при добавлении новых остановок
	std::deque<tc::domain::Stop> stops_;
	
	// Все маршруты хранятся в deque, чтобы указатели на них не инвалидировались 
	// при добавлении новых маршрутов
	std::deque<tc::domain::Bus> buses_; 
	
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
	std::unordered_map<std::string_view, const tc::domain::Stop*> stopname_to_stop_; 

	// Хеш-таблица для быстрого поиска маршрута по имени.
	// Ключ - название маршрута, конструируется из строки в поле name_ структуры Bus, 
	// которая хранится в deque<Bus> buses_,
	// Значение - указатель на маршрут(структура Bus) в deque<Bus> buses_, const означает, 
	// что указатель не может быть использован для изменения данных маршрута.
	std::unordered_map<std::string_view, const tc::domain::Bus*> busname_to_bus_;

	// Хеш-таблица для быстрого поиска маршрутов, проходящих через остановку.
	// Ключ - указатель на остановку (структура Stop) в deque<Stop> stops_,
	// Значение - множество указателей на маршруты (структура Bus) в deque<Bus> buses_,
	// которые проходят через эту остановку.
	std::unordered_map<const tc::domain::Stop*, std::unordered_set<const tc::domain::Bus*>> stop_to_buses_;

	// Хеш-таблица для хранения расстояний между остановками. 
	// Ключ - пара указателей на остановки, значение - расстояние между ними.
	std::unordered_map<std::pair<const tc::domain::Stop*, const tc::domain::Stop*>, double, PairHasher> stop_distances_; 
};

} // namespace transport_catalogue