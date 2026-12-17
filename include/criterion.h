#pragma once

class Book;

class Criterion
{
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Book& book) const = 0;
};
