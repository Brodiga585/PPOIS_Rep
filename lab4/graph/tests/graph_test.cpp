#include "test_framework.hpp"

#include "DirectedGraph.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
using StringGraph = graph::DirectedGraph<std::string>;
using IntGraph = graph::DirectedGraph<int>;

std::string edgeText(const std::pair<std::string, std::string>& edge)
{
    return edge.first + "->" + edge.second;
}

std::vector<std::string> collectVertices(const StringGraph& graph)
{
    std::vector<std::string> result;
    for (auto it = graph.cbegin(); it != graph.cend(); ++it)
    {
        result.push_back(*it);
    }
    return result;
}

std::vector<std::string> collectEdges(const StringGraph& graph)
{
    std::vector<std::string> result;
    for (auto it = graph.edges_cbegin(); it != graph.edges_cend(); ++it)
    {
        result.push_back(edgeText(*it));
    }
    return result;
}
}  // namespace

TEST_CASE(graph_default_state_and_text)
{
    StringGraph graph;
    CHECK(graph.empty());
    CHECK(graph.vertex_count() == 0);
    CHECK(graph.edge_count() == 0);
    CHECK(graph.begin() == graph.end());
    CHECK(graph.cbegin() == graph.cend());
    CHECK(graph.rbegin() == graph.rend());
    CHECK(graph.crbegin() == graph.crend());
    CHECK(graph.edges_begin() == graph.edges_end());
    CHECK(graph.edges_cbegin() == graph.edges_cend());
    CHECK(graph.edges_rbegin() == graph.edges_rend());
    CHECK(graph.edges_crbegin() == graph.edges_crend());

    std::ostringstream output;
    output << graph;
    CHECK(output.str() == "Vertices{}, Edges{}");

    graph.clear();
    CHECK(graph.empty());
}

TEST_CASE(graph_vertices_and_edges_operations)
{
    IntGraph graph;
    CHECK(graph.add_vertex(1));
    CHECK(!graph.add_vertex(1));
    CHECK(graph.add_vertex(2));
    CHECK(graph.add_vertex(3));
    CHECK(!graph.empty());
    CHECK(graph.vertex_count() == 3);
    CHECK(graph.contains_vertex(1));
    CHECK(graph.contains_vertex(2));
    CHECK(!graph.contains_vertex(99));

    CHECK(graph.add_edge(1, 2));
    CHECK(!graph.add_edge(1, 2));
    CHECK(graph.add_edge(2, 1));
    CHECK(graph.edge_count() == 2);
    CHECK(graph.contains_edge(1, 2));
    CHECK(graph.contains_edge(2, 1));
    CHECK(!graph.contains_edge(1, 3));
    CHECK(!graph.contains_edge(4, 1));
    CHECK(!graph.contains_edge(1, 4));

    CHECK_THROWS_AS(graph.add_edge(1, 1), std::invalid_argument);
    CHECK_THROWS_AS(graph.add_edge(1, 99), std::invalid_argument);
    CHECK_THROWS_AS(graph.add_edge(99, 1), std::invalid_argument);
}

TEST_CASE(graph_degrees)
{
    IntGraph graph;
    for (int value = 1; value <= 4; ++value)
    {
        graph.add_vertex(value);
    }
    graph.add_edge(1, 2);
    graph.add_edge(1, 3);
    graph.add_edge(2, 3);
    graph.add_edge(3, 1);

    CHECK(graph.out_degree(1) == 2);
    CHECK(graph.in_degree(1) == 1);
    CHECK(graph.degree(1) == 3);

    CHECK(graph.out_degree(2) == 1);
    CHECK(graph.in_degree(2) == 1);
    CHECK(graph.degree(2) == 2);

    CHECK(graph.out_degree(3) == 1);
    CHECK(graph.in_degree(3) == 2);
    CHECK(graph.degree(3) == 3);

    CHECK(graph.out_degree(4) == 0);
    CHECK(graph.in_degree(4) == 0);
    CHECK(graph.degree(4) == 0);

    CHECK(graph.degree(IntGraph::edge_type{1, 2}) == 2);
    CHECK_THROWS_AS(graph.degree(IntGraph::edge_type{2, 1}), std::invalid_argument);
    CHECK_THROWS_AS(graph.degree(99), std::invalid_argument);
    CHECK_THROWS_AS(graph.in_degree(99), std::invalid_argument);
    CHECK_THROWS_AS(graph.out_degree(99), std::invalid_argument);
}

TEST_CASE(graph_remove_edge_and_vertex)
{
    IntGraph graph;
    for (int value = 1; value <= 4; ++value)
    {
        graph.add_vertex(value);
    }
    graph.add_edge(1, 2);
    graph.add_edge(2, 1);
    graph.add_edge(1, 3);
    graph.add_edge(3, 4);

    CHECK(!graph.remove_edge(2, 3));
    CHECK_THROWS_AS(graph.remove_edge(1, 99), std::invalid_argument);
    CHECK_THROWS_AS(graph.remove_edge(99, 1), std::invalid_argument);

    CHECK(graph.remove_vertex(1));
    CHECK(!graph.contains_vertex(1));
    CHECK(graph.vertex_count() == 3);
    CHECK(graph.edge_count() == 1);
    CHECK(graph.contains_edge(3, 4));
    CHECK(!graph.contains_edge(1, 2));
    CHECK(!graph.contains_edge(2, 1));
    CHECK(!graph.contains_edge(1, 3));
    CHECK_THROWS_AS(graph.remove_vertex(1), std::invalid_argument);

    std::vector<std::pair<int, int>> edges;
    for (auto it = graph.edges_begin(); it != graph.edges_end(); ++it)
    {
        edges.push_back(*it);
    }
    CHECK(edges.size() == 1);
    CHECK(edges[0].first == 3);
    CHECK(edges[0].second == 4);

    CHECK(graph.remove_edge(3, 4));
    CHECK(graph.edge_count() == 0);
    CHECK(graph.remove_vertex(2));
    CHECK(graph.vertex_count() == 2);
    CHECK(graph.edge_count() == 0);
}

TEST_CASE(graph_copy_assignment_move_and_clear)
{
    IntGraph source;
    source.add_vertex(1);
    source.add_vertex(2);
    source.add_edge(1, 2);

    IntGraph copy(source);
    CHECK(copy == source);
    copy.add_vertex(3);
    CHECK(copy != source);
    CHECK(source.vertex_count() == 2);

    IntGraph assigned;
    assigned = source;
    CHECK(assigned == source);
    assigned.add_edge(2, 1);
    CHECK(assigned != source);
    CHECK(!source.contains_edge(2, 1));

    IntGraph& reference = assigned;
    assigned = reference;
    CHECK(assigned.contains_edge(2, 1));

    IntGraph moved(std::move(copy));
    CHECK(moved.vertex_count() == 3);
    IntGraph moveAssigned;
    moveAssigned = std::move(moved);
    CHECK(moveAssigned.vertex_count() == 3);

    source.clear();
    CHECK(source.empty());
    CHECK(source.vertex_count() == 0);
    CHECK(source.edge_count() == 0);
    CHECK(source.begin() == source.end());
}

TEST_CASE(graph_comparison_operators)
{
    IntGraph a;
    a.add_vertex(1);
    a.add_vertex(2);
    a.add_edge(1, 2);

    IntGraph b;
    b.add_vertex(1);
    b.add_vertex(2);
    b.add_edge(1, 2);

    CHECK(a == b);
    CHECK(!(a != b));
    CHECK(!(a < b));
    CHECK(!(a > b));
    CHECK(a <= b);
    CHECK(a >= b);

    IntGraph c;
    c.add_vertex(1);
    c.add_vertex(2);
    c.add_vertex(3);
    CHECK(a != c);
    CHECK(a < c);
    CHECK(!(c < a));
    CHECK(c > a);
    CHECK(a <= c);
    CHECK(c >= a);

    IntGraph reversed;
    reversed.add_vertex(1);
    reversed.add_vertex(2);
    reversed.add_edge(2, 1);
    CHECK(a != reversed);
    CHECK(reversed < a);
    CHECK(a > reversed);
    CHECK(reversed <= a);
    CHECK(a >= reversed);
}

TEST_CASE(graph_vertex_iterators)
{
    IntGraph graph;
    graph.add_vertex(10);
    graph.add_vertex(20);
    graph.add_vertex(30);

    std::vector<int> forward;
    for (auto it = graph.begin(); it != graph.end(); ++it)
    {
        forward.push_back(*it);
    }
    CHECK(forward == std::vector<int>({10, 20, 30}));

    std::vector<int> backward;
    for (auto it = graph.rbegin(); it != graph.rend(); ++it)
    {
        backward.push_back(*it);
    }
    CHECK(backward == std::vector<int>({30, 20, 10}));

    auto it = graph.begin();
    int* pointer = it.operator->();
    CHECK(pointer == &*it);
    *it = 15;
    CHECK(graph.contains_vertex(15));
    CHECK(!graph.contains_vertex(10));

    auto old = it++;
    CHECK(*old == 15);
    CHECK(*it == 20);
    auto oldBack = it--;
    CHECK(*oldBack == 20);
    CHECK(*it == 15);
    ++it;
    --it;
    CHECK(*it == 15);

    IntGraph::const_iterator converted = graph.begin();
    CHECK(converted == graph.begin());
    CHECK(graph.begin() == converted);
    CHECK(converted != graph.end());

    const IntGraph& constRef = graph;
    std::vector<int> constForward;
    for (auto cit = constRef.begin(); cit != constRef.end(); ++cit)
    {
        constForward.push_back(*cit);
    }
    CHECK(constForward == std::vector<int>({15, 20, 30}));

    const int* constPointer = constRef.cbegin().operator->();
    CHECK(constPointer == &*constRef.cbegin());

    std::vector<int> constBackward;
    for (auto cit = constRef.rbegin(); cit != constRef.rend(); ++cit)
    {
        constBackward.push_back(*cit);
    }
    CHECK(constBackward == std::vector<int>({30, 20, 15}));

    std::vector<int> crBackward;
    for (auto cit = constRef.crbegin(); cit != constRef.crend(); ++cit)
    {
        crBackward.push_back(*cit);
    }
    CHECK(crBackward == std::vector<int>({30, 20, 15}));

    CHECK(constRef.end() == constRef.cend());
    CHECK_THROWS_AS(--graph.begin(), std::out_of_range);
    IntGraph::iterator defaultIterator;
    CHECK_THROWS_AS(--defaultIterator, std::out_of_range);
}

TEST_CASE(graph_edge_iterators)
{
    StringGraph graph;
    graph.add_vertex("A");
    graph.add_vertex("B");
    graph.add_vertex("C");
    graph.add_edge("A", "B");
    graph.add_edge("A", "C");
    graph.add_edge("B", "C");

    CHECK(collectEdges(graph) == std::vector<std::string>({"A->B", "A->C", "B->C"}));

    std::vector<std::string> reversed;
    for (auto it = graph.edges_rbegin(); it != graph.edges_rend(); ++it)
    {
        reversed.push_back(edgeText(*it));
    }
    CHECK(reversed == std::vector<std::string>({"B->C", "A->C", "A->B"}));

    auto it = graph.edges_begin();
    CHECK_THROWS_AS(it.operator->(), std::logic_error);
    auto old = it++;
    CHECK((*old).first == "A");
    CHECK((*old).second == "B");
    CHECK((*it).first == "A");
    CHECK((*it).second == "C");
    auto oldBack = it--;
    CHECK((*oldBack).first == "A");
    CHECK((*it).first == "A");
    ++it;
    --it;
    CHECK((*it).second == "B");

    StringGraph::const_edge_iterator converted = graph.edges_begin();
    CHECK(converted == graph.edges_begin());
    CHECK(graph.edges_begin() == converted);

    const StringGraph& constRef = graph;
    std::vector<std::string> constEdges;
    for (auto cit = constRef.edges_begin(); cit != constRef.edges_end(); ++cit)
    {
        constEdges.push_back(edgeText(*cit));
    }
    CHECK(constEdges == std::vector<std::string>({"A->B", "A->C", "B->C"}));

    std::vector<std::string> constReverse;
    for (auto cit = constRef.edges_rbegin(); cit != constRef.edges_rend(); ++cit)
    {
        constReverse.push_back(edgeText(*cit));
    }
    CHECK(constReverse == std::vector<std::string>({"B->C", "A->C", "A->B"}));

    std::vector<std::string> constCrReverse;
    for (auto cit = constRef.edges_crbegin(); cit != constRef.edges_crend(); ++cit)
    {
        constCrReverse.push_back(edgeText(*cit));
    }
    CHECK(constCrReverse == constReverse);

    CHECK_THROWS_AS(--graph.edges_begin(), std::out_of_range);
    StringGraph::edge_iterator defaultIterator;
    CHECK_THROWS_AS(--defaultIterator, std::out_of_range);
}

TEST_CASE(graph_incident_edge_iterators)
{
    StringGraph graph;
    graph.add_vertex("A");
    graph.add_vertex("B");
    graph.add_vertex("C");
    graph.add_vertex("D");
    graph.add_edge("A", "B");
    graph.add_edge("A", "C");
    graph.add_edge("B", "A");
    graph.add_edge("B", "C");

    std::vector<std::string> incidentA;
    for (auto it = graph.incident_begin("A"); it != graph.incident_end("A"); ++it)
    {
        incidentA.push_back(edgeText(*it));
    }
    CHECK(incidentA == std::vector<std::string>({"A->B", "A->C", "B->A"}));

    std::vector<std::string> reverseA;
    for (auto it = graph.incident_rbegin("A"); it != graph.incident_rend("A"); ++it)
    {
        reverseA.push_back(edgeText(*it));
    }
    CHECK(reverseA == std::vector<std::string>({"B->A", "A->C", "A->B"}));

    const StringGraph& constRef = graph;
    std::vector<std::string> constIncidentB;
    for (auto it = constRef.incident_begin("B"); it != constRef.incident_end("B"); ++it)
    {
        constIncidentB.push_back(edgeText(*it));
    }
    CHECK(constIncidentB == std::vector<std::string>({"A->B", "B->A", "B->C"}));

    std::vector<std::string> constIncidentC;
    for (auto it = constRef.incident_cbegin("C"); it != constRef.incident_cend("C"); ++it)
    {
        constIncidentC.push_back(edgeText(*it));
    }
    CHECK(constIncidentC == std::vector<std::string>({"A->C", "B->C"}));

    std::vector<std::string> constReverseC;
    for (auto it = constRef.incident_crbegin("C"); it != constRef.incident_crend("C"); ++it)
    {
        constReverseC.push_back(edgeText(*it));
    }
    CHECK(constReverseC == std::vector<std::string>({"B->C", "A->C"}));

    std::vector<std::string> constReverseB;
    for (auto it = constRef.incident_rbegin("B"); it != constRef.incident_rend("B"); ++it)
    {
        constReverseB.push_back(edgeText(*it));
    }
    CHECK(constReverseB == std::vector<std::string>({"B->C", "B->A", "A->B"}));

    CHECK(graph.incident_begin("D") == graph.incident_end("D"));
    CHECK(graph.incident_rbegin("D") == graph.incident_rend("D"));
    CHECK_THROWS_AS(graph.incident_begin("X"), std::invalid_argument);
    CHECK_THROWS_AS(graph.incident_end("X"), std::invalid_argument);
    CHECK_THROWS_AS(constRef.incident_cbegin("X"), std::invalid_argument);
    CHECK_THROWS_AS(constRef.incident_cend("X"), std::invalid_argument);
    CHECK_THROWS_AS(--graph.incident_begin("A"), std::out_of_range);
}

TEST_CASE(graph_adjacent_vertex_iterators)
{
    StringGraph graph;
    graph.add_vertex("A");
    graph.add_vertex("B");
    graph.add_vertex("C");
    graph.add_edge("A", "B");
    graph.add_edge("A", "C");
    graph.add_edge("B", "C");

    std::vector<std::string> neighboursA;
    for (auto it = graph.adjacent_begin("A"); it != graph.adjacent_end("A"); ++it)
    {
        neighboursA.push_back(*it);
    }
    CHECK(neighboursA == std::vector<std::string>({"B", "C"}));

    std::vector<std::string> reverseA;
    for (auto it = graph.adjacent_rbegin("A"); it != graph.adjacent_rend("A"); ++it)
    {
        reverseA.push_back(*it);
    }
    CHECK(reverseA == std::vector<std::string>({"C", "B"}));

    const StringGraph& constRef = graph;
    std::vector<std::string> constNeighboursB;
    for (auto it = constRef.adjacent_begin("B"); it != constRef.adjacent_end("B"); ++it)
    {
        constNeighboursB.push_back(*it);
    }
    CHECK(constNeighboursB == std::vector<std::string>({"C"}));

    std::vector<std::string> constNeighboursA;
    for (auto it = constRef.adjacent_cbegin("A"); it != constRef.adjacent_cend("A"); ++it)
    {
        constNeighboursA.push_back(*it);
    }
    CHECK(constNeighboursA == std::vector<std::string>({"B", "C"}));

    std::vector<std::string> constReverseA;
    for (auto it = constRef.adjacent_crbegin("A"); it != constRef.adjacent_crend("A"); ++it)
    {
        constReverseA.push_back(*it);
    }
    CHECK(constReverseA == std::vector<std::string>({"C", "B"}));

    std::vector<std::string> constReverseB;
    for (auto it = constRef.adjacent_rbegin("B"); it != constRef.adjacent_rend("B"); ++it)
    {
        constReverseB.push_back(*it);
    }
    CHECK(constReverseB == std::vector<std::string>({"C"}));

    CHECK(graph.adjacent_begin("C") == graph.adjacent_end("C"));
    CHECK(graph.adjacent_rbegin("C") == graph.adjacent_rend("C"));
    CHECK_THROWS_AS(graph.adjacent_begin("X"), std::invalid_argument);
    CHECK_THROWS_AS(graph.adjacent_end("X"), std::invalid_argument);
    CHECK_THROWS_AS(constRef.adjacent_cbegin("X"), std::invalid_argument);
    CHECK_THROWS_AS(constRef.adjacent_cend("X"), std::invalid_argument);
    CHECK_THROWS_AS(--graph.adjacent_begin("A"), std::out_of_range);
}

TEST_CASE(graph_erase_by_iterators)
{
    IntGraph graph;
    graph.add_vertex(1);
    graph.add_vertex(2);
    graph.add_vertex(3);
    graph.add_edge(1, 2);
    graph.add_edge(2, 3);
    graph.add_edge(3, 1);

    auto vertexIt = graph.begin();
    auto nextVertex = graph.erase(vertexIt);
    CHECK(graph.vertex_count() == 2);
    CHECK(graph.edge_count() == 1);
    CHECK(nextVertex != graph.end());
    CHECK(*nextVertex == 2);
    CHECK(graph.contains_edge(2, 3));

    IntGraph::iterator defaultVertexIterator;
    CHECK_THROWS_AS(graph.erase(defaultVertexIterator), std::invalid_argument);
    CHECK_THROWS_AS(graph.erase(graph.end()), std::invalid_argument);
    IntGraph other;
    other.add_vertex(10);
    CHECK_THROWS_AS(graph.erase(other.begin()), std::invalid_argument);

    IntGraph edgeGraph;
    edgeGraph.add_vertex(1);
    edgeGraph.add_vertex(2);
    edgeGraph.add_vertex(3);
    edgeGraph.add_edge(1, 2);
    edgeGraph.add_edge(1, 3);
    edgeGraph.add_edge(2, 3);

    auto edgeIt = edgeGraph.edges_begin();
    auto nextEdge = edgeGraph.erase(edgeIt);
    CHECK(edgeGraph.edge_count() == 2);
    CHECK(!edgeGraph.contains_edge(1, 2));
    CHECK((*nextEdge).first == 1);
    CHECK((*nextEdge).second == 3);

    IntGraph::edge_iterator defaultEdgeIterator;
    CHECK_THROWS_AS(edgeGraph.erase(defaultEdgeIterator), std::invalid_argument);
    CHECK_THROWS_AS(edgeGraph.erase(edgeGraph.edges_end()), std::invalid_argument);
    CHECK_THROWS_AS(edgeGraph.erase(other.edges_begin()), std::invalid_argument);
    IntGraph emptyGraph;
    CHECK_THROWS_AS(emptyGraph.erase(emptyGraph.edges_begin()), std::invalid_argument);
}

TEST_CASE(graph_stream_representation)
{
    StringGraph graph;
    graph.add_vertex("A");
    graph.add_vertex("B");
    graph.add_vertex("C");
    graph.add_edge("A", "B");
    graph.add_edge("B", "C");

    CHECK(collectVertices(graph) == std::vector<std::string>({"A", "B", "C"}));

    std::ostringstream output;
    output << graph;
    CHECK(output.str() == "Vertices{A, B, C}, Edges{A -> B, B -> C}");
}
