#include "book_criterion.h"
#include "book.h"
#include <stdexcept>

BookCriterion::BookCriterion(int from_year, int to_year, int min_pages)
    : from_year_(from_year), to_year_(to_year), min_pages_(min_pages)
{
    if (from_year_ <= 0 || to_year_ < from_year_ || min_pages_ < 0)
    {
        throw std::invalid_argument("Укажите границы 0 < lo <= hi и минимум страниц >= 0");
    }
}

bool BookCriterion::matches(const Book& book) const
{
    return from_year_ <= book.year() && book.year() < to_year_ && book.pages() >= min_pages_;
}

bool AllBooksCriterion::matches(const Book&) const
{
    return true;
}
