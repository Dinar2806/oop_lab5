#pragma once
#include <cstddef>
#include <memory>

class Book;

class Selection
{
public:
    using Reference = std::weak_ptr<const Book>;

private:
    std::unique_ptr<Reference[]> data_;
    std::size_t size_;
    std::size_t capacity_;

    void reserve(std::size_t new_capacity);
    void swap(Selection& other) noexcept;

public:
    Selection();
    Selection(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(const Selection& other);
    Selection& operator=(Selection&& other) noexcept;
    ~Selection();

    void add(Reference book);
    std::size_t size() const;
    std::size_t capacity() const;
    bool empty() const;
    const Reference& operator[](std::size_t index) const;
};
