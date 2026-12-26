#pragma once

#include <algorithm>
#include <stdexcept>

namespace graph
{
template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::find_vertex_index(const T& value) const
{
    const auto it = std::find(vertices_.begin(), vertices_.end(), value);
    if (it == vertices_.end())
    {
        return vertices_.size();
    }
    return static_cast<size_type>(it - vertices_.begin());
}

template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::vertex_index(const T& value) const
{
    const size_type index = find_vertex_index(value);
    if (index == vertices_.size())
    {
        throw std::invalid_argument("Vertex is not in graph");
    }
    return index;
}

template<class T>
typename DirectedGraph<T>::edge_type
DirectedGraph<T>::edge_at(size_type position) const
{
    const size_type count = vertices_.size();
    const size_type from = position / count;
    const size_type to = position % count;
    return {vertices_[from], vertices_[to]};
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
DirectedGraph<T>::BasicIterator<IsConst, Kind>::BasicIterator(
    Graph* graph, size_type position, size_type owner)
    : graph_(graph), position_(position), owner_(owner)
{
    seek_forward();
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::BasicIterator<IsConst, Kind>::limit() const noexcept
{
    if constexpr (Kind == detail::Iteration::vertices ||
                  Kind == detail::Iteration::adjacent_vertices)
    {
        return graph_ ? graph_->vertex_count() : 0;
    }
    else
    {
        const size_type count = graph_ ? graph_->vertex_count() : 0;
        return count * count;
    }
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
bool DirectedGraph<T>::BasicIterator<IsConst, Kind>::matches(
    size_type position) const noexcept
{
    if constexpr (Kind == detail::Iteration::vertices)
    {
        return true;
    }
    else if constexpr (Kind == detail::Iteration::edges ||
                       Kind == detail::Iteration::incident_edges)
    {
        const size_type count = graph_->vertex_count();
        if (count == 0)
        {
            return false;
        }
        const size_type from = position / count;
        const size_type to = position % count;
        if (graph_->adjacency_[from][to] == 0)
        {
            return false;
        }
        if constexpr (Kind == detail::Iteration::incident_edges)
        {
            return from == owner_ || to == owner_;
        }
        return true;
    }
    else
    {
        return position < graph_->vertex_count() &&
               graph_->adjacency_[owner_][position] != 0;
    }
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
void DirectedGraph<T>::BasicIterator<IsConst, Kind>::seek_forward() noexcept
{
    while (position_ < limit() && !matches(position_))
    {
        ++position_;
    }
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
template<bool C, std::enable_if_t<C, int>>
DirectedGraph<T>::BasicIterator<IsConst, Kind>::BasicIterator(
    const typename DirectedGraph<T>::template BasicIterator<false, Kind>& other)
    : graph_(other.graph_), position_(other.position_), owner_(other.owner_)
{
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>::reference
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator*() const
{
    if constexpr (yields_edge)
    {
        return graph_->edge_at(position_);
    }
    else
    {
        return graph_->vertices_[position_];
    }
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>::pointer
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator->() const
{
    if constexpr (yields_edge)
    {
        throw std::logic_error("Edge iterators return values by value");
    }
    else
    {
        return &graph_->vertices_[position_];
    }
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>&
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator++()
{
    ++position_;
    seek_forward();
    return *this;
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator++(int)
{
    auto copy = *this;
    ++(*this);
    return copy;
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>&
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator--()
{
    if (!graph_ || position_ == 0)
    {
        throw std::out_of_range("Cannot decrement begin iterator");
    }

    size_type previous = position_;
    while (previous > 0)
    {
        --previous;
        if (matches(previous))
        {
            position_ = previous;
            return *this;
        }
    }
    throw std::out_of_range("Cannot decrement begin iterator");
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
typename DirectedGraph<T>::template BasicIterator<IsConst, Kind>
DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator--(int)
{
    auto copy = *this;
    --(*this);
    return copy;
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
template<bool OtherConst>
bool DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator==(
    const BasicIterator<OtherConst, Kind>& other) const noexcept
{
    return graph_ == other.graph_ && position_ == other.position_ &&
           owner_ == other.owner_;
}

template<class T>
template<bool IsConst, detail::Iteration Kind>
template<bool OtherConst>
bool DirectedGraph<T>::BasicIterator<IsConst, Kind>::operator!=(
    const BasicIterator<OtherConst, Kind>& other) const noexcept
{
    return !(*this == other);
}

template<class T>
DirectedGraph<T>::DirectedGraph() = default;

template<class T>
DirectedGraph<T>::DirectedGraph(const DirectedGraph& other)
    : vertices_(other.vertices_),
      adjacency_(other.adjacency_),
      edge_count_(other.edge_count_)
{
}

template<class T>
DirectedGraph<T>& DirectedGraph<T>::operator=(const DirectedGraph& other)
{
    if (this != &other)
    {
        vertices_ = other.vertices_;
        adjacency_ = other.adjacency_;
        edge_count_ = other.edge_count_;
    }
    return *this;
}

template<class T>
DirectedGraph<T>::DirectedGraph(DirectedGraph&& other) noexcept = default;

template<class T>
DirectedGraph<T>& DirectedGraph<T>::operator=(DirectedGraph&& other) noexcept = default;

template<class T>
DirectedGraph<T>::~DirectedGraph() = default;

template<class T>
bool DirectedGraph<T>::empty() const noexcept
{
    return vertices_.empty();
}

template<class T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::vertex_count() const noexcept
{
    return vertices_.size();
}

template<class T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::edge_count() const noexcept
{
    return edge_count_;
}

template<class T>
bool DirectedGraph<T>::contains_vertex(const T& value) const
{
    return find_vertex_index(value) != vertices_.size();
}

template<class T>
bool DirectedGraph<T>::contains_edge(const T& from, const T& to) const
{
    const size_type from_index = find_vertex_index(from);
    const size_type to_index = find_vertex_index(to);
    if (from_index == vertices_.size() || to_index == vertices_.size())
    {
        return false;
    }
    return adjacency_[from_index][to_index] != 0;
}

template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::in_degree(const T& value) const
{
    const size_type index = vertex_index(value);
    size_type result = 0;
    for (size_type row = 0; row < vertices_.size(); ++row)
    {
        result += adjacency_[row][index] != 0 ? 1U : 0U;
    }
    return result;
}

template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::out_degree(const T& value) const
{
    const size_type index = vertex_index(value);
    size_type result = 0;
    for (size_type column = 0; column < vertices_.size(); ++column)
    {
        result += adjacency_[index][column] != 0 ? 1U : 0U;
    }
    return result;
}

template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::degree(const T& value) const
{
    return in_degree(value) + out_degree(value);
}

template<class T>
typename DirectedGraph<T>::size_type
DirectedGraph<T>::degree(const edge_type& edge) const
{
    if (!contains_edge(edge.first, edge.second))
    {
        throw std::invalid_argument("Edge is not in graph");
    }
    return 2;
}

template<class T>
bool DirectedGraph<T>::add_vertex(const T& value)
{
    if (contains_vertex(value))
    {
        return false;
    }
    vertices_.push_back(value);
    const size_type new_size = vertices_.size();
    for (auto& row : adjacency_)
    {
        row.push_back(0);
    }
    adjacency_.push_back(std::vector<matrix_cell_type>(new_size, 0));
    return true;
}

template<class T>
bool DirectedGraph<T>::add_edge(const T& from, const T& to)
{
    const size_type from_index = vertex_index(from);
    const size_type to_index = vertex_index(to);
    if (from_index == to_index)
    {
        throw std::invalid_argument("Self-loops are not supported");
    }
    if (adjacency_[from_index][to_index] != 0)
    {
        return false;
    }
    adjacency_[from_index][to_index] = 1;
    ++edge_count_;
    return true;
}

template<class T>
bool DirectedGraph<T>::remove_edge(const T& from, const T& to)
{
    const size_type from_index = vertex_index(from);
    const size_type to_index = vertex_index(to);
    if (adjacency_[from_index][to_index] == 0)
    {
        return false;
    }
    adjacency_[from_index][to_index] = 0;
    --edge_count_;
    return true;
}

template<class T>
bool DirectedGraph<T>::remove_vertex(const T& value)
{
    const size_type index = vertex_index(value);
    const size_type count = vertices_.size();
    size_type removed_edges = 0;
    for (size_type i = 0; i < count; ++i)
    {
        if (adjacency_[index][i] != 0)
        {
            ++removed_edges;
        }
        if (adjacency_[i][index] != 0)
        {
            ++removed_edges;
        }
    }
    edge_count_ -= removed_edges;

    adjacency_.erase(adjacency_.begin() + static_cast<difference_type>(index));
    for (auto& row : adjacency_)
    {
        row.erase(row.begin() + static_cast<difference_type>(index));
    }
    vertices_.erase(vertices_.begin() + static_cast<difference_type>(index));
    return true;
}

template<class T>
void DirectedGraph<T>::clear() noexcept
{
    vertices_.clear();
    adjacency_.clear();
    edge_count_ = 0;
}

template<class T>
typename DirectedGraph<T>::iterator DirectedGraph<T>::begin()
{
    return iterator(this, 0);
}

template<class T>
typename DirectedGraph<T>::iterator DirectedGraph<T>::end()
{
    return iterator(this, vertex_count());
}

template<class T>
typename DirectedGraph<T>::const_iterator DirectedGraph<T>::begin() const
{
    return cbegin();
}

template<class T>
typename DirectedGraph<T>::const_iterator DirectedGraph<T>::end() const
{
    return cend();
}

template<class T>
typename DirectedGraph<T>::const_iterator DirectedGraph<T>::cbegin() const
{
    return const_iterator(this, 0);
}

template<class T>
typename DirectedGraph<T>::const_iterator DirectedGraph<T>::cend() const
{
    return const_iterator(this, vertex_count());
}

template<class T>
typename DirectedGraph<T>::reverse_iterator DirectedGraph<T>::rbegin()
{
    return reverse_iterator(end());
}

template<class T>
typename DirectedGraph<T>::reverse_iterator DirectedGraph<T>::rend()
{
    return reverse_iterator(begin());
}

template<class T>
typename DirectedGraph<T>::const_reverse_iterator DirectedGraph<T>::rbegin() const
{
    return crbegin();
}

template<class T>
typename DirectedGraph<T>::const_reverse_iterator DirectedGraph<T>::rend() const
{
    return crend();
}

template<class T>
typename DirectedGraph<T>::const_reverse_iterator DirectedGraph<T>::crbegin() const
{
    return const_reverse_iterator(cend());
}

template<class T>
typename DirectedGraph<T>::const_reverse_iterator DirectedGraph<T>::crend() const
{
    return const_reverse_iterator(cbegin());
}

template<class T>
typename DirectedGraph<T>::edge_iterator DirectedGraph<T>::edges_begin()
{
    return edge_iterator(this, 0);
}

template<class T>
typename DirectedGraph<T>::edge_iterator DirectedGraph<T>::edges_end()
{
    const size_type count = vertex_count();
    return edge_iterator(this, count * count);
}

template<class T>
typename DirectedGraph<T>::const_edge_iterator DirectedGraph<T>::edges_begin() const
{
    return edges_cbegin();
}

template<class T>
typename DirectedGraph<T>::const_edge_iterator DirectedGraph<T>::edges_end() const
{
    return edges_cend();
}

template<class T>
typename DirectedGraph<T>::const_edge_iterator DirectedGraph<T>::edges_cbegin() const
{
    return const_edge_iterator(this, 0);
}

template<class T>
typename DirectedGraph<T>::const_edge_iterator DirectedGraph<T>::edges_cend() const
{
    const size_type count = vertex_count();
    return const_edge_iterator(this, count * count);
}

template<class T>
typename DirectedGraph<T>::reverse_edge_iterator DirectedGraph<T>::edges_rbegin()
{
    return reverse_edge_iterator(edges_end());
}

template<class T>
typename DirectedGraph<T>::reverse_edge_iterator DirectedGraph<T>::edges_rend()
{
    return reverse_edge_iterator(edges_begin());
}

template<class T>
typename DirectedGraph<T>::const_reverse_edge_iterator
DirectedGraph<T>::edges_rbegin() const
{
    return edges_crbegin();
}

template<class T>
typename DirectedGraph<T>::const_reverse_edge_iterator
DirectedGraph<T>::edges_rend() const
{
    return edges_crend();
}

template<class T>
typename DirectedGraph<T>::const_reverse_edge_iterator
DirectedGraph<T>::edges_crbegin() const
{
    return const_reverse_edge_iterator(edges_cend());
}

template<class T>
typename DirectedGraph<T>::const_reverse_edge_iterator
DirectedGraph<T>::edges_crend() const
{
    return const_reverse_edge_iterator(edges_cbegin());
}

template<class T>
typename DirectedGraph<T>::incident_iterator
DirectedGraph<T>::incident_begin(const T& value)
{
    return incident_iterator(this, 0, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::incident_iterator
DirectedGraph<T>::incident_end(const T& value)
{
    const size_type count = vertex_count();
    return incident_iterator(this, count * count, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::const_incident_iterator
DirectedGraph<T>::incident_begin(const T& value) const
{
    return incident_cbegin(value);
}

template<class T>
typename DirectedGraph<T>::const_incident_iterator
DirectedGraph<T>::incident_end(const T& value) const
{
    return incident_cend(value);
}

template<class T>
typename DirectedGraph<T>::const_incident_iterator
DirectedGraph<T>::incident_cbegin(const T& value) const
{
    return const_incident_iterator(this, 0, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::const_incident_iterator
DirectedGraph<T>::incident_cend(const T& value) const
{
    const size_type count = vertex_count();
    return const_incident_iterator(this, count * count, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::reverse_incident_iterator
DirectedGraph<T>::incident_rbegin(const T& value)
{
    return reverse_incident_iterator(incident_end(value));
}

template<class T>
typename DirectedGraph<T>::reverse_incident_iterator
DirectedGraph<T>::incident_rend(const T& value)
{
    return reverse_incident_iterator(incident_begin(value));
}

template<class T>
typename DirectedGraph<T>::const_reverse_incident_iterator
DirectedGraph<T>::incident_rbegin(const T& value) const
{
    return incident_crbegin(value);
}

template<class T>
typename DirectedGraph<T>::const_reverse_incident_iterator
DirectedGraph<T>::incident_rend(const T& value) const
{
    return incident_crend(value);
}

template<class T>
typename DirectedGraph<T>::const_reverse_incident_iterator
DirectedGraph<T>::incident_crbegin(const T& value) const
{
    return const_reverse_incident_iterator(incident_cend(value));
}

template<class T>
typename DirectedGraph<T>::const_reverse_incident_iterator
DirectedGraph<T>::incident_crend(const T& value) const
{
    return const_reverse_incident_iterator(incident_cbegin(value));
}

template<class T>
typename DirectedGraph<T>::adjacent_iterator
DirectedGraph<T>::adjacent_begin(const T& value)
{
    return adjacent_iterator(this, 0, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::adjacent_iterator
DirectedGraph<T>::adjacent_end(const T& value)
{
    return adjacent_iterator(this, vertex_count(), vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::const_adjacent_iterator
DirectedGraph<T>::adjacent_begin(const T& value) const
{
    return adjacent_cbegin(value);
}

template<class T>
typename DirectedGraph<T>::const_adjacent_iterator
DirectedGraph<T>::adjacent_end(const T& value) const
{
    return adjacent_cend(value);
}

template<class T>
typename DirectedGraph<T>::const_adjacent_iterator
DirectedGraph<T>::adjacent_cbegin(const T& value) const
{
    return const_adjacent_iterator(this, 0, vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::const_adjacent_iterator
DirectedGraph<T>::adjacent_cend(const T& value) const
{
    return const_adjacent_iterator(this, vertex_count(), vertex_index(value));
}

template<class T>
typename DirectedGraph<T>::reverse_adjacent_iterator
DirectedGraph<T>::adjacent_rbegin(const T& value)
{
    return reverse_adjacent_iterator(adjacent_end(value));
}

template<class T>
typename DirectedGraph<T>::reverse_adjacent_iterator
DirectedGraph<T>::adjacent_rend(const T& value)
{
    return reverse_adjacent_iterator(adjacent_begin(value));
}

template<class T>
typename DirectedGraph<T>::const_reverse_adjacent_iterator
DirectedGraph<T>::adjacent_rbegin(const T& value) const
{
    return adjacent_crbegin(value);
}

template<class T>
typename DirectedGraph<T>::const_reverse_adjacent_iterator
DirectedGraph<T>::adjacent_rend(const T& value) const
{
    return adjacent_crend(value);
}

template<class T>
typename DirectedGraph<T>::const_reverse_adjacent_iterator
DirectedGraph<T>::adjacent_crbegin(const T& value) const
{
    return const_reverse_adjacent_iterator(adjacent_cend(value));
}

template<class T>
typename DirectedGraph<T>::const_reverse_adjacent_iterator
DirectedGraph<T>::adjacent_crend(const T& value) const
{
    return const_reverse_adjacent_iterator(adjacent_cbegin(value));
}

template<class T>
typename DirectedGraph<T>::iterator DirectedGraph<T>::erase(iterator position)
{
    if (position.graph_ != this || position.position_ >= vertex_count())
    {
        throw std::invalid_argument("Invalid vertex iterator");
    }
    const size_type index = position.position_;
    const T value = vertices_[index];
    remove_vertex(value);
    return iterator(this, index);
}

template<class T>
typename DirectedGraph<T>::edge_iterator
DirectedGraph<T>::erase(edge_iterator position)
{
    const size_type count = vertex_count();
    if (position.graph_ != this || count == 0 ||
        position.position_ >= count * count)
    {
        throw std::invalid_argument("Invalid edge iterator");
    }
    const size_type from = position.position_ / count;
    const size_type to = position.position_ % count;
    if (adjacency_[from][to] == 0)
    {
        throw std::invalid_argument("Invalid edge iterator");
    }
    const T from_value = vertices_[from];
    const T to_value = vertices_[to];
    remove_edge(from_value, to_value);
    return edge_iterator(this, position.position_);
}

template<class T>
bool operator==(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    return lhs.vertices_ == rhs.vertices_ && lhs.adjacency_ == rhs.adjacency_;
}

template<class T>
bool operator!=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    return !(lhs == rhs);
}

template<class T>
bool operator<(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    if (lhs.vertices_ < rhs.vertices_)
    {
        return true;
    }
    if (rhs.vertices_ < lhs.vertices_)
    {
        return false;
    }
    return lhs.adjacency_ < rhs.adjacency_;
}

template<class T>
bool operator>(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    return rhs < lhs;
}

template<class T>
bool operator<=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    return !(rhs < lhs);
}

template<class T>
bool operator>=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs)
{
    return !(lhs < rhs);
}

template<class T>
std::ostream& operator<<(std::ostream& output, const DirectedGraph<T>& graph)
{
    output << "Vertices{";
    bool first = true;
    std::for_each(graph.cbegin(), graph.cend(), [&output, &first](const T& vertex) {
        if (!first)
        {
            output << ", ";
        }
        first = false;
        output << vertex;
    });
    output << "}, Edges{";
    first = true;
    std::for_each(graph.edges_cbegin(), graph.edges_cend(),
                  [&output, &first](const typename DirectedGraph<T>::edge_type& edge) {
                      if (!first)
                      {
                          output << ", ";
                      }
                      first = false;
                      output << edge.first << " -> " << edge.second;
                  });
    return output << '}';
}
}  // namespace graph
