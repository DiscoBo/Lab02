#include "pch.h"
#include "../Lab02/Lab02.h"
#include <gtest/gtest.h>
#include <string>
#include <utility>
#include <vector>

// Set to 1 after implementing iterator(), reverseIterator() and their
// const overloads in Array.h. The older Array implementation only has Iterator.
#ifndef ARRAY_TEST_FACTORY_ITERATORS
#define ARRAY_TEST_FACTORY_ITERATORS 0
#endif

namespace {

    using Strings = std::vector<std::string>;

    // Checks size first, then all elements, in order.
    template <typename T>
    void CheckElements(const Array<T>& arr, const std::vector<T>& expected) {
        ASSERT_EQ(arr.Size(), static_cast<int>(expected.size()));
        for (int i = 0; i < arr.Size(); ++i) {
            SCOPED_TRACE(i);
            EXPECT_EQ(arr[i], expected[i]);
        }
    }

    struct Tracked {
        inline static int alive = 0;
        std::string text;

        Tracked() { ++alive; }
        explicit Tracked(std::string value) : text(std::move(value)) { ++alive; }
        Tracked(const Tracked& other) : text(other.text) { ++alive; }
        Tracked(Tracked&& other) noexcept : text(std::move(other.text)) { ++alive; }
        Tracked& operator=(const Tracked&) = default;
        Tracked& operator=(Tracked&&) noexcept = default;
        ~Tracked() { --alive; }
    };

    struct CopyOnly {
        std::string text;
        explicit CopyOnly(std::string value) : text(std::move(value)) {}
        CopyOnly(const CopyOnly&) = default;
        CopyOnly& operator=(const CopyOnly&) = default;
        CopyOnly(CopyOnly&&) = delete;
        CopyOnly& operator=(CopyOnly&&) = delete;
    };

    // 1. Initial size is zero, regardless of reserved capacity.
    TEST(ArrayTest, EmptyConstructors) {
        Array<int> a;
        Array<int> b(32);
        EXPECT_EQ(a.Size(), 0);
        EXPECT_EQ(b.Size(), 0);
    }

    // 2. Returns the insertion index and preserves data across growth.
    TEST(ArrayTest, AppendAndGrow) {
        Array<int> a(2);

        for (int i = 0; i < 100; ++i) {
            EXPECT_EQ(a.Insert(i), i);
        }

        ASSERT_EQ(a.Size(), 100);
        for (int i = 0; i < 100; ++i) {
            EXPECT_EQ(a[i], i);
        }
    }

    // 3. Growth from capacity 0.
    TEST(ArrayTest, ZeroCapacity) {
        Array<int> a(0);
        EXPECT_EQ(a.Size(), 0);
        EXPECT_EQ(a.Insert(10), 0);
        EXPECT_EQ(a.Insert(20), 1);
        CheckElements(a, std::vector<int>{10, 20});
    }

    // 4. Insertion at the start, middle and end.
    TEST(ArrayTest, InsertAtIndex) {
        Array<int> a(2);
        a.Insert(10);
        a.Insert(30);

        EXPECT_EQ(a.Insert(1, 20), 1);
        EXPECT_EQ(a.Insert(0, 5), 0);
        EXPECT_EQ(a.Insert(a.Size(), 40), 4);

        CheckElements(a, std::vector<int>{5, 10, 20, 30, 40});
    }

    // 5. Removal at the start, middle, end and until empty.
    TEST(ArrayTest, RemoveElements) {
        Array<int> a;
        for (int x : {10, 20, 30, 40})
            a.Insert(x);

        a.Remove(1);
        CheckElements(a, std::vector<int>{10, 30, 40});

        a.Remove(0);
        CheckElements(a, std::vector<int>{30, 40});

        a.Remove(a.Size() - 1);
        CheckElements(a, std::vector<int>{30});

        a.Remove(0);
        EXPECT_EQ(a.Size(), 0);

        a.Insert(100);
        CheckElements(a, std::vector<int>{100});
    }

    // 6. Remove must not shrink or reallocate the buffer.
    TEST(ArrayTest, RemoveKeepsBuffer) {
        Array<int> a(8);
        for (int x : {10, 20, 30, 40})
            a.Insert(x);

        const int* oldBuffer = &a[0];
        a.Remove(1);

        ASSERT_EQ(a.Size(), 3);
        EXPECT_EQ(&a[0], oldBuffer);
        CheckElements(a, std::vector<int>{10, 30, 40});
    }

    // 7. Resize preserves existing elements and initializes new ones.
    TEST(ArrayTest, ResizeIntegers) {
        Array<int> a(2);
        a.Insert(10);
        a.Insert(20);

        a.Resize(100);
        ASSERT_EQ(a.Size(), 100);
        EXPECT_EQ(a[0], 10);
        EXPECT_EQ(a[1], 20);
        for (int i = 2; i < a.Size(); ++i)
            EXPECT_EQ(a[i], 0);

        a.Resize(1);
        CheckElements(a, std::vector<int>{10});

        a.Resize(0);
        EXPECT_EQ(a.Size(), 0);
    }

    // 8. Both overloads of operator[].
    TEST(ArrayTest, IndexReadWriteAndConst) {
        Array<int> a;
        a.Insert(10);
        a[0] = 50;
        EXPECT_EQ(a[0], 50);

        const Array<int>& ca = a;
        EXPECT_EQ(ca[0], 50);
    }

    // 9. Important: multiple actual reallocations of long strings.
    TEST(ArrayTest, LongStringsAcrossGrowth) {
        Array<std::string> a(1);
        Strings expected;

        for (int i = 0; i < 100; ++i) {
            std::string value = std::to_string(i) +
                std::string(200, static_cast<char>('a' + i % 26));
            expected.push_back(value);
            EXPECT_EQ(a.Insert(value), i);
            CheckElements(a, expected);
        }
    }

    // 10. String insertion, removal, modification and Resize.
    TEST(ArrayTest, StringOperations) {
        Array<std::string> a(1);
        a.Insert("Hello");
        a.Insert("World");
        a.Insert(1, "C++");
        CheckElements(a, Strings{ "Hello", "C++", "World" });

        a.Remove(1);
        CheckElements(a, Strings{ "Hello", "World" });

        a[0] = "Changed";
        a.Resize(10);
        ASSERT_EQ(a.Size(), 10);
        EXPECT_EQ(a[0], "Changed");
        EXPECT_EQ(a[1], "World");
        for (int i = 2; i < a.Size(); ++i)
            EXPECT_TRUE(a[i].empty());
    }

    // 11. Aliasing during append and growth: a value from the same buffer.
    TEST(ArrayTest, InsertOwnElementAtEnd) {
        Array<std::string> a(1);
        const std::string value(200, 'A');
        a.Insert(value);
        a.Insert(a[0]);
        CheckElements(a, Strings{ value, value });
    }

    // 12. Aliasing during insertion at the start and growth.
    TEST(ArrayTest, InsertOwnElementAtBeginning) {
        Array<std::string> a(2);
        const std::string x(200, 'X');
        const std::string y(200, 'Y');
        a.Insert(x);
        a.Insert(y);

        EXPECT_EQ(a.Insert(0, a[1]), 0);
        CheckElements(a, Strings{ y, x, y });
    }

    // 13. Deep copy, independent objects and buffers.
    TEST(ArrayTest, CopyConstructor) {
        Array<std::string> a;
        a.Insert(std::string(1000, 'A'));
        a.Insert("Second");

        Array<std::string> b(a);
        CheckElements(b, Strings{ std::string(1000, 'A'), "Second" });
        ASSERT_EQ(b.Size(), a.Size());
        EXPECT_NE(&b[0], &a[0]);
        EXPECT_NE(b[0].data(), a[0].data());

        b[0] = "Changed";
        EXPECT_EQ(a[0], std::string(1000, 'A'));
        EXPECT_EQ(b[0], "Changed");
    }

    // 14. Copy assignment frees/replaces old content and makes a deep copy.
    TEST(ArrayTest, CopyAssignment) {
        Array<std::string> a;
        a.Insert("First");
        a.Insert("Second");

        Array<std::string> b;
        b.Insert("Old");
        b = a;

        CheckElements(b, Strings{ "First", "Second" });
        EXPECT_NE(&b[0], &a[0]);
        b[0] = "Changed";
        EXPECT_EQ(a[0], "First");
    }

    // 15. Self-copy must preserve data.
    TEST(ArrayTest, SelfCopyAssignment) {
        Array<std::string> a;
        a.Insert(std::string(300, 'A'));
        a.Insert("Second");

        const auto& self = a;
        a = self;
        CheckElements(a, Strings{ std::string(300, 'A'), "Second" });
    }

    // 16. Move construction transfers the buffer and complex internal resources.
    TEST(ArrayTest, MoveConstructorComplexObject) {
        Array<Strings> a;
        const Strings value{ std::string(1000, 'A'), std::string(1000, 'B') };
        a.Insert(value);

        const auto* oldBuffer = &a[0];
        const auto* oldVectorData = a[0].data();
        const auto* oldStringData = a[0][0].data();

        Array<Strings> b(std::move(a));

        EXPECT_EQ(a.Size(), 0);
        ASSERT_EQ(b.Size(), 1);
        EXPECT_EQ(&b[0], oldBuffer);
        EXPECT_EQ(b[0].data(), oldVectorData);
        EXPECT_EQ(b[0][0].data(), oldStringData);
        EXPECT_EQ(b[0], value);
    }

    // 17. Move assignment replaces old data and transfers ownership.
    TEST(ArrayTest, MoveAssignmentComplexObject) {
        Array<Strings> a;
        const Strings value{ std::string(1000, 'X') };
        a.Insert(value);

        Array<Strings> b;
        b.Insert(Strings{ "Old" });

        const auto* oldBuffer = &a[0];
        const auto* oldData = a[0].data();

        b = std::move(a);

        EXPECT_EQ(a.Size(), 0);
        ASSERT_EQ(b.Size(), 1);
        EXPECT_EQ(&b[0], oldBuffer);
        EXPECT_EQ(b[0].data(), oldData);
        EXPECT_EQ(b[0], value);
    }

    // 18. The internal vector resource is transferred, not deep-copied,
    // when an Array with capacity 1 grows.
    TEST(ArrayTest, MoveElementsDuringGrowth) {
        Array<Strings> a(1);
        const Strings first{ std::string(200, 'A'), "First" };
        const Strings second{ std::string(200, 'B'), "Second" };
        a.Insert(first);

        const auto* oldData = a[0].data();

        a.Insert(second);
        ASSERT_EQ(a.Size(), 2);
        EXPECT_EQ(a[0], first);
        EXPECT_EQ(a[1], second);
        EXPECT_EQ(a[0].data(), oldData);
    }

    // 19. A moved-from Array should remain reusable. May expose a bug in
    // the older move constructor, which sets scale_leverage_ to zero.
    TEST(ArrayTest, ReuseMovedFromArray) {
        Array<int> a(2);
        a.Insert(7);
        Array<int> b(std::move(a));

        ASSERT_EQ(a.Size(), 0);
        ASSERT_NO_THROW(a.Insert(10));
        ASSERT_NO_THROW(a.Insert(20));

        CheckElements(a, std::vector<int>{10, 20});
        CheckElements(b, std::vector<int>{7});
    }

    // 20. Copy fallback for a type without move operations.
    TEST(ArrayTest, CopyOnlyType) {
        Array<CopyOnly> a(1);
        a.Insert(CopyOnly("First"));
        a.Insert(CopyOnly("Third"));
        a.Insert(1, CopyOnly("Second"));

        ASSERT_EQ(a.Size(), 3);
        EXPECT_EQ(a[0].text, "First");
        EXPECT_EQ(a[1].text, "Second");
        EXPECT_EQ(a[2].text, "Third");

        a.Remove(1);
        ASSERT_EQ(a.Size(), 2);
        EXPECT_EQ(a[1].text, "Third");
    }

    // 21. Destructors run on Remove, Resize and destruction of Array.
    // This counts live objects, not raw malloc allocations.
    TEST(ArrayTest, ObjectLifetime) {
        ASSERT_EQ(Tracked::alive, 0);
        {
            Array<Tracked> a(1);
            a.Insert(Tracked("First"));
            EXPECT_EQ(Tracked::alive, 1);

            a.Insert(Tracked("Second"));
            a.Insert(0, Tracked("Third"));
            EXPECT_EQ(Tracked::alive, 3);

            a.Remove(1);
            EXPECT_EQ(Tracked::alive, 2);

            a.Resize(5);
            EXPECT_EQ(Tracked::alive, 5);

            a.Resize(1);
            EXPECT_EQ(Tracked::alive, 1);
        }
        EXPECT_EQ(Tracked::alive, 0);
    }

    // 22. Forward traversal, including the final element.
    // Direct Iterator construction matches Lab02_tests_fixed.cpp.
    TEST(ArrayTest, ForwardIterator) {
        Array<int> a;
        for (int x : {10, 20, 30})
            a.Insert(x);

        Array<int>::Iterator it(&a, 0, false);
        std::vector<int> actual;
        for (; it.hasNext(); it.next()) {
            ASSERT_LT(actual.size(), 3u);
            actual.push_back(it.get());
        }

        EXPECT_EQ(actual, (std::vector<int>{10, 20, 30}));
        EXPECT_FALSE(it.hasNext());
    }

    // 23. Reverse traversal, including the first element.
    TEST(ArrayTest, ReverseIterator) {
        Array<int> a;
        for (int x : {10, 20, 30})
            a.Insert(x);

        Array<int>::Iterator it(&a, a.Size() - 1, true);
        std::vector<int> actual;
        for (; it.hasNext(); it.next()) {
            ASSERT_LT(actual.size(), 3u);
            actual.push_back(it.get());
        }

        EXPECT_EQ(actual, (std::vector<int>{30, 20, 10}));
        EXPECT_FALSE(it.hasNext());
    }

    // 24. Mutable iterator can change the stored value.
    TEST(ArrayTest, IteratorSet) {
        Array<std::string> a;
        a.Insert("Hello");

        Array<std::string>::Iterator it(&a, 0);
        ASSERT_TRUE(it.hasNext());
        it.set("Changed");

        EXPECT_EQ(it.get(), "Changed");
        EXPECT_EQ(a[0], "Changed");
    }

    // 25. An empty array has no valid iterator position.
    TEST(ArrayTest, EmptyIterators) {
        Array<int> a;
        Array<int>::Iterator it(&a, 0, false);
        Array<int>::Iterator rit(&a, -1, true);
        EXPECT_FALSE(it.hasNext());
        EXPECT_FALSE(rit.hasNext());
    }

    // Optional tests for the full iterator interface from the lab PDF.
    // Enable ARRAY_TEST_FACTORY_ITERATORS when these methods exist.
#if ARRAY_TEST_FACTORY_ITERATORS
    TEST(ArrayTest, IteratorFactories) {
        Array<int> a;
        a.Insert(10);
        a.Insert(20);
        auto it = a.iterator();
        ASSERT_TRUE(it.hasNext());
        EXPECT_EQ(it.get(), 10);
        it.next();
        ASSERT_TRUE(it.hasNext());
        EXPECT_EQ(it.get(), 20);
        it.next();
        EXPECT_FALSE(it.hasNext());

        auto rit = a.reverseIterator();
        ASSERT_TRUE(rit.hasNext());
        EXPECT_EQ(rit.get(), 20);
        rit.next();
        ASSERT_TRUE(rit.hasNext());
        EXPECT_EQ(rit.get(), 10);
        rit.next();
        EXPECT_FALSE(rit.hasNext());
    }

    TEST(ArrayTest, ConstIterators) {
        Array<std::string> a;
        a.Insert("First");
        a.Insert("Second");

        const Array<std::string>& ca = a;
        auto it = ca.iterator();
        ASSERT_TRUE(it.hasNext());
        EXPECT_EQ(it.get(), "First");
        it.next();
        ASSERT_TRUE(it.hasNext());
        EXPECT_EQ(it.get(), "Second");
        it.next();
        EXPECT_FALSE(it.hasNext());

        auto rit = ca.reverseIterator();
        ASSERT_TRUE(rit.hasNext());
        EXPECT_EQ(rit.get(), "Second");
        rit.next();
        ASSERT_TRUE(rit.hasNext());
        EXPECT_EQ(rit.get(), "First");
        rit.next();
        EXPECT_FALSE(rit.hasNext());
    }
#endif

} // namespace
// No main() here: use the existing Google Test runner in test.cpp.
