#include "Graph.hpp"
#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

bool Graph::node_add(const std::string& id) {
    if (index_.count(id)) return false;

    auto node = std::make_unique<Node>();
    node->id = id;
    Node* ptr = node.get();
    nodes_.push_back(std::move(node));
    index_[id] = ptr;
    return true;
}

bool Graph::edge_add(const std::string& from_name, const std::string& to_name, int weight) {
    if (weight < 0) return false;

    // Ребро можно добавить только между существующими узлами
    bool from_exist = index_.count(from_name);
    bool to_exist = index_.count(to_name);

    if (!from_exist && !to_exist) {
        std::cout << "Unknown nodes " << from_name << " " << to_name << "\n";
        return false;
    }
    if (!from_exist) {
        std::cout << "Unknown node " << from_name << "\n";
        return false;
    }
    if (!to_exist) {
        std::cout << "Unknown node " << to_name << "\n";
        return false;
    }

    Node* from_node = index_[from_name];
    Node* to_node = index_[to_name];

    auto edge = std::make_unique<Edge>();
    edge->from = from_node;
    edge->to = to_node;
    edge->weight = weight;

    from_node->out_edges.push_back(edge.get());
    to_node->in_edges.push_back(edge.get());
    edges_.push_back(std::move(edge));

    return true;
}

bool Graph::node_remove(const std::string& id) {
    if (!index_.count(id)) {
        std::cout << "Unknown node " << id << "\n";
        return false;
    }

    Node* node = index_[id];

    // Собираем все рёбра
    // Используем set, чтобы петля A - A попала в набор только один раз
    std::unordered_set<Edge*> to_delete;
    for (Edge* e : node->in_edges) {
        to_delete.insert(e);
    }
    for (Edge* e : node->out_edges) {
        to_delete.insert(e);
    }

    for (Edge* e : to_delete) {
        // Убираем ребро из списка соседнего узла.
        // Для петли оба соседа — это сам удаляемый узел, но его списки исчезнут вместе с ним
        if (e->from != node) {
            auto& siblings = e->from->out_edges;
            for (auto it = siblings.begin(); it != siblings.end(); ++it) {
                if (*it == e) {
                    siblings.erase(it);
                    break;
                }
            }
        }
        if (e->to != node) {
            auto& siblings = e->to->in_edges;
            for (auto it = siblings.begin(); it != siblings.end(); ++it) {
                if (*it == e) {
                    siblings.erase(it);
                    break;
                }
            }
        }

        // Удаляем само ребро из хранилища графа
        for (auto it = edges_.begin(); it != edges_.end(); ++it) {
            if (it->get() == e) {
                edges_.erase(it);
                break;
            }
        }
    }

    // Убираем узел из индекса и из хранилища (уничтожает сам объект Node).
    index_.erase(id);
    for (auto it = nodes_.begin(); it != nodes_.end(); ++it) {
        if (it->get() == node) {
            nodes_.erase(it);
            break;
        }
    }
    return true;
}

bool Graph::edge_remove(const std::string& from_name, const std::string& to_name) {
    bool from_exist = index_.count(from_name);
    bool to_exist = index_.count(to_name);

    if (!from_exist && !to_exist) {
        std::cout << "Unknown nodes " << from_name << " " << to_name << "\n";
        return false;
    }
    if (!from_exist) {
        std::cout << "Unknown node " << from_name << "\n";
        return false;
    }
    if (!to_exist) {
        std::cout << "Unknown node " << to_name << "\n";
        return false;
    }

    Node* from_node = index_[from_name];
    Node* to_node = index_[to_name];

    // Ищем дугу from - to среди исходящих рёбер узла from
    Edge* target = nullptr;
    for (Edge* e : from_node->out_edges) {
        if (e->to == to_node) {
            target = e;
            break;
        }
    }
    if (target == nullptr) {
        return false;
    }

    // Убираем ребро из списка исходящих у from
    for (auto it = from_node->out_edges.begin(); it != from_node->out_edges.end(); ++it) {
        if (*it == target) {
            from_node->out_edges.erase(it);
            break;
        }
    }
    // Убираем ребро из списка входящих у to
    for (auto it = to_node->in_edges.begin(); it != to_node->in_edges.end(); ++it) {
        if (*it == target) {
            to_node->in_edges.erase(it);
            break;
        }
    }
    // Удаляем само ребро из хранилища графа
    for (auto it = edges_.begin(); it != edges_.end(); ++it) {
        if (it->get() == target) {
            edges_.erase(it);
            break;
        }
    }

    return true;
}

void Graph::rpo_dfs(Node* u, std::unordered_map<Node*, int>& color,
                             std::vector<Node*>& postorder,
                             std::vector<std::string>& loops) {
    color[u] = 1;  // красим в серый — узел в обработке
    for (Edge* e : u->out_edges) {
        Node* v = e->to;
        if (color[v] == 0) {
            rpo_dfs(v, color, postorder, loops);
        } else if (color[v] == 1) {
            // Ребро ведёт в серый узел => обратное ребро => цикл.
            loops.push_back("Found loop " + u->id + "->" + v->id);
        }
        // Чёрный узел (2) — уже обработан, пропускаем
    }
    color[u] = 2;  // красим в чёрный — обработка завершена
    postorder.push_back(u);
}

void Graph::rpo_numbering(const std::string& start) {
    if (!index_.count(start)) {
        std::cout << "Unknown node " << start << "\n";
        return;
    }

    std::unordered_map<Node*, int> color;
    std::vector<Node*> postorder;      // узлы в порядке завершения обработки
    std::vector<std::string> loops;    // сообщения о найденных циклах

    rpo_dfs(index_[start], color, postorder, loops);

    // Сообщения о циклах выводятся перед последовательностью узлов
    for (const std::string& msg : loops) {
        std::cout << msg << "\n";
    }

    // reverse post-order
    std::string result;
    for (auto it = postorder.rbegin(); it != postorder.rend(); ++it) {
        if (!result.empty()) {
            result += " ";
        }
        result += (*it)->id;
    }
    std::cout << result << "\n";
}

void Graph::dijkstra(const std::string& start) {
    if (!index_.count(start)) {
        std::cout << "Unknown node " << start << "\n";
        return;
    }

    const long long INF = std::numeric_limits<long long>::max();

    // Расстояния от старта до всех узлов, по умолчанию бесконечность
    std::unordered_map<Node*, long long> dist;
    for (const auto& node : nodes_) {
        dist[node.get()] = INF;
    }

    Node* source = index_[start];
    dist[source] = 0;

    // Min-heap из пар (расстояние, узел)
    using DistNode = std::pair<long long, Node*>;
    std::priority_queue<DistNode, std::vector<DistNode>, std::greater<DistNode>> priority_q;
    priority_q.push({0, source});

    while (!priority_q.empty()) {
        long long cur_dist = priority_q.top().first;   // текущее расстояние
        Node* u = priority_q.top().second;             // узел
        priority_q.pop();

        // Уже нашли путь короче — пропускаем
        if (cur_dist > dist[u]) {
            continue;
        }

        // Пробуем улучшить расстояние до соседей через исходящие рёбра
        for (Edge* e : u->out_edges) {
            Node* v = e->to;
            long long nd = cur_dist + e->weight;
            if (nd < dist[v]) {
                dist[v] = nd;
                priority_q.push({nd, v});
            }
        }
    }

    // Выводим расстояния в порядке добавления узлов, пропускаем сам старт и недостижимые узлы
    for (const auto& node : nodes_) {
        Node* n = node.get();
        if (n == source) {
            continue;
        }
        if (dist[n] != INF) {
            std::cout << n->id << " " << dist[n] << "\n";
        }
    }
}

void Graph::maxflow(const std::string& source_name, const std::string& sink_name) {
    bool src_exist = index_.count(source_name);
    bool dst_exist = index_.count(sink_name);

    if (!src_exist && !dst_exist) {
        std::cout << "Unknown nodes " << source_name << " " << sink_name << "\n";
        return;
    }
    if (!src_exist) {
        std::cout << "Unknown node " << source_name << "\n";
        return;
    }
    if (!dst_exist) {
        std::cout << "Unknown node " << sink_name << "\n";
        return;
    }

    Node* source = index_[source_name];
    Node* sink = index_[sink_name];

    // Поток из узла в самого себя равен нулю (иначе алгоритм зациклится)
    if (source == sink) {
        std::cout << 0 << "\n";
        return;
    }

    // Остаточная сеть: residual[u][v] — сколько ещё можно пропустить из u в v.
    // Для каждого ребра u->v заводим прямую ёмкость (вес) и обратную (0).
    std::unordered_map<Node*, std::unordered_map<Node*, long long>> residual;
    for (const auto& edge : edges_) {
        Node* u = edge->from;
        Node* v = edge->to;
        residual[u][v] += edge->weight;
        // Гарантируем наличие обратного ребра для отмены потока.
        if (residual[v].find(u) == residual[v].end()) {
            residual[v][u] = 0;
        }
    }

    long long total_flow = 0;

    // Пока существует дополняющий путь source - sink, дополняем поток
    while (true) {
        // BFS ищет путь по рёбрам с положительной остаточной ёмкостью
        std::unordered_map<Node*, Node*> parent;  // из какого узла пришли
        parent[source] = source;                  // старт помечаем сам на себя

        std::queue<Node*> q;
        q.push(source);

        while (!q.empty()) {
            Node* u = q.front();
            q.pop();
            for (const auto& pair : residual[u]) {
                Node* v = pair.first;
                long long cap = pair.second;
                // Узел ещё не посещён
                if (parent.find(v) == parent.end() && cap > 0) {
                    parent[v] = u;
                    q.push(v);
                }
            }
        }

        // До стока не добрались — дополняющих путей больше нет
        if (parent.find(sink) == parent.end()) {
            break;
        }

        // Находим узкое место (минимальную остаточную ёмкость) вдоль пути
        long long bottleneck = std::numeric_limits<long long>::max();
        for (Node* v = sink; v != source; v = parent[v]) {
            Node* u = parent[v];
            bottleneck = std::min(bottleneck, residual[u][v]);
        }

        // Проталкиваем поток (уменьшаем прямые ёмкости, увеличиваем обратные)
        for (Node* v = sink; v != source; v = parent[v]) {
            Node* u = parent[v];
            residual[u][v] -= bottleneck;
            residual[v][u] += bottleneck;
        }

        total_flow += bottleneck;
    }

    std::cout << total_flow << "\n";
}

void Graph::tarjan_dfs(Node* u, int& counter, std::unordered_map<Node*, int>& num,
                                              std::unordered_map<Node*, int>& low,
                                              std::unordered_set<Node*>& on_stack,
                                              std::vector<Node*>& stack,
                                              std::vector<std::vector<Node*>>& comps) {
    // Присваиваем узлу порядковый номер, low пока равен ему самому
    num[u] = counter;
    low[u] = counter;
    ++counter;
    stack.push_back(u);
    on_stack.insert(u);

    for (Edge* e : u->out_edges) {
        Node* v = e->to;
        if (num.find(v) == num.end()) {
            // Сосед ещё не посещён
            tarjan_dfs(v, counter, num, low, on_stack, stack, comps);
            low[u] = std::min(low[u], low[v]);
        } else if (on_stack.count(v)) {
            // Сосед в стеке — обратное ребро, обновляем low по его num
            low[u] = std::min(low[u], num[v]);
        }
        // Сосед посещён, но не в стеке, пропускаем
    }

    // Если low не «ушёл» выше u — значит u корень своей компоненты
    if (low[u] == num[u]) {
        std::vector<Node*> comp;
        while (true) {
            Node* w = stack.back();
            stack.pop_back();
            on_stack.erase(w);
            comp.push_back(w);
            if (w == u) {
                break;
            }
        }
        // Со стека узлы снимаются в обратном порядке обхода — разворачиваем,
        // чтобы получить порядок их посещения
        std::reverse(comp.begin(), comp.end());
        comps.push_back(comp);
    }
}

void Graph::tarjan(const std::string& start) {
    if (!index_.count(start)) {
        std::cout << "Unknown node " << start << "\n";
        return;
    }

    int counter = 0;
    std::unordered_map<Node*, int> num;   // порядок посещения
    std::unordered_map<Node*, int> low;   // минимальный достижимый num
    std::unordered_set<Node*> on_stack;   // какие узлы сейчас на стеке
    std::vector<Node*> stack;             // стек узлов текущего пути
    std::vector<std::vector<Node*>> comps;

    // По условию обход начинаем от start; недостижимых узлов в тестах нет
    tarjan_dfs(index_[start], counter, num, low, on_stack, stack, comps);

    // Выводим только компоненты, содержащие более одного узла
    for (const std::vector<Node*>& comp : comps) {
        if (comp.size() <= 1) {
            continue;
        }
        std::string line;
        for (Node* n : comp) {
            if (!line.empty()) {
                line += " ";
            }
            line += n->id;
        }
        std::cout << line << "\n";
    }
}
