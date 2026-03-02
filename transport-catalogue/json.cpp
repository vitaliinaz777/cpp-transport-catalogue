/*
 * JSON-библиотека
 */

#include "json.h"

#include <iterator>
#include <cstdint>

namespace json {

    namespace {
        using namespace std::literals;

        Node LoadNode(std::istream& input);  // forward declaration
        Node LoadString(std::istream& input); // forward declaration

        // Считывает последовательность букв из input и возвращает её в виде строки
        std::string LoadLiteral(std::istream& input) {
            std::string s;
            // Считываем символы из потока, пока не встретим первый непробельный символ,
            // который не является буквой
            while (std::isalpha(input.peek())) {
                s.push_back(static_cast<char>(input.get()));
            }
            return s;
        }

        Node LoadArray(std::istream& input) {
            std::vector<Node> result;

            // Считываем элементы массива, пока не встретим закрывающую квадратную скобку
            for (char c; input >> c && c != ']';) {
                // Если текущий символ не является запятой, 
                // возвращаем его обратно в поток для последующего парсинга узла
                if (c != ',') {
                    input.putback(c);
                }
                result.push_back(LoadNode(input));
            }
            if (!input) {
                throw ParsingError("Array parsing error"s);
            }
            return Node(std::move(result));
        }

        Node LoadDict(std::istream& input) {
            Dict dict;

            // Считываем пары ключ-значение, пока не встретим закрывающую фигурную скобку
            for (char c; input >> c && c != '}';) {
                // В JSON-объекте ключами могут быть только строки, 
                // поэтому ожидаем, что после пробельных символов будет идти символ "
                if (c == '"') {
                    std::string key = LoadString(input).AsString();
                    // После строки-ключа должен идти символ :, отделяющий ключ от значения
                    if (input >> c && c == ':') {
                        // Проверяем, что такого ключа в словаре еще нет, иначе выбрасываем исключение
                        if (dict.find(key) != dict.end()) {
                            throw ParsingError("Duplicate key '"s + key + "' have been found");
                        }
                        // Считываем значение, соответствующее ключу, добавляем пару ключ-значение в словарь
                        dict.emplace(std::move(key), LoadNode(input));
                    }
                    else {
                        throw ParsingError(": is expected but '"s + c + "' has been found"s);
                    }
                }
                // Пары ключ-значение в JSON-объекте разделяются запятыми, 
                // поэтому после первой пары мы ожидаем либо запятую, либо закрывающую фигурную скобку
                else if (c != ',') {
                    throw ParsingError(R"(',' is expected but ')"s + c + "' has been found"s);
                }
            }
            // Если поток закончился до того, как встретили закрывающую фигурную скобку, 
            // значит JSON-объект некорректный
            if (!input) {
                throw ParsingError("Dictionary parsing error"s);
            }
            return Node(std::move(dict));
        }

        Node LoadString(std::istream& input) {
            // Строковый литерал JSON начинается с символа " и заканчивается символом ", 
            // при этом внутри могут встречаться escape-последовательности, начинающиеся с символа \.

            // Используем итераторы для удобного обхода потока
            auto it = std::istreambuf_iterator<char>(input);
            auto end = std::istreambuf_iterator<char>();

            std::string s; // Результирующая строка, которую мы будем собирать по мере чтения символов из потока

            // Читаем символы из потока, пока не встретим закрывающую кавычку
            while (true) {
                // Если поток закончился до того, как встретили закрывающую кавычку, 
                // значит строковый литерал некорректный
                if (it == end) {
                    throw ParsingError("String parsing error");
                }

                const char ch = *it; // Считываем очередной символ из потока

                // Встретили закрывающую кавычку, значит строковый литерал закончился
                if (ch == '"') {
                    ++it;
                    break;
                }
                // Встретили символ экранирования
                else if (ch == '\\') {
                    ++it;

                    // Поток закончился сразу после символа обратной косой черты, значит строковый литерал некорректный
                    if (it == end) {
                        throw ParsingError("String parsing error");
                    }

                    // Получаем символ, который следует за обратной косой чертой, 
                    // и обрабатываем его в соответствии с правилами JSON
                    const char escaped_char = *(it);
                    switch (escaped_char) {
                    case 'n':
                        s.push_back('\n');
                        break;
                    case 't':
                        s.push_back('\t');
                        break;
                    case 'r':
                        s.push_back('\r');
                        break;
                    case '"':
                        s.push_back('"');
                        break;
                    case '\\':
                        s.push_back('\\');
                        break;
                    default:
                        throw ParsingError("Unrecognized escape sequence \\"s + escaped_char);
                    }
                }
                // Строковый литерал внутри- JSON не может прерываться символами \r или \n
                else if (ch == '\n' || ch == '\r') {
                    throw ParsingError("Unexpected end of line"s);
                }
                else {
                    s.push_back(ch);
                }
                ++it;
            }

            return Node(std::move(s));
        }

        Node LoadBool(std::istream& input) {
            const auto s = LoadLiteral(input);
            if (s == "true"sv) {
                return Node{ true };
            }
            else if (s == "false"sv) {
                return Node{ false };
            }
            else {
                throw ParsingError("Failed to parse '"s + s + "' as bool"s);
            }
        }

        Node LoadNull(std::istream& input) {
            if (auto literal = LoadLiteral(input); literal == "null"sv) {
                return Node{ nullptr };
            }
            else {
                throw ParsingError("Failed to parse '"s + literal + "' as null"s);
            }
        }

        Node LoadNumber(std::istream& input) {
            std::string parsed_num;

            // Считывает в parsed_num очередной символ из input
            auto read_char = [&parsed_num, &input] {
                parsed_num += static_cast<char>(input.get());
                if (!input) {
                    throw ParsingError("Failed to read number from stream"s);
                }
                };

            // Считывает одну или более цифр в parsed_num из input
            auto read_digits = [&input, read_char] {
                if (!std::isdigit(input.peek())) {
                    throw ParsingError("A digit is expected"s);
                }
                while (std::isdigit(input.peek())) {
                    read_char();
                }
                };

            // Число может начинаться с минуса
            if (input.peek() == '-') {
                read_char();
            }

            // Парсим целую часть числа
            if (input.peek() == '0') {
                read_char();
                // После 0 в JSON не могут идти другие цифры
            }
            else {
                read_digits();
            }

            bool is_int = true;

            // Парсим дробную часть числа
            if (input.peek() == '.') {
                read_char();
                read_digits();
                is_int = false;
            }

            // Парсим экспоненциальную часть числа
            if (int ch = input.peek(); ch == 'e' || ch == 'E') {
                read_char();
                if (ch = input.peek(); ch == '+' || ch == '-') {
                    read_char();
                }
                read_digits();
                is_int = false;
            }

            try {
                if (is_int) {
                    // Сначала пробуем преобразовать строку в int
                    try {
                        // Число без десятичной точки и экспоненты может быть int
                        return std::stoi(parsed_num);
                    }
                    catch (...) {
                        // В случае неудачи, например, при переполнении
                        // код ниже попробует преобразовать строку в double
                    }
                }
                return std::stod(parsed_num); // Число с плавающей точкой
            }
            catch (...) {
                throw ParsingError("Failed to convert "s + parsed_num + " to number"s);
            }
        }

        Node LoadNode(std::istream& input) {
            // Временная переменная для хранения текущего символа, который мы будем читать из потока
            char c;

            // Пропускаем все пробельные символы перед началом парсинга узла
            if (!(input >> c)) {
                throw ParsingError("Unexpected EOF"s); // Встретили конец файла, не дождавшись узла
            }

            // В зависимости от первого непробельного символа выбираем, какого типа узел мы будем парсить
            switch (c) {
            case '[':
                return LoadArray(input);
            case '{':
                return LoadDict(input);
            case '"':
                return LoadString(input);
            case 't':
                // Атрибут [[fallthrough]] (провалиться) ничего не делает, и является
                // подсказкой компилятору и человеку, что здесь программист явно задумывал
                // разрешить переход к инструкции следующей ветки case, а не случайно забыл
                // написать break, return или throw.
                // В данном случае, встретив t или f, переходим к попытке парсинга
                // литералов true либо false
                [[fallthrough]];
            case 'f':
                // Поставим считанный символ обратно в поток, для последующего парсинга литерала true или false
                input.putback(c);
                return LoadBool(input);
            case 'n':
                input.putback(c);
                return LoadNull(input);
            default:
                input.putback(c);
                return LoadNumber(input);
            }
        }

        // Структура, которая будет передаваться в функции печати узлов и значений.
        // Хранит ссылку на поток вывода и текущий отступ
        struct PrintContext {
            std::ostream& out;

            // Количество пробелов, на которое будет увеличиваться отступ 
            // при переходе на уровень вложенности ниже
            int indent_step = 4;

            // Текущий отступ, который будет использоваться при печати узла. 
            // Изначально равен нулю, так как корневой узел не должен иметь отступа
            int indent = 0;

            void PrintIndent() const {
                for (int i = 0; i < indent; ++i) {
                    out.put(' ');
                }
            }

            // Возвращает новый контекст вывода с увеличенным смещением.
            PrintContext Indented() const {
                return { out, indent_step, indent_step + indent };
            }
        };

        // Forward declaration
        void PrintNode(const Node& value, const PrintContext& ctx);

        template <typename Value>
        void PrintValue(const Value& value, const PrintContext& ctx) {
            ctx.out << value;
        }

        // Функция PrintString, которая будет использоваться для корректного вывода строковых литералов JSON.   
        void PrintString(const std::string& value, std::ostream& out) {
            out.put('"');
            // В строковых литералах JSON символы \ и " должны быть экранированы с помощью обратной косой черты,
            // а символы \r, \n и \t должны быть заменены на соответствующие escape-последовательности \r, \n и \t.
            // Проходим по всем символам строки и обрабатываем их в соответствии с правилами JSON
            // Для удобства используем switch, который позволяет легко обрабатывать разные случаи для каждого символа
            // Для остальных символов, которые не требуют экранирования, просто выводим их в поток без изменений
            for (const char c : value) {
                switch (c) {
                case '\r':
                    out << "\\r"sv;
                    break;
                case '\n':
                    out << "\\n"sv;
                    break;
                case '\t':
                    out << "\\t"sv;
                    break;
                case '"':
                    // Символы " и \ выводятся как \" или \\, соответственно
                    [[fallthrough]];
                case '\\':
                    out.put('\\');
                    [[fallthrough]];
                default:
                    out.put(c);
                    break;
                }
            }
            out.put('"');
        }

        // Специализация шаблона PrintValue для типа std::string, которая будет 
        // использовать функцию PrintString для корректного вывода строковых литералов JSON
        template <>
        void PrintValue<std::string>(const std::string& value, const PrintContext& ctx) {
            PrintString(value, ctx.out);
        }

        // Специализация шаблона PrintValue для типа std::nullptr_t, 
        // которая будет выводить строку "null" при печати узлов,
        template <>
        void PrintValue<std::nullptr_t>(const std::nullptr_t&, const PrintContext& ctx) {
            ctx.out << "null"sv;
        }

        // В специализации шаблона PrintValue для типа bool параметр value передаётся
        // по константной ссылке, как и в основном шаблоне.
        // В качестве альтернативы можно использовать перегрузку:
        // void PrintValue(bool value, const PrintContext& ctx);
        template <>
        void PrintValue<bool>(const bool& value, const PrintContext& ctx) {
            ctx.out << (value ? "true"sv : "false"sv);
        }

        // Специализация шаблона PrintValue для типа double, 
        // которая выводит число без научной нотации (e+06 и т.п.)
        template <>
        void PrintValue<double>(const double& value, const PrintContext& ctx) {
            // Если значение является целым числом, выводим его без десятичной точки
            if (value == static_cast<int64_t>(value)) {
                ctx.out << static_cast<int64_t>(value);
            }
            else {
                ctx.out << value;
            }
        }

        // Специализации шаблона PrintValue для типов Array и Dict, которые будут выводить
        // JSON-массивы и JSON-объекты соответственно. Они используют рекурсию для печати
        // вложенных узлов, а также обеспечивают красивое форматирование с отступами и переносами строк.
        template <>
        void PrintValue<Array>(const Array& nodes, const PrintContext& ctx) {
            std::ostream& out = ctx.out;
            out << "[\n"sv;
            bool first = true;
            auto inner_ctx = ctx.Indented();
            for (const Node& node : nodes) {
                if (first) {
                    first = false;
                }
                else {
                    out << ",\n"sv;
                }
                inner_ctx.PrintIndent();
                PrintNode(node, inner_ctx);
            }
            out.put('\n');
            ctx.PrintIndent();
            out.put(']');
        }

        template <>
        void PrintValue<Dict>(const Dict& nodes, const PrintContext& ctx) {
            std::ostream& out = ctx.out;
            out << "{\n"sv;
            bool first = true;
            auto inner_ctx = ctx.Indented();
            for (const auto& [key, node] : nodes) {
                if (first) {
                    first = false;
                }
                else {
                    out << ",\n"sv;
                }
                inner_ctx.PrintIndent();
                PrintString(key, ctx.out);
                out << ": "sv;
                PrintNode(node, inner_ctx);
            }
            out.put('\n');
            ctx.PrintIndent();
            out.put('}');
        }

        // Функция PrintNode, которая принимает узел и контекст печати, 
        // и использует std::visit для вызова соответствующей специализации шаблона PrintValue 
        // в зависимости от типа значения узла.
        void PrintNode(const Node& node, const PrintContext& ctx) {
            std::visit(
                // Лямбда-функция, которая будет вызвана для текущего значения узла. 
                // Она принимает это значение в виде параметра value из std::variant, 
                // например: nullptr_t, Array, Dict, bool, int, double, std::string и т.д.,
                // и вызывает функцию PrintValue, передавая ей value и контекст ctx.
                [&ctx](const auto& value) {
                    PrintValue(value, ctx);
                },
                node.GetValue() // Получаем текущее значение узла и передаём его в std::visit для обработки
            );
        }

    }  // namespace

    Document Load(std::istream& input) {
        return Document{ LoadNode(input) };
    }

    void Print(const Document& doc, std::ostream& output) {
        PrintNode(doc.GetRoot(), PrintContext{ output });
    }

}  // namespace json