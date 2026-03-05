#pragma once
/*
 * Класс Builder для построения JSON-дерева. Он позволяет создавать JSON-дерево, используя цепочку вызовов методов, 
 * которые соответствуют структуре JSON. Например, для создания JSON-объекта с парой ключ-значение можно вызвать методы StartDict(), 
 * Key("key"), Value("value") и EndDict() в нужном порядке. Builder поддерживает вложенные структуры, 
 * такие как массивы внутри объектов и объекты внутри массивов, что позволяет создавать сложные JSON-деревья. 
 */

#include <string>
#include <vector>
#include "json.h"

namespace json {

class Builder {
private:
    class BaseContext;
    class DictValueContext;
    class DictItemContext;
    class ArrayItemContext;

public:
    Builder();
    Node Build();
    DictValueContext Key(std::string key);
    BaseContext Value(Node::Value value);
    DictItemContext StartDict();
    ArrayItemContext StartArray();
    BaseContext EndDict();
    BaseContext EndArray();

private:
    // Корневой узел, который будет возвращён в Build. Изначально он пустой, 
    // и по мере вызовов методов будет заполняться.
    Node root_;

    // Стек указателей на те вершины JSON, которые ещё не построены: то есть текущее 
    // описываемое значение и цепочка его родителей. Он поможет возвращаться в нужный 
    // контекст после вызова End-методов.
    std::vector<Node*> nodes_stack_;

    Node::Value& GetCurrentValue();
    const Node::Value& GetCurrentValue() const;

    void AssertNewObjectContext() const;
    void AddObject(Node::Value value, bool one_shot);

    // Код работы с обновлённым json::Builder не должен компилироваться в следующих ситуациях:
    // Key() → Value(), StartDict(), StartArray()
    // StartDict() → Key(), EndDict()
    // Key() → Value() → Key(), EndDict()
    // StartArray() → Value(), StartDict(), StartArray(), EndArray()
    // StartArray() → Value() → Value(), StartDict(), StartArray(), EndArray()

    // Вспомогательные классы для реализации контекстов. Они нужны, чтобы запретить некоторые методы
    // в определённых контекстах, и тем самым не допустить построение некорректного JSON. 
    // Например, в контексте DictValueContext запрещены методы Key() и End для того,
    // чтобы не допустить вызов этих методов после Key() и Value() соответственно, 
    // что нарушило бы структуру JSON-дерева. В остальных контекстах запрещены методы, 
    // которые не соответствуют их структуре. Например, в DictItemContext запрещены методы Value(),
    // EndArray(), StartDict() и StartArray(), так как эти методы не могут быть вызваны 
    // в контексте элемента словаря. В ArrayItemContext запрещены методы Key() и EndDict(), 
    // так как эти методы не могут быть вызваны в контексте элемента массива. 
    
    // Базовый контекст, который содержит все методы, и от которого наследуются остальные контексты.
    class BaseContext {
    public:
        BaseContext(Builder& builder) : builder_(builder) {}
        
        // Метод Build() доступен только в базовом контексте, так как он может быть вызван только 
        // после того, как JSON-дерево полностью построено. В остальных контекстах он удалён, 
        // чтобы не допустить его вызов до завершения построения JSON-дерева. 
        Node Build() {
            return builder_.Build();
        }
        DictValueContext Key(std::string key) {
            return builder_.Key(std::move(key));
        }
        BaseContext Value(Node::Value value) {
            return builder_.Value(std::move(value));
        }
        DictItemContext StartDict() {
            return builder_.StartDict();
        }
        ArrayItemContext StartArray() {
            return builder_.StartArray();
        }
        BaseContext EndDict() {
            return builder_.EndDict();
        }
        BaseContext EndArray() {
            return builder_.EndArray();
        }
    private:
        // Ссылка на Builder, чтобы методы контекста могли вызывать соответствующие методы Builder.
        Builder& builder_; 
    };

    // Контекст, который используется после вызова Key() для задания значения ключа.
    class DictValueContext : public BaseContext {
    public:
        DictValueContext(BaseContext base) : BaseContext(base) {}

        // Метод Value() доступен в DictValueContext, так как после вызова Key() ожидается, 
        // что будет вызван Value() для задания значения ключа. 
        DictItemContext Value(Node::Value value) { 
            return BaseContext::Value(std::move(value)); 
        }
        
        Node Build() = delete;
        DictValueContext Key(std::string key) = delete;
        BaseContext EndDict() = delete;
        BaseContext EndArray() = delete;
    };

    // Контекст, который используется внутри словаря для задания пар ключ-значение.
    class DictItemContext : public BaseContext {
    public:
        DictItemContext(BaseContext base) : BaseContext(base) {}
        
        Node Build() = delete;
        BaseContext Value(Node::Value value) = delete;
        BaseContext EndArray() = delete;
        DictItemContext StartDict() = delete;
        ArrayItemContext StartArray() = delete;
    };

    // Контекст, который используется внутри массива для задания элементов массива.
    class ArrayItemContext : public BaseContext {
    public:
        ArrayItemContext(BaseContext base) : BaseContext(base) {}

        // Метод Value() доступен в ArrayItemContext, так как в контексте элемента массива 
        // может быть любое значение,
        ArrayItemContext Value(Node::Value value) { 
            return BaseContext::Value(std::move(value)); 
        }
        
        Node Build() = delete;
        DictValueContext Key(std::string key) = delete;
        BaseContext EndDict() = delete;
    };
};

}  // namespace json