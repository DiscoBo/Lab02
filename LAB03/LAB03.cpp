// LAB03.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//
    //1) выбери опорный элемент (pivot) -> x
    // Pivot из медианы от arr[0], arr[n/2] и  arr[n - 1]
    //2) выполни partition от pivot
    // перераспредели элементы чтобы слева <x, справа >= x
    //3) вызови QuickSort (arr,o,i) и QuickSort (arr, i + 1, n)
    //в лучшем случае O (n log n), в худшем случае O(n^2)

    //Если выбирать опорные элементы независимо и равновероятно, то матожидание временеи работы составит O(n log n)

    //Алгоритм медианы медиан
    //как выбрать такой опорный элемент чтобы гарантированно было нормальное разбиение
    //1) разделм массив на блоки по 5 элементов
    //2) найди медиану в каждом из них (сортировкой пузырьком можно)
    //3) запустись рекурсивно от массива медиан
    //4) 

    // В классической и практической реализации алгоритма «медиана медиан» 
    // (Median of Medians / BFPRT) на C++ группы из 5 элементов сортируются 
    // сортировкой вставками (Insertion Sort) либо с помощью сетей сортировки (Sorting Networks).

#include <iostream>
#include <functional> // std::less
#include <utility>    // std::move

template <typename T>
void MySwap(T& a, T& b) {
    T temp(std::move(a));
    a = std::move(b);
    b = std::move(temp);
}

//insertion sort - берем индекс i = 0, смотрим i + 1, если больше arr[i] оставляем, если меньше, запихиваем влево
template <typename T, typename Compare = std::less<T>>
void InsertionSort(T* first, T* last, Compare comp = Compare()) {
    if (first == nullptr || last == nullptr || last - first <= 1) {
        return;
    }

    for (T* i = first + 1; i < last; ++i) {
        T key = std::move(*i);
        T* j = i;

        // Сдвигаем элементы вправо, пока не найдем место для key
        while (j > first && comp(key, *(j - 1))) {
            *j = std::move(*(j - 1));
            --j;
        }
        *j = std::move(key);
    }
}

template <typename T, typename Compare = std::less<T>>
void QuickSort(T* first, T* last, Compare comp = Compare()) {
    //оптимизация для рекурсии
    constexpr int treshold = 16;//гарантирует вычисление значения на этапе компиляции
    //просто проверка
    if (first == nullptr || last == nullptr)
        return;
    //оптимизация для рекурсии
    while (last - first > 1) {
        int size = std::distance(first, last);
        //оптимизация для рекурсии, применяем insertionsort если размер отрубленного отрезка меньше или равно 16
        if (size <= treshold) {
            InsertionSort(first, last, comp);
            return;
        }
        //1) ищем pivot
        auto middle = first + size / 2;
        T arr[3] = { *first,*middle,*(last - 1) };
        InsertionSort(arr, arr + 3);
        T pivot = std::move(arr[1]);
        //2) partition
        MySwap(pivot, *(last - 1)
            T * i = fisrt
            T * j = first;
        for (; j != pivot; ++j) {
            if (comp(*j, *pivot)) {
                MySwap(*i, *j);
                ++i;
            }
        }
        MySwap(*pivot, *i);
        if (i - first < pivot - i - 1) {
            QuickSort(first, i + 1, comp);
            first = pivot + 1;
        }
        else {
            QuickSort(pivot + 1, last, comp);
            last = pivot;
        }
    }
}


int main()
{
    std::cout << "Hello World!\n";
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
