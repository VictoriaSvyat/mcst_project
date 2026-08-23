#include <stdio.h>

// базовый случай: start = 0, step = 1, factor = 4
int test1(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * 4;
    }

    return sum;
}


// ненулевое начало и step = 2
int test2(int n) {
    int sum = 0;

    for (int i = 3; i < n; i += 2) {
        sum += i * 5;
    }

    return sum;
}


// константа стоит слева: 7 * i
int test3(int n) {
    int sum = 0;

    for (int i = 1; i < n; ++i) {
        sum += 7 * i;
    }

    return sum;
}


// начальное значение индуктивной переменной не является константой 
int test4(int start, int n) {
    int sum = 0;

    for (int i = start; i < n; ++i) {
        sum += i * 3;
    }

    return sum;
}


// отрицательный множитель
int test5(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * -3;
    }

    return sum;
}


// отрицательный шаг
int test6(int n) {
    int sum = 0;

    for (int i = n; i > 0; i -= 2) {
        sum += i * 6;
    }

    return sum;
}

// несколько умножений одной индуктивной переменной внутри одного цикла
int test7(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * 4;
        sum += i * 7;
    }

    return sum;
}

// множитель х не константа
// оптимизироваться не должно
int test8(int n, int x) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * x;
    }

    return sum;
}

// несколько циклов независимых в одной функции
int test9(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * 2;
    }

    for (int j = 1; j < n; j += 3) {
        sum += j * 5;
    }

    return sum;
}

// цикл без умножения
// оптимизироваться не должно
int test10(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i;
    }

    return sum;
}

// вложенные циклы
int test11(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            sum += j * 3;
        }
    }

    return sum;
}

// х вычисляется внутри цикла и потом используется снаружи
// оптимизироваться не должно
int test12(int n) {
    int i = 0;
    int x = 0;

    do {
        x = i * 4;
        ++i;
    } while (i < n);

    return x;
}

// множитель 0
int test13(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * 0;
    }

    return sum;
}

// множитель 1
int test14(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * 1;
    }

    return sum;
}

// множитель -1
int test15(int n) {
    int sum = 0;

    for (int i = 0; i < n; ++i) {
        sum += i * -1;
    }

    return sum;
}

int main() {
    printf("test1 = %d\n", test1(10));
    printf("test2 = %d\n", test2(15));
    printf("test3 = %d\n", test3(10));
    printf("test4 = %d\n", test4(4, 10));
    printf("test5 = %d\n", test5(10));
    printf("test6 = %d\n", test6(10));
    printf("test7 = %d\n", test7(10));
    printf("test8 = %d\n", test8(10, 5));
    printf("test9 = %d\n", test9(10));
    printf("test10 = %d\n", test10(10));
    printf("test11 = %d\n", test11(5));
    printf("test12 = %d\n", test12(5));
    printf("test13 = %d\n", test13(10));
    printf("test14 = %d\n", test14(10));
    printf("test15 = %d\n", test15(10));

    return 0;
}
