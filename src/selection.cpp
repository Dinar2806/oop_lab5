#include "selection.h"
#include <limits>
#include <stdexcept>
#include <utility>

Selection::Selection() : size_(0), capacity_(0) {}

Selection::Selection(const Selection& other) : Selection()
{
    if (other.capacity_ > 0) reserve(other.capacity_);
    for (std::size_t i = 0; i < other.size_; i++)
    {
        data_[i] = other.data_[i];
    }
    size_ = other.size_;
}

Selection::Selection(Selection&& other) noexcept : Selection()
{
    swap(other);
}

Selection& Selection::operator=(const Selection& other)
{
    if (this != &other)
    {
        Selection copy(other);
        swap(copy);
    }
    return *this;
}

Selection& Selection::operator=(Selection&& other) noexcept
{
    if (this != &other)
    {
        Selection moved(std::move(other));
        swap(moved);
    }
    return *this;
}

Selection::~Selection() = default;

void Selection::swap(Selection& other) noexcept
{
    data_.swap(other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void Selection::reserve(std::size_t new_capacity)
{
    auto new_data = std::make_unique<Reference[]>(new_capacity);
    for (std::size_t i = 0; i < size_; i++)
    {
        new_data[i] = std::move(data_[i]);
    }
    data_ = std::move(new_data);
    capacity_ = new_capacity;
}

void Selection::add(Reference book)
{
    if (size_ == capacity_)
    {
        if (capacity_ > std::numeric_limits<std::size_t>::max() / 2)
        {
            throw std::length_error("Достигнута предельная вместимость выборки");
        }
        std::size_t next_capacity = (capacity_ == 0) ? 1 : capacity_ * 2;
        reserve(next_capacity);
    }
    data_[size_] = std::move(book);
    size_++;
}

std::size_t Selection::size() const
{
    return size_;
}

std::size_t Selection::capacity() const
{
    return capacity_;
}

bool Selection::empty() const
{
    return size_ == 0;
}

const Selection::Reference& Selection::operator[](std::size_t index) const
{
    if (index >= size_) throw std::out_of_range("Нет записи с таким индексом");
    return data_[index];
}
