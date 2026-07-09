#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>

struct Node;

struct Edge {
    Node* from;
    Node* to;
    int weight;
};

struct Node {
    std::string id;
    std::vector<Edge*> out_edges;
    std::vector<Edge*> in_edges;
};

class Graph {
private:
    // Владение узлами и порядок их добавления
    std::vector<std::unique_ptr<Node>> nodes_;
    // Индекс для быстрого поиска узла по имени
    std::unordered_map<std::string, Node*> index_;
    std::vector<std::unique_ptr<Edge>> edges_;

    // Рекурсивный обход в глубину
    // color: 0 — белый, 1 — серый (в стеке), 2 — чёрный (завершён)
    void rpo_dfs(Node* u, std::unordered_map<Node*, int>& color,
                          std::vector<Node*>& postorder,
                          std::vector<std::string>& loops);

    // Рекурсивный обход для алгоритма Тарьяна.
    // num — порядок посещения, low — минимальный достижимый num,
    // on_stack/stack — текущий стек узлов, comps — накопленные компоненты.
    void tarjan_dfs(Node* u, int& counter, std::unordered_map<Node*, int>& num,
                                           std::unordered_map<Node*, int>& low,
                                           std::unordered_set<Node*>& on_stack,
                                           std::vector<Node*>& stack,
                                           std::vector<std::vector<Node*>>& comps);
public:
    // Добавление узла с идентификатором id. Возвращает false, если такой узел уже есть
    bool node_add(const std::string& id);

    // Добавление ребра с неотрицательным весом weight.
    bool edge_add(const std::string& from_name, const std::string& to_name, int weight);

    // Удаление узла id и всех рёбер, которые в него входят или из него выходят
    // Возвращает false, если такого узла нет
    bool node_remove(const std::string& id);

    // Удаление ребра from_name - to_name.
    // Возвращает false, если какого-то из узлов нет
    bool edge_remove(const std::string& from_name, const std::string& to_name);

    // Нумерация узлов, достижимых из start, в порядке reverse post-order.
    // Выводит идентификаторы в одну строку через пробел.
    // При обнаружении цикла выводит "Found loop A->B"
    void rpo_numbering(const std::string& start);

    // Алгоритм Дейкстры от узла start (веса рёбер — длины)
    // Для каждого достижимого узла (кроме start) выводит "<id> <расстояние>" в порядке добавления узлов
    void dijkstra(const std::string& start);

    // Максимальный поток из source в sink (веса рёбер — пропускные способности)
    // Выводит одно число — величину максимального потока
    void maxflow(const std::string& source, const std::string& sink);

    // Алгоритм Тарьяна поиска сильно связных компонент, обход от узла start.
    // Выводит компоненты из более чем одного узла, по одной на строку, идентификаторы через пробел.
    void tarjan(const std::string& start);
};
