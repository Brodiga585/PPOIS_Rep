#include "DirectedGraph.hpp"

#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace
{
using StringGraph = graph::DirectedGraph<std::string>;

void printMenu()
{
    std::cout << "\n=== Lab 4. Variant 2: Directed graph (adjacency matrix) ===\n"
              << "1. Show graph, counts and iterators\n"
              << "2. Add vertex\n"
              << "3. Add directed edge\n"
              << "4. Remove vertex by value\n"
              << "5. Remove edge by value\n"
              << "6. Check vertices/edges and compute degrees\n"
              << "7. Show incident edges and outgoing neighbours\n"
              << "8. Remove vertex or edge by iterator\n"
              << "9. Copy, assignment and comparison demo\n"
              << "10. Clear graph\n"
              << "0. Exit\n";
}

void printVertices(const StringGraph& graph, const std::string& title)
{
    std::cout << title << " forward: [";
    bool first = true;
    for (auto it = graph.cbegin(); it != graph.cend(); ++it)
    {
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << *it;
    }
    std::cout << "] reverse: [";
    first = true;
    for (auto it = graph.crbegin(); it != graph.crend(); ++it)
    {
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << *it;
    }
    std::cout << "]\n";
}

void printEdges(const StringGraph& graph, const std::string& title)
{
    std::cout << title << " forward: [";
    bool first = true;
    for (auto it = graph.edges_cbegin(); it != graph.edges_cend(); ++it)
    {
        const auto edge = *it;
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << edge.first << " -> " << edge.second;
    }
    std::cout << "] reverse: [";
    first = true;
    for (auto it = graph.edges_crbegin(); it != graph.edges_crend(); ++it)
    {
        const auto edge = *it;
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << edge.first << " -> " << edge.second;
    }
    std::cout << "]\n";
}

void showGraph(const StringGraph& graph)
{
    std::cout << "Text representation: " << graph << '\n'
              << "Empty: " << (graph.empty() ? "yes" : "no") << '\n'
              << "Vertices: " << graph.vertex_count()
              << ", edges: " << graph.edge_count() << '\n';
    printVertices(graph, "Vertices");
    printEdges(graph, "Edges");
}

void showIncidentAndAdjacent(const StringGraph& graph, const std::string& vertex)
{
    std::cout << "Incident edges of " << vertex << " forward: [";
    bool first = true;
    for (auto it = graph.incident_cbegin(vertex); it != graph.incident_cend(vertex); ++it)
    {
        const auto edge = *it;
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << edge.first << " -> " << edge.second;
    }
    std::cout << "] reverse: [";
    first = true;
    for (auto it = graph.incident_crbegin(vertex); it != graph.incident_crend(vertex); ++it)
    {
        const auto edge = *it;
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << edge.first << " -> " << edge.second;
    }
    std::cout << "]\n";

    std::cout << "Outgoing adjacent vertices of " << vertex << " forward: [";
    first = true;
    for (auto it = graph.adjacent_cbegin(vertex); it != graph.adjacent_cend(vertex); ++it)
    {
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << *it;
    }
    std::cout << "] reverse: [";
    first = true;
    for (auto it = graph.adjacent_crbegin(vertex); it != graph.adjacent_crend(vertex); ++it)
    {
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << *it;
    }
    std::cout << "]\n";
}

StringGraph buildSampleGraph()
{
    StringGraph graph;
    graph.add_vertex("Minsk");
    graph.add_vertex("Moscow");
    graph.add_vertex("Warsaw");
    graph.add_vertex("Berlin");
    graph.add_edge("Minsk", "Moscow");
    graph.add_edge("Minsk", "Warsaw");
    graph.add_edge("Moscow", "Berlin");
    graph.add_edge("Warsaw", "Berlin");
    graph.add_edge("Berlin", "Minsk");
    return graph;
}

bool readToken(const std::string& prompt, std::string& value)
{
    std::cout << prompt << std::flush;
    if (!(std::cin >> value))
    {
        if (!std::cin.eof())
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input.\n";
        }
        return false;
    }
    return true;
}
}  // namespace

int main()
{
    StringGraph graph = buildSampleGraph();
    std::cout << "Sample directed graph of cities loaded.\n";

    bool running = true;
    while (running)
    {
        printMenu();
        std::cout << "Choose an option: " << std::flush;

        int choice = 0;
        if (!(std::cin >> choice))
        {
            if (std::cin.eof())
            {
                break;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input, please enter a number.\n";
            continue;
        }

        try
        {
            switch (choice)
            {
            case 1:
                showGraph(graph);
                break;
            case 2:
            {
                std::string vertex;
                if (!readToken("Vertex name: ", vertex))
                {
                    running = false;
                    break;
                }
                if (graph.add_vertex(vertex))
                {
                    std::cout << "Vertex '" << vertex << "' added.\n";
                }
                else
                {
                    std::cout << "Vertex '" << vertex << "' already exists.\n";
                }
                break;
            }
            case 3:
            {
                std::string from;
                std::string to;
                if (!readToken("From vertex: ", from) || !readToken("To vertex: ", to))
                {
                    running = false;
                    break;
                }
                if (graph.add_edge(from, to))
                {
                    std::cout << "Edge " << from << " -> " << to << " added.\n";
                }
                else
                {
                    std::cout << "Edge " << from << " -> " << to << " already exists.\n";
                }
                break;
            }
            case 4:
            {
                std::string vertex;
                if (!readToken("Vertex name: ", vertex))
                {
                    running = false;
                    break;
                }
                graph.remove_vertex(vertex);
                std::cout << "Vertex '" << vertex << "' removed.\n";
                break;
            }
            case 5:
            {
                std::string from;
                std::string to;
                if (!readToken("From vertex: ", from) || !readToken("To vertex: ", to))
                {
                    running = false;
                    break;
                }
                if (graph.remove_edge(from, to))
                {
                    std::cout << "Edge " << from << " -> " << to << " removed.\n";
                }
                else
                {
                    std::cout << "Edge " << from << " -> " << to << " does not exist.\n";
                }
                break;
            }
            case 6:
            {
                std::string vertex;
                std::string from;
                std::string to;
                if (!readToken("Vertex name: ", vertex) ||
                    !readToken("Edge from: ", from) || !readToken("Edge to: ", to))
                {
                    running = false;
                    break;
                }
                std::cout << "Contains vertex '" << vertex << "': "
                          << (graph.contains_vertex(vertex) ? "yes" : "no") << '\n';
                if (graph.contains_vertex(vertex))
                {
                    std::cout << "Degree of " << vertex
                              << " (in/out/total): " << graph.in_degree(vertex)
                              << '/' << graph.out_degree(vertex)
                              << '/' << graph.degree(vertex) << '\n';
                }
                const bool hasEdge = graph.contains_edge(from, to);
                std::cout << "Contains edge " << from << " -> " << to << ": "
                          << (hasEdge ? "yes" : "no") << '\n';
                if (hasEdge)
                {
                    std::cout << "Degree of edge " << from << " -> " << to << ": "
                              << graph.degree(std::make_pair(from, to)) << '\n';
                }
                break;
            }
            case 7:
            {
                std::string vertex;
                if (!readToken("Vertex name: ", vertex))
                {
                    running = false;
                    break;
                }
                if (!graph.contains_vertex(vertex))
                {
                    std::cout << "Vertex '" << vertex << "' is not in the graph.\n";
                    break;
                }
                showIncidentAndAdjacent(graph, vertex);
                break;
            }
            case 8:
            {
                std::string mode;
                if (!readToken("Remove (v)ertex or (e)dge by iterator: ", mode))
                {
                    running = false;
                    break;
                }
                if (mode == "v")
                {
                    std::string vertex;
                    if (!readToken("Vertex name: ", vertex))
                    {
                        running = false;
                        break;
                    }
                    bool found = false;
                    for (auto it = graph.begin(); it != graph.end(); ++it)
                    {
                        if (*it == vertex)
                        {
                            graph.erase(it);
                            found = true;
                            break;
                        }
                    }
                    std::cout << (found ? "Removed vertex '" + vertex + "'."
                                        : "Vertex '" + vertex + "' not found.")
                              << '\n';
                }
                else if (mode == "e")
                {
                    std::string from;
                    std::string to;
                    if (!readToken("From vertex: ", from) || !readToken("To vertex: ", to))
                    {
                        running = false;
                        break;
                    }
                    bool found = false;
                    for (auto it = graph.edges_begin(); it != graph.edges_end(); ++it)
                    {
                        const auto edge = *it;
                        if (edge.first == from && edge.second == to)
                        {
                            graph.erase(it);
                            found = true;
                            break;
                        }
                    }
                    std::cout << (found ? "Removed edge " + from + " -> " + to + "."
                                        : "Edge " + from + " -> " + to + " not found.")
                              << '\n';
                }
                else
                {
                    std::cout << "Unknown mode.\n";
                }
                break;
            }
            case 9:
            {
                StringGraph copy(graph);
                StringGraph assigned;
                assigned = graph;
                std::cout << "Copy equals original: " << (copy == graph ? "yes" : "no") << '\n';
                std::cout << "Assigned equals original: "
                          << (assigned == graph ? "yes" : "no") << '\n';
                std::cout << "Original < copy: " << (graph < copy ? "yes" : "no")
                          << ", original <= copy: " << (graph <= copy ? "yes" : "no")
                          << ", original > copy: " << (graph > copy ? "yes" : "no")
                          << ", original >= copy: " << (graph >= copy ? "yes" : "no")
                          << ", original != copy: " << (graph != copy ? "yes" : "no")
                          << '\n';
                const std::string temporary = "__copy_only__";
                if (copy.add_vertex(temporary))
                {
                    std::cout << "After adding a vertex to copy: original vertices = "
                              << graph.vertex_count() << ", copy vertices = "
                              << copy.vertex_count() << " (deep copy)\n";
                    copy.remove_vertex(temporary);
                }
                break;
            }
            case 10:
                graph.clear();
                std::cout << "Graph cleared. Empty: " << (graph.empty() ? "yes" : "no")
                          << '\n';
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "Unknown option.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Error: " << error.what() << '\n';
        }
    }
    return 0;
}
