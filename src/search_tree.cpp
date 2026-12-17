#include "search_tree.h"
#include "criterion.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

struct SearchTree::Node
{
    std::shared_ptr<const Book> book;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    explicit Node(const Book& value) : book(std::make_shared<const Book>(value)) {}
};

SearchTree::SearchTree() : size_(0) {}

SearchTree::SearchTree(SearchTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

SearchTree& SearchTree::operator=(SearchTree&& other) noexcept
{
    if (this != &other)
    {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

SearchTree::~SearchTree() = default;

std::unique_ptr<SearchTree::Node>& SearchTree::findLink(const Book& key)
{
    auto* link = &root_;
    while (*link && !(key == *(*link)->book))
    {
        if (key < *(*link)->book) link = &(*link)->left;
        else link = &(*link)->right;
    }
    return *link;
}

bool SearchTree::insert(const Book& book)
{
    if (book.pages() == 0) throw std::invalid_argument("Для вставки нужна полная запись о книге");

    auto& link = findLink(book);
    if (link) return false;

    link = std::make_unique<Node>(book);
    size_++;
    return true;
}

bool SearchTree::remove(const Book& key)
{
    auto& link = findLink(key);
    if (!link) return false;

    if (link->left && link->right)
    {
        auto* successor = &link->right;
        while ((*successor)->left)
        {
            successor = &(*successor)->left;
        }
        auto removed = std::move(*successor);
        link->book = std::move(removed->book);
        *successor = std::move(removed->right);
    }
    else
    {
        auto removed = std::move(link);
        link = removed->left ? std::move(removed->left) : std::move(removed->right);
    }

    size_--;
    return true;
}

std::weak_ptr<const Book> SearchTree::find(const Book& key) const
{
    const Node* node = root_.get();
    while (node)
    {
        if (key == *node->book) return node->book;
        node = (key < *node->book) ? node->left.get() : node->right.get();
    }
    return {};
}

std::size_t SearchTree::size() const
{
    return size_;
}

std::size_t SearchTree::nodeHeight(const Node* node)
{
    if (!node) return 0;
    return 1 + std::max(nodeHeight(node->left.get()), nodeHeight(node->right.get()));
}

std::size_t SearchTree::height() const
{
    return nodeHeight(root_.get());
}

void SearchTree::collect(const Node* node, const Criterion& criterion, TraversalOrder order,
                         Selection& result)
{
    if (!node) return;

    bool ascending = (order == TraversalOrder::Ascending);
    const Node* first = ascending ? node->left.get() : node->right.get();
    const Node* second = ascending ? node->right.get() : node->left.get();

    collect(first, criterion, order, result);
    if (criterion.matches(*node->book)) result.add(node->book);
    collect(second, criterion, order, result);
}

Selection SearchTree::select(const Criterion& criterion, TraversalOrder order) const
{
    Selection result;
    collect(root_.get(), criterion, order, result);
    return result;
}
