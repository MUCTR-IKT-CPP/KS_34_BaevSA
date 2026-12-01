#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

/**
 * Данные студента.
 * name — имя, average_grade — средний балл.
 */
class Student{
public:
    std::string name{};
    double average_grade{};
};

/**
 * Создаёт правило сравнения студентов по среднему баллу.
 * Лямбда сохраняет копию ASCENDING и помнит выбранный порядок после выхода из функции.
 */
auto createGradeComparator(const bool ASCENDING){
    return [ASCENDING](const Student& left, const Student& right){
        if (ASCENDING) {
            return left.average_grade < right.average_grade;
        }
        return left.average_grade > right.average_grade;
    };
}

/**
 * Выводит имена и баллы студентов. Шаблон позволяет одинаково печатать дек и вектор.
 */
template <typename Container>
void printStudents(const Container& students){
    for (const Student& student : students) {
        std::cout << student.name << " — " << student.average_grade << '\n';
    }
}

int main(){
    /**
     * Исходная группа из 20 студентов. Баллы 4.0 и 4.5 позволяют проверить границы отбора.
     */
    std::deque<Student> students = {
        {"Анна", 4.6}, {"Борис", 3.8}, {"Вера", 4.5}, {"Глеб", 4.2},
        {"Дарья", 4.7}, {"Егор", 3.9}, {"Жанна", 4.1}, {"Иван", 4.8},
        {"Кира", 4.4}, {"Лев", 3.7}, {"Мария", 4.6}, {"Никита", 4.0},
        {"Ольга", 4.3}, {"Павел", 3.6}, {"Роман", 4.5}, {"Софья", 4.7},
        {"Тимур", 4.2}, {"Алиса", 4.8}, {"Артём", 4.0}, {"Юлия", 4.4}
    };
    std::cout << std::fixed << std::setprecision(1);

    /**
     * Сортируем дек по убыванию балла. При последующем поиске первым встретится
     * студент с наибольшим баллом среди тех, кто подходит под условие.
     */
    std::sort(students.begin(), students.end(), [](const Student& left, const Student& right){
        return left.average_grade > right.average_grade;
    });

    /**
     * Ищем имя на заглавную кириллическую «А» и балл выше 4.0.
     * Вызов rfind с позицией 0 проверяет совпадение в самом начале имени.
     */
    const auto FOUND_STUDENT = std::find_if(students.begin(), students.end(), [](const Student& student){
        const double SEARCH_GRADE_THRESHOLD = 4.0;
        return student.name.rfind("А", 0) == 0 && student.average_grade > SEARCH_GRADE_THRESHOLD;
    });
    if (FOUND_STUDENT != students.end()) {
        std::cout << "Первый подходящий студент: " << FOUND_STUDENT->name << " — " << FOUND_STUDENT->average_grade << '\n';
    } else {
        std::cout << "Подходящий студент не найден.\n";
    }

    /**
     * Копируем в вектор отличников с исходным баллом выше 4.5.
     * back_inserter добавляет каждого подходящего студента в конец вектора.
     */
    std::vector<Student> top_students{};
    std::copy_if(students.begin(), students.end(), std::back_inserter(top_students), [](const Student& student){
        const double TOP_GRADE_THRESHOLD = 4.5;
        return student.average_grade > TOP_GRADE_THRESHOLD;
    });

    /**
     * Выводим дек до и после надбавки. Лямбда хранит копию GRADE_BONUS,
     * а студента получает по ссылке, поэтому for_each меняет баллы прямо в деке.
     */
    std::cout << "\nДо надбавки:\n";
    printStudents(students);
    const double GRADE_BONUS = 0.2;
    const auto ADD_BONUS = [GRADE_BONUS](Student& student){
        student.average_grade += GRADE_BONUS;
    };
    std::for_each(students.begin(), students.end(), ADD_BONUS);
    std::cout << "\nПосле надбавки:\n";
    printStudents(students);

    /**
     * Сортируем отличников по возрастанию. Вектор хранит копии студентов,
     * поэтому здесь выводятся баллы, которые были у них до надбавки.
     */
    std::sort(top_students.begin(), top_students.end(), createGradeComparator(true));
    std::cout << "\nОтличники по возрастанию исходного балла:\n";
    printStudents(top_students);
    return 0;
}
