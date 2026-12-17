#pragma once
#include <cstddef>
#include <iosfwd>
#include <string>

class Book
{
private:
    std::string title_;
    std::string author_;
    int year_;
    int pages_;
    static std::size_t live_count_;

public:
    Book(std::string title, std::string author, int year, int pages);
    explicit Book(int year);
    Book(const Book& other);
    Book(Book&& other) noexcept;
    ~Book();

    const std::string& title() const;
    const std::string& author() const;
    int year() const;
    int pages() const;
    static std::size_t liveCount();

    bool operator<(const Book& other) const;
    bool operator==(const Book& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Book& book);
};
