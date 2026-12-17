#pragma once
#include "criterion.h"

class BookCriterion : public Criterion
{
private:
    int from_year_;
    int to_year_;
    int min_pages_;

public:
    BookCriterion(int from_year, int to_year, int min_pages);
    bool matches(const Book& book) const override;
};

class AllBooksCriterion : public Criterion
{
public:
    bool matches(const Book& book) const override;
};
