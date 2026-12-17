#pragma once
#include "book.h"
#include "selection.h"

class Criterion;

enum class TraversalOrder
{
    Ascending,
    Descending
};

class SearchTree
{
private:
    struct Node;
    std::unique_ptr<Node> root_;
    std::size_t size_;

    std::unique_ptr<Node>& findLink(const Book& key);
    static std::size_t nodeHeight(const Node* node);
    static void collect(const Node* node, const Criterion& criterion, TraversalOrder order,
                        Selection& result);

public:
    SearchTree();
    SearchTree(const SearchTree&) = delete;
    SearchTree(SearchTree&& other) noexcept;
    SearchTree& operator=(const SearchTree&) = delete;
    SearchTree& operator=(SearchTree&& other) noexcept;
    ~SearchTree();

    bool insert(const Book& book);
    bool remove(const Book& key);
    std::weak_ptr<const Book> find(const Book& key) const;
    std::size_t size() const;
    std::size_t height() const;
    Selection select(const Criterion& criterion, TraversalOrder order = TraversalOrder::Ascending) const;
};
