#include <gtest/gtest.h>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "book_criterion.h"
#include "search_tree.h"

static_assert(!std::is_copy_constructible_v<SearchTree>);
static_assert(!std::is_copy_assignable_v<SearchTree>);

void expect_years(const Selection& selection, std::initializer_list<int> years)
{
    ASSERT_EQ(selection.size(), years.size());
    std::size_t index = 0;
    for (int year : years)
    {
        auto book = selection[index++].lock();
        ASSERT_NE(book, nullptr);
        EXPECT_EQ(book->year(), year);
    }
}

class TreeTest : public testing::Test
{
protected:
    SearchTree books;

    void SetUp() override
    {
        books.insert(Book("Книга А", "Иванов", 2000, 350));
        books.insert(Book("Книга Б", "Петров", 1990, 300));
        books.insert(Book("Книга В", "Сидоров", 2010, 450));
        books.insert(Book("Книга Г", "Волков", 1980, 500));
        books.insert(Book("Книга Д", "Орлов", 2005, 299));
        books.insert(Book("Книга Е", "Гусев", 2007, 301));
        books.insert(Book("Книга Ж", "Егоров", 2020, 100));
    }
};

TEST(BookTest, ComparisonUsesOnlyPublicationYear) {
    Book book("Книга А", "Иванов", 2000, 350);
    Book same_year("Книга Б", "Петров", 2000, 500);
    EXPECT_EQ(book, same_year);
    EXPECT_EQ(book, Book(2000));
    EXPECT_FALSE(book < same_year);
    EXPECT_FALSE(same_year < book);
    EXPECT_LT(Book(1999), book);
}

TEST(BookTest, ValidatesFieldsAndPrintsInTableOrder) {
    EXPECT_THROW(Book("", "Иванов", 2000, 350), std::invalid_argument);
    EXPECT_THROW(Book("Книга", "", 2000, 350), std::invalid_argument);
    EXPECT_THROW(Book("Книга", "Иванов", 2000, 0), std::invalid_argument);
    EXPECT_THROW(Book("Книга", "Иванов", -1, 350), std::invalid_argument);
    EXPECT_THROW(Book(0), std::invalid_argument);
    EXPECT_EQ(Book::liveCount(), 0u);

    Book key(2000);
    EXPECT_TRUE(key.title().empty());
    EXPECT_TRUE(key.author().empty());
    EXPECT_EQ(key.pages(), 0);

    std::ostringstream os;
    os << Book("Книга", "Иванов", 2000, 350);
    EXPECT_EQ(os.str(), "Книга Иванов 2000 350");
}

TEST(BookTest, CountsCopiedAndMovedInstances) {
    {
        Book original("Книга", "Иванов", 2000, 350);
        Book copy(original);
        Book moved(std::move(copy));
        EXPECT_EQ(Book::liveCount(), 3u);
        EXPECT_EQ(moved.title(), original.title());
        EXPECT_EQ(moved.pages(), original.pages());
        EXPECT_EQ(copy.year(), 2000);
        EXPECT_EQ(copy.pages(), 0);
    }
    EXPECT_EQ(Book::liveCount(), 0u);
}

TEST(SearchTreeTest, InsertionRejectsDuplicateKey) {
    SearchTree books;
    EXPECT_TRUE(books.insert(Book("Книга А", "Иванов", 2000, 350)));
    EXPECT_EQ(books.size(), 1u);
    EXPECT_FALSE(books.insert(Book("Книга Б", "Петров", 2000, 500)));
    EXPECT_EQ(books.size(), 1u);
    EXPECT_THROW(books.insert(Book(1999)), std::invalid_argument);
    EXPECT_EQ(books.size(), 1u);

    auto stored = books.find(Book(2000)).lock();
    ASSERT_NE(stored, nullptr);
    EXPECT_EQ(stored->title(), "Книга А");
}

TEST_F(TreeTest, FindsStoredBookByYearOnly) {
    auto book = books.find(Book(2005)).lock();
    ASSERT_NE(book, nullptr);
    EXPECT_EQ(book->title(), "Книга Д");
    EXPECT_EQ(book->author(), "Орлов");
    EXPECT_EQ(book->pages(), 299);
}

TEST_F(TreeTest, MissingKeyReturnsEmptyWeakPointer) {
    auto found = books.find(Book(2001));
    std::weak_ptr<const Book> empty;
    EXPECT_TRUE(found.expired());
    EXPECT_FALSE(found.owner_before(empty));
    EXPECT_FALSE(empty.owner_before(found));
}

TEST_F(TreeTest, RemovedKeyReturnsEmptyWeakPointer) {
    auto old = books.find(Book(1980));
    ASSERT_TRUE(books.remove(Book(1980)));
    auto found = books.find(Book(1980));
    std::weak_ptr<const Book> empty;
    EXPECT_TRUE(old.expired());
    EXPECT_FALSE(found.owner_before(empty));
    EXPECT_FALSE(empty.owner_before(found));
}

TEST(SearchTreeTest, HeightCountsLevels) {
    SearchTree books;
    EXPECT_EQ(books.height(), 0u);
    books.insert(Book("Книга А", "Иванов", 2000, 350));
    EXPECT_EQ(books.height(), 1u);
    books.insert(Book("Книга Б", "Петров", 2010, 450));
    books.insert(Book("Книга В", "Сидоров", 2005, 200));
    EXPECT_EQ(books.height(), 3u);
}

TEST_F(TreeTest, TraversalOrders) {
    AllBooksCriterion all;
    expect_years(books.select(all), {1980, 1990, 2000, 2005, 2007, 2010, 2020});
    expect_years(books.select(all, TraversalOrder::Descending), {2020, 2010, 2007, 2005, 2000, 1990, 1980});
}

TEST_F(TreeTest, RemovesLeaf) {
    EXPECT_TRUE(books.remove(Book(1980)));
    EXPECT_EQ(books.size(), 6u);
    expect_years(books.select(AllBooksCriterion()), {1990, 2000, 2005, 2007, 2010, 2020});
}

TEST_F(TreeTest, RemovesNodeWithOneChild) {
    EXPECT_TRUE(books.remove(Book(2005)));
    EXPECT_EQ(books.size(), 6u);
    expect_years(books.select(AllBooksCriterion()), {1980, 1990, 2000, 2007, 2010, 2020});
    EXPECT_FALSE(books.find(Book(2007)).expired());
}

TEST_F(TreeTest, RemovesRootWithTwoChildrenAndPreservesSuccessor) {
    auto removed = books.find(Book(2000));
    auto successor = books.find(Book(2005));
    ASSERT_TRUE(books.remove(Book(2000)));
    EXPECT_EQ(books.size(), 6u);
    EXPECT_TRUE(removed.expired());
    ASSERT_FALSE(successor.expired());
    EXPECT_EQ(successor.lock(), books.find(Book(2005)).lock());
    expect_years(books.select(AllBooksCriterion()), {1980, 1990, 2005, 2007, 2010, 2020});

    ASSERT_TRUE(books.remove(Book(2010)));
    EXPECT_EQ(books.size(), 5u);
    expect_years(books.select(AllBooksCriterion()), {1980, 1990, 2005, 2007, 2020});
}

TEST(SearchTreeTest, RemovesRootWithOneChildAndThenLastNode) {
    SearchTree books;
    books.insert(Book("Книга А", "Иванов", 2000, 350));
    books.insert(Book("Книга Б", "Петров", 1990, 300));
    ASSERT_TRUE(books.remove(Book(2000)));
    EXPECT_EQ(books.size(), 1u);
    EXPECT_EQ(books.height(), 1u);
    expect_years(books.select(AllBooksCriterion()), {1990});

    ASSERT_TRUE(books.remove(Book(1990)));
    EXPECT_EQ(books.size(), 0u);
    EXPECT_EQ(books.height(), 0u);
    EXPECT_TRUE(books.select(AllBooksCriterion()).empty());
}

TEST_F(TreeTest, RemovingMissingKeyLeavesTreeIntact) {
    EXPECT_FALSE(books.remove(Book(2001)));
    EXPECT_EQ(books.size(), 7u);
    expect_years(books.select(AllBooksCriterion()), {1980, 1990, 2000, 2005, 2007, 2010, 2020});
}

TEST_F(TreeTest, VariantCriterionChecksYearAndPageBoundaries) {
    expect_years(books.select(BookCriterion(1990, 2010, 300)), {1990, 2000, 2007});
    EXPECT_THROW(BookCriterion(2010, 1990, 300), std::invalid_argument);
    EXPECT_THROW(BookCriterion(1990, 2010, -1), std::invalid_argument);
}

TEST_F(TreeTest, NoMatchesGiveEmptySelection) {
    Selection result = books.select(BookCriterion(1990, 2010, 600));
    EXPECT_TRUE(result.empty());
    EXPECT_EQ(result.size(), 0u);
    EXPECT_EQ(result.capacity(), 0u);
    EXPECT_THROW(result[0], std::out_of_range);
    EXPECT_TRUE(books.select(BookCriterion(2000, 2000, 0)).empty());
}

TEST_F(TreeTest, SelectSupportsDifferentCriteriaAndPreservesTree) {
    const SearchTree& tree = books;
    AllBooksCriterion all;
    std::size_t size = tree.size();
    std::size_t height = tree.height();
    Selection before = tree.select(all);

    expect_years(tree.select(BookCriterion(1990, 2010, 300)), {1990, 2000, 2007});

    Selection after = tree.select(all);
    ASSERT_EQ(after.size(), before.size());
    for (std::size_t i = 0; i < before.size(); i++)
    {
        EXPECT_EQ(before[i].lock(), after[i].lock());
    }
    EXPECT_EQ(tree.size(), size);
    EXPECT_EQ(tree.height(), height);
}

TEST_F(TreeTest, SelectionDoublesCapacityOnAppend) {
    Selection selected;
    EXPECT_EQ(selected.capacity(), 0u);
    selected.add(books.find(Book(1990)));
    EXPECT_EQ(selected.capacity(), 1u);
    selected.add(selected[0]);
    EXPECT_EQ(selected.capacity(), 2u);
    selected.add(books.find(Book(2007)));
    EXPECT_EQ(selected.capacity(), 4u);
    expect_years(selected, {1990, 1990, 2007});
    EXPECT_THROW(selected[selected.size()], std::out_of_range);
}

TEST_F(TreeTest, SelectionCopiesOwnSeparateArrays) {
    Selection original = books.select(BookCriterion(1990, 2010, 300));
    Selection copy(original);
    Selection assigned = books.select(AllBooksCriterion());
    assigned = original;
    ASSERT_EQ(copy.size(), 3u);
    ASSERT_EQ(assigned.size(), 3u);
    EXPECT_NE(&copy[1], &original[1]);
    EXPECT_NE(&assigned[1], &original[1]);
    EXPECT_EQ(copy[1].lock(), original[1].lock());
    copy.add(books.find(Book(1980)));

    ASSERT_TRUE(books.remove(Book(2000)));
    EXPECT_EQ(original.size(), 3u);
    EXPECT_EQ(copy.size(), 4u);
    EXPECT_EQ(assigned.size(), 3u);
    EXPECT_TRUE(original[1].expired());
    EXPECT_TRUE(copy[1].expired());
    EXPECT_TRUE(assigned[1].expired());
    EXPECT_FALSE(original[2].expired());
}

TEST_F(TreeTest, SelectionMovesTransferArrayAndEmptySource) {
    Selection original = books.select(BookCriterion(1990, 2010, 300));
    const auto* first = &original[0];
    Selection moved(std::move(original));
    EXPECT_TRUE(original.empty());
    EXPECT_EQ(original.capacity(), 0u);
    expect_years(moved, {1990, 2000, 2007});

    original.add(books.find(Book(1980)));
    original = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0u);
    expect_years(original, {1990, 2000, 2007});
    EXPECT_EQ(&original[0], first);
}

TEST_F(TreeTest, RemovedBookExpiresWithoutChangingSelectionSize) {
    Selection result = books.select(BookCriterion(1990, 2010, 300));
    ASSERT_TRUE(books.remove(Book(1990)));
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0].lock(), nullptr);
    EXPECT_FALSE(result[1].expired());
    EXPECT_FALSE(result[2].expired());
}

TEST_F(TreeTest, MovingTreeTransfersExistingBooks) {
    auto original = books.find(Book(2000));
    SearchTree moved(std::move(books));
    EXPECT_EQ(books.size(), 0u);
    EXPECT_EQ(books.height(), 0u);
    EXPECT_EQ(moved.size(), 7u);
    ASSERT_FALSE(original.expired());
    EXPECT_EQ(moved.find(Book(2000)).lock(), original.lock());

    ASSERT_TRUE(books.insert(Book("Другая книга", "Иванов", 2021, 100)));
    auto replaced = books.find(Book(2021));
    books = std::move(moved);
    EXPECT_EQ(moved.size(), 0u);
    EXPECT_EQ(moved.height(), 0u);
    EXPECT_EQ(books.size(), 7u);
    EXPECT_TRUE(replaced.expired());
    EXPECT_EQ(books.find(Book(2000)).lock(), original.lock());
}

TEST(SearchTreeTest, LiveCountDecreasesAfterRemovalAndDestruction) {
    Selection selected;
    EXPECT_EQ(Book::liveCount(), 0u);
    {
        SearchTree books;
        books.insert(Book("Книга А", "Иванов", 2000, 350));
        books.insert(Book("Книга Б", "Петров", 1990, 300));
        selected = books.select(AllBooksCriterion());
        EXPECT_EQ(Book::liveCount(), 2u);
        ASSERT_TRUE(books.remove(Book(2000)));
        EXPECT_EQ(Book::liveCount(), 1u);
        EXPECT_TRUE(selected[1].expired());
    }
    EXPECT_EQ(Book::liveCount(), 0u);
    ASSERT_EQ(selected.size(), 2u);
    EXPECT_TRUE(selected[0].expired());
    EXPECT_TRUE(selected[1].expired());
}
