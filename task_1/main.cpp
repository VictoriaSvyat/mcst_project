#include "Graph.hpp"
#include <iostream>
#include <sstream>
#include <string>

int main() {
    Graph graph;
    std::string line;

    while (std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string command;
        iss >> command;

        if (command.empty()) {
            continue;
        }

        if (command == "NODE") {
            // NODE A — добавить узел A.
            std::string id;
            iss >> id;
            graph.node_add(id);
        } else if (command == "EDGE") {
            // EDGE A B 5 — добавить дугу A->B с весом 5.
            std::string from, to;
            int weight;
            iss >> from >> to >> weight;
            graph.edge_add(from, to, weight);
        } else if (command == "REMOVE") {
            // REMOVE NODE A  или  REMOVE EDGE A B
            std::string what;
            iss >> what;
            if (what == "NODE") {
                std::string id;
                iss >> id;
                graph.node_remove(id);
            } else if (what == "EDGE") {
                std::string from, to;
                iss >> from >> to;
                graph.edge_remove(from, to);
            }
        } else if (command == "RPO_NUMBERING") {
            // RPO_NUMBERING A — обход в reverse post-order от узла A.
            std::string id;
            iss >> id;
            graph.rpo_numbering(id);
        } else if (command == "DIJKSTRA") {
            // DIJKSTRA A — кратчайшие пути от узла A.
            std::string id;
            iss >> id;
            graph.dijkstra(id);
        } else if (command == "MAXFLOW") {
            // MAXFLOW A G — максимальный поток из A в G.
            std::string source, sink;
            iss >> source >> sink;
            graph.maxflow(source, sink);
        } else if (command == "TARJAN") {
            // TARJAN A — сильно связные компоненты, обход от A.
            std::string id;
            iss >> id;
            graph.tarjan(id);
        }
    }

    return 0;
}
