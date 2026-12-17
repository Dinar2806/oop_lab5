#include <iostream>
#include "book_criterion.h"
#include "search_tree.h"

void print_selection(const Selection& selection)
{
    std::cout << "Записей: " << selection.size() << '\n';
    for (std::size_t i = 0; i < selection.size(); i++)
    {
        if (auto book = selection[i].lock()) std::cout << *book << '\n';
        else std::cout << "[ссылка истекла]\n";
    }
}

int main()
{
    SearchTree books;
    books.insert(Book("Мастер и Маргарита", "Булгаков", 1967, 480));
    books.insert(Book("Мы", "Замятин", 1924, 224));
    books.insert(Book("Обитаемый остров", "Стругацкие", 1969, 416));
    books.insert(Book("Доктор Живаго", "Пастернак", 1957, 592));
    books.insert(Book("Пикник на обочине", "Стругацкие", 1972, 192));
    books.insert(Book("Один день Ивана Денисовича", "Солженицын", 1962, 128));

    std::cout << "Симметричный обход. Высота дерева: " << books.height() << '\n';
    print_selection(books.select(AllBooksCriterion()));

    std::cout << "\nВыборка по критерию «год в [1957, 1972), страниц не меньше 300»\n";
    Selection selected = books.select(BookCriterion(1957, 1972, 300));
    print_selection(selected);

    books.remove(Book(1967));
    std::cout << "\nТа же выборка после удаления книги за 1967 год\n";
    print_selection(selected);
    return 0;
}
