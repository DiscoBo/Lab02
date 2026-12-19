// Lab02.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <new>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <utility>
//для тестов
#include <cassert>
#include <string>
#include <vector>


template <typename T>
class Array final {
private:
    //указывает на первый элемент массива
    T* ptr_{ nullptr };
    int size_{ 0 };
    int capacity_{ 16 };
    float scale_leverage_{ 2.0f };

private:
    void SetCapacity(int new_capacity) {
        if (new_capacity == capacity_)
            return;

        if (new_capacity < 0)
            throw std::out_of_range("размер невозможен"); //// значения new capacity неправильные

        if (new_capacity < size_)
            throw std::logic_error("capacity не может быть меньше чем size");

        T* new_ptr = static_cast<T*>(std::malloc(sizeof(T) * new_capacity));

        if (new_capacity > 0 && new_ptr == nullptr)
            throw std::bad_alloc();

        //копирование (с использованием placement new)
        //инициализируем отдельно чтобы можно было использовать и в try и в catch
        int constructed = 0;

        try {
            for (; constructed < size_; ++constructed) {
                //new_ptr + constructed указание на ячейку памяти куда переносим
                //T(ptr_[constructed]) - вызов конструктора копирования типа T
                //T(std::move_if_noexcept(ptr_[constructed])) если перемещение noexcept или копирование недоступно - позволяет перемещение ->
                //-> иначе позволяет копирование
                new (new_ptr + constructed) T(std::move_if_noexcept(ptr_[constructed]));
            }
        }

        catch (...) {
            //вызываем деструктору у того что успели заполнить
            for (int i = 0; i < constructed; ++i)
                new_ptr[i].~T();
            //освобождаем выделенную память
            std::free(new_ptr);
            new_ptr = nullptr;
            //передаем ошибку дальше
            throw;
        }

        for (int i = 0; i < size_; ++i)
            ptr_[i].~T();

        std::free(ptr_);

        ptr_ = new_ptr;
        capacity_ = new_capacity;
    }

    void SetSize(int new_size) {
        if (new_size < 0)
            throw std::out_of_range("размер невозможен");
        // Если new_size меньше size уничтожаем лишние элементы
        if (new_size < size_) {
            for (int i = new_size; i < size_; ++i) {
                ptr_[i].~T();
            }
            size_ = new_size;
            return;
        }
        // Если new_size больше capacity_ - увеличиваем capacity, заполняем разницу между size и new_size объектами типа T
        float new_capacity = GetCapacity();
        while (new_size > new_capacity) {
            new_capacity = (new_capacity == 0) //условие
                ? 1 //значение new_capacity если истина
                : new_capacity * scale_leverage_; //значение new_capacity если ложь
        }
        SetCapacity(static_cast<int>(std::round(new_capacity)));
        // заполняем разницу между size и new_size
        int constructed = size_;
        try {
            for (; constructed < new_size; ++constructed) {
                new (ptr_ + constructed) T();
            }
        }
        catch (...) {
            //уничтожаем что успели понасоздавать
            for (int i = size_; i < constructed; ++i) {
                ptr_[i].~T();
            }
            throw;
        }
        size_ = new_size;
    }

    int GetSize() const {
        return size_;
    }
    int GetCapacity() const {
        return capacity_;
    }
    void SetScaleLeverage(float new_scale_leverage) {
        scale_leverage_ = std::clamp(new_scale_leverage, 1.6f, 2.0f);
    }

public:
    //КОНСТРУКТОРЫ И ТП
    Array(int capacity) {
        SetCapacity(capacity);
        ptr_ = static_cast<T*>(std::malloc(sizeof(T) * capacity_));
        if (ptr_ == nullptr) {
            //тут нужна RAII обертка?
            throw std::bad_alloc();
        }
    }
    Array() : Array(16) {}
    ~Array() {
        for (int i = 0; i < size_; ++i) {
            ptr_[i].~T();
        }
        free(ptr_);
        ptr_ = nullptr;
    }
    //copy конструктор
    Array(const Array& other_arr) : Array(other_arr.capacity_) {
        scale_leverage_ = other_arr.scale_leverage_;

        for (; size_ < other_arr.size_; ++size_) {
            new (ptr_ + size_) T(other_arr.ptr_[size_]);
        }

        //деструктор вызывается автоматически в случае чего
    }
    //move конструктор
    Array(Array&& other_arr) noexcept //для работы штук типа std::move_if_noexcept()
        : ptr_(other_arr.ptr_),
        size_(other_arr.size_),
        capacity_(other_arr.capacity_),
        scale_leverage_(other_arr.scale_leverage_) {

        other_arr.ptr_ = nullptr;
        other_arr.size_ = 0;
        other_arr.capacity_ = 0;
        other_arr.scale_leverage_ = 2.0f;
    }

public:
    int Insert(const T& value) {
        //увеличивает размер на 1
        //переданное значение вставляется в конец массива
        // 
        // Создаём временную копию элемента
        T temp(value);

        // Если свободной памяти нет — увеличиваем ёмкость
        if (size_ == capacity_) {
            int new_capacity = (capacity_ == 0)
                ? 1
                : static_cast<int>(
                    std::round(capacity_ * scale_leverage_)
                    );

            SetCapacity(new_capacity); //выделяем память
        }

        // Создаём объект в конце массива
        new (ptr_ + size_) T(std::move_if_noexcept(temp));

        ++size_;

        // Возвращаем индекс вставленного элемента
        return size_ - 1;
    }
    int Insert(int index, const T& value) {
        //сдвиг эелементов вправо при необходимости
        //увеличивает размер на 1
        //переданное значение вставляется в указанную поизицю
        //для сдвигания элементов необходимо использовать move семантику если тип T ее поддерживает. в противном случае копирование с вызовом деструктора
        assert(index >= 0 && index <= size_);

        // Если вставляем в конец массива
        if (index == size_)
            return Insert(value);

        // Создаём временную копию элемента
        T temp(value);

        // При необходимости увеличиваем ёмкость
        if (size_ == capacity_) {
            int new_capacity = (capacity_ == 0)
                ? 1
                : static_cast<int>(
                    std::round(capacity_ * scale_leverage_)
                    );

            SetCapacity(new_capacity);
        }

        // Создаём копию или перемещаем последний элемент
        // в свободную ячейку
        new (ptr_ + size_) T(
            std::move_if_noexcept(ptr_[size_ - 1])
        );

        try {
            // Сдвигаем остальные элементы вправо
            for (int i = size_ - 1; i > index; --i) {
                ptr_[i] = std::move_if_noexcept(ptr_[i - 1]); ////asd
            }

            // Записываем вставляемое значение
            ptr_[index] = std::move_if_noexcept(temp); ////asd на placement-new
        }
        catch (...) {
            ptr_[size_].~T();
            throw;
        }

        ++size_;

        return index;
    }
    void Resize(int new_size) {
        SetSize(new_size);
    }
    void Remove(int index) {
        //удаляет элемент из указанной позиции, сдвигая остальные позиции влево, но память при этом не освобождается
        assert(index >= 0 && index < size_);

        // Сдвигаем элементы влево
        for (int i = index; i < size_ - 1; ++i) {
            ptr_[i] = std::move_if_noexcept(ptr_[i + 1]);
        }

        // Уничтожаем последний объект
        ptr_[size_ - 1].~T();

        // Уменьшаем размер массива
        --size_;
    }

    int Size() const {
        //возвращает текущий размер (количество реально существующих элементов в массиве
        return GetSize();
    }

public:
    //ОПЕРАТОРЫ
    // Неконстантный доступ к элементу
    T& operator[](int index) {
        if (index < 0 || index >= size_)
            throw std::out_of_range("Индекс за пределами массива");

        return ptr_[index];
    }

    // Константный доступ к элементу
    const T& operator[](int index) const {
        if (index < 0 || index >= size_)
            throw std::out_of_range("Индекс за пределами массива");

        return ptr_[index];
    }

    // Обмен содержимым двух массивов
    void swap(Array& other_arr) noexcept {
        std::swap(ptr_, other_arr.ptr_);
        std::swap(size_, other_arr.size_);
        std::swap(capacity_, other_arr.capacity_);
        std::swap(scale_leverage_, other_arr.scale_leverage_);
    }

    // Копирующее присваивание
    Array& operator=(const Array& other_arr) {
        if (this != &other_arr) {
            Array temp(other_arr);
            swap(temp);
        }

        return *this;
    }

    // Перемещающее присваивание
    Array& operator=(Array&& other_arr) noexcept {
        if (this != &other_arr) {
            for (int i = 0; i < size_; ++i)
                ptr_[i].~T();

            std::free(ptr_);

            ptr_ = other_arr.ptr_;
            size_ = other_arr.size_;
            capacity_ = other_arr.capacity_;
            scale_leverage_ = other_arr.scale_leverage_;

            other_arr.ptr_ = nullptr;
            other_arr.size_ = 0;
            other_arr.capacity_ = 0;
        }

        return *this;
    }
    //тело Array
public:
    class Iterator {
    private:
        Array* array_;
        int index_;
        bool reverse_;

    public:
        Iterator(Array* array, int index, bool reverse = false)
            : array_(array),
            index_(index),
            reverse_(reverse)
        {
        }

        const T& get() const {
            assert(hasNext());
            return array_->ptr_[index_];
        }

        void set(const T& value) {
            assert(hasNext());
            array_->ptr_[index_] = value;
        }

        void next() {
            assert(hasNext());

            if (reverse_) {
                --index_;
            }
            else {
                ++index_;
            }
        }

        bool hasNext() const {
            return index_ >= 0 && index_ < array_->size_;
        }
    };
};

//int main() {
//
//}
//#define CHECK(condition)                                      \
//    do {                                                      \
//        if (condition) {                                      \
//            ++passed;                                         \
//        } else {                                              \
//            ++failed;                                         \
//            std::cout << "[FAIL] " << #condition              \
//                      << " Line: " << __LINE__ << '\n';       \
//        }                                                     \
//    } while (false)
//
//int main() {
//    int passed = 0;
//    int failed = 0;
//
//    // 1. Конструктор и пустой массив
//    {
//        Array<int> a;
//        CHECK(a.Size() == 0);
//    }
//
//    // 2. Вставка и расширение памяти
//    {
//        Array<int> a(2);
//
//        for (int i = 0; i < 100; ++i) {
//            int index = a.Insert(i);
//            CHECK(index == i);
//        }
//
//        CHECK(a.Size() == 100);
//
//        for (int i = 0; i < 100; ++i)
//            CHECK(a[i] == i);
//    }
//
//    // 3. Вставка по индексу
//    {
//        Array<int> a;
//
//        a.Insert(10);
//        a.Insert(30);
//        a.Insert(1, 20);
//        a.Insert(0, 5);
//        a.Insert(a.Size(), 40);
//
//        CHECK(a.Size() == 5);
//        CHECK(a[0] == 5);
//        CHECK(a[1] == 10);
//        CHECK(a[2] == 20);
//        CHECK(a[3] == 30);
//        CHECK(a[4] == 40);
//    }
//
//    // 4. Удаление элементов
//    {
//        Array<int> a;
//
//        a.Insert(10);
//        a.Insert(20);
//        a.Insert(30);
//        a.Insert(40);
//
//        a.Remove(1);
//
//        CHECK(a.Size() == 3);
//        CHECK(a[0] == 10);
//        CHECK(a[1] == 30);
//        CHECK(a[2] == 40);
//
//        a.Remove(0);
//        CHECK(a[0] == 30);
//
//        a.Remove(a.Size() - 1);
//        CHECK(a.Size() == 1);
//
//        a.Remove(0);
//        CHECK(a.Size() == 0);
//
//        a.Insert(100);
//        CHECK(a[0] == 100);
//    }
//
//    // 5. Resize
//    {
//        Array<int> a;
//
//        a.Insert(10);
//        a.Insert(20);
//
//        a.Resize(100);
//
//        CHECK(a.Size() == 100);
//        CHECK(a[0] == 10);
//        CHECK(a[1] == 20);
//        CHECK(a[99] == 0);
//
//        a.Resize(1);
//        CHECK(a.Size() == 1);
//        CHECK(a[0] == 10);
//
//        a.Resize(0);
//        CHECK(a.Size() == 0);
//    }
//
//    // 6. Оператор []
//    {
//        Array<int> a;
//        a.Insert(10);
//
//        a[0] = 50;
//        CHECK(a[0] == 50);
//
//        const Array<int>& ca = a;
//        CHECK(ca[0] == 50);
//    }
//
//    // 7. Работа со string
//    {
//        Array<std::string> a(1);
//
//        a.Insert("Hello");
//        a.Insert("World");
//        a.Insert(1, "C++");
//
//        CHECK(a.Size() == 3);
//        CHECK(a[0] == "Hello");
//        CHECK(a[1] == "C++");
//        CHECK(a[2] == "World");
//
//        a.Remove(1);
//
//        CHECK(a.Size() == 2);
//        CHECK(a[1] == "World");
//
//        a[0] = "Changed";
//        CHECK(a[0] == "Changed");
//
//        a.Resize(10);
//        CHECK(a[9].empty());
//    }
//
//    // 8. Конструктор копирования
//    {
//        Array<std::string> a;
//        a.Insert(std::string(1000, 'A'));
//
//        Array<std::string> b(a);
//
//        CHECK(b.Size() == a.Size());
//        CHECK(b[0] == a[0]);
//        CHECK(&b[0] != &a[0]);
//        CHECK(b[0].data() != a[0].data());
//
//        b[0] = "Changed";
//
//        CHECK(a[0] == std::string(1000, 'A'));
//        CHECK(b[0] == "Changed");
//    }
//
//    // 9. Копирующее присваивание
//    {
//        Array<std::string> a;
//        a.Insert("First");
//        a.Insert("Second");
//
//        Array<std::string> b;
//        b.Insert("Old");
//
//        b = a;
//
//        CHECK(b.Size() == 2);
//        CHECK(b[0] == "First");
//        CHECK(b[1] == "Second");
//
//        b[0] = "Changed";
//        CHECK(a[0] == "First");
//
//        a = a;
//
//        CHECK(a.Size() == 2);
//        CHECK(a[0] == "First");
//    }
//
//    // 10. Конструктор перемещения сложного объекта
//    {
//        Array<std::vector<std::string>> a;
//
//        a.Insert(std::vector<std::string>{
//            std::string(1000, 'A'),
//                std::string(1000, 'B')
//        });
//
//        auto old_buffer = &a[0];
//        auto old_vector_data = a[0].data();
//        auto old_string_data = a[0][0].data();
//
//        Array<std::vector<std::string>> b(std::move(a));
//
//        CHECK(a.Size() == 0);
//        CHECK(b.Size() == 1);
//
//        CHECK(&b[0] == old_buffer);
//        CHECK(b[0].data() == old_vector_data);
//        CHECK(b[0][0].data() == old_string_data);
//
//        CHECK(b[0][0] == std::string(1000, 'A'));
//        CHECK(b[0][1] == std::string(1000, 'B'));
//    }
//
//    // 11. Перемещающее присваивание сложного объекта
//    {
//        Array<std::vector<std::string>> a;
//        a.Insert(std::vector<std::string>{
//            std::string(1000, 'X')
//        });
//
//        Array<std::vector<std::string>> b;
//        b.Insert(std::vector<std::string>{"Old"});
//
//        auto old_buffer = &a[0];
//        auto old_data = a[0].data();
//
//        b = std::move(a);
//
//        CHECK(a.Size() == 0);
//        CHECK(b.Size() == 1);
//
//        CHECK(&b[0] == old_buffer);
//        CHECK(b[0].data() == old_data);
//        CHECK(b[0][0] == std::string(1000, 'X'));
//    }
//
//    // 12. Перемещение элементов при расширении массива
//    {
//        Array<std::vector<std::string>> a(1);
//
//        a.Insert(std::vector<std::string>{"First"});
//
//        auto old_data = a[0].data();
//
//        a.Insert(std::vector<std::string>{"Second"});
//
//        CHECK(a.Size() == 2);
//        CHECK(a[0][0] == "First");
//        CHECK(a[1][0] == "Second");
//
//        // Внутренний ресурс должен быть перемещён
//        CHECK(a[0].data() == old_data);
//    }
//
//    // 13. Вставка собственного элемента массива
//    {
//        Array<std::string> a(1);
//
//        a.Insert("Hello");
//        a.Insert(a[0]);
//
//        CHECK(a.Size() == 2);
//        CHECK(a[0] == "Hello");
//        CHECK(a[1] == "Hello");
//    }
//
//    // 14. Прямой итератор
//    {
//        Array<int> a;
//
//        a.Insert(10);
//        a.Insert(20);
//        a.Insert(30);
//
//        Array<int>::Iterator it(&a, 0, false);
//
//        int expected = 10;
//        int count = 0;
//
//        for (; it.hasNext(); it.next()) {
//            CHECK(it.get() == expected);
//            expected += 10;
//            ++count;
//        }
//
//        CHECK(count == 3);
//        CHECK(!it.hasNext());
//    }
//
//    // 15. Обратный итератор
//    {
//        Array<int> a;
//
//        a.Insert(10);
//        a.Insert(20);
//        a.Insert(30);
//
//        Array<int>::Iterator it(
//            &a, a.Size() - 1, true
//        );
//
//        int expected = 30;
//        int count = 0;
//
//        for (; it.hasNext(); it.next()) {
//            CHECK(it.get() == expected);
//            expected -= 10;
//            ++count;
//        }
//
//        CHECK(count == 3);
//        CHECK(!it.hasNext());
//    }
//
//    // 16. Iterator::set()
//    {
//        Array<std::string> a;
//        a.Insert("Hello");
//
//        Array<std::string>::Iterator it(&a, 0);
//
//        it.set("Changed");
//
//        CHECK(it.get() == "Changed");
//        CHECK(a[0] == "Changed");
//    }
//
//    // 17. Итераторы пустого массива
//    {
//        Array<int> a;
//
//        Array<int>::Iterator it(&a, 0, false);
//        Array<int>::Iterator rit(&a, -1, true);
//
//        CHECK(!it.hasNext());
//        CHECK(!rit.hasNext());
//    }
//
//    // Результаты тестирования
//    std::cout << "\n========================\n";
//    std::cout << "Total:  " << passed + failed << '\n';
//    std::cout << "Passed: " << passed << '\n';
//    std::cout << "Failed: " << failed << '\n';
//    std::cout << "========================\n";
//
//    return failed == 0 ? 0 : 1;
//}
//
//#undef CHECK

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
