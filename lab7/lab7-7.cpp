#include <iostream>
#include <iomanip>
#include <string>
#include <string_view>
#include <map>
#include <concepts>
#include <stdexcept>

const double USD_TO_EUR_RATE = 0.9;
const int MONEY_PRECISION = 2;

/**
 * Концепт валюты: тип обязан иметь статическое поле code,
 * которое можно превратить в строку.
 */
template <typename C>
concept CurrencyTag = requires {
    { C::code } -> std::convertible_to<std::string_view>;
};

/**
 * Валюта «доллар США».
 */
struct USD {
    static constexpr std::string_view code = "USD";
};

/**
 * Валюта «евро».
 */
struct EUR {
    static constexpr std::string_view code = "EUR";
};

/**
 * Сумма денег в конкретной валюте.
 * T — числовой тип суммы, C — валюта (обязана удовлетворять CurrencyTag).
 */
template <typename T, CurrencyTag C>
class Money {
public:
    T amount;

    explicit Money(T value) : amount(value){
    }

    /**
     * Сложение разрешено только с суммой той же валюты:
     * параметр имеет тип Money<T, C> с тем же C.
     */
    Money<T, C> operator+(const Money<T, C>& other) const {
        Money<T, C> result(amount + other.amount);
        return result;
    }

    std::string_view currencyCode() const {
        return C::code;
    }
};

/**
 * Вывод суммы в поток: «150.00 USD».
 */
template <typename T, CurrencyTag C>
std::ostream& operator<<(std::ostream& out, const Money<T, C>& money){
    out << std::fixed << std::setprecision(MONEY_PRECISION) << money.amount << " " << C::code;
    return out;
}

/**
 * Проверка «можно ли сложить A и B» (используется в static_assert).
 */
template <typename A, typename B>
concept Addable = requires(A a, B b) {
    a + b;
};

static_assert(Addable<Money<double, USD>, Money<double, USD>>, "USD + USD должно работать");
static_assert(!Addable<Money<double, USD>, Money<double, EUR>>, "USD + EUR не должно компилироваться");

/**
 * Политика конвертации с фиксированным курсом.
 */
class FixedRateConverter {
public:
    /**
     * Курс: сколько единиц валюты to стоит одна единица валюты from.
     */
    static double rate(const std::string& from, const std::string& to){
        double result = 0.0;
        if (from == to) {
            result = 1.0;
        } else if (from == USD::code && to == EUR::code) {
            result = USD_TO_EUR_RATE;
        } else if (from == EUR::code && to == USD::code) {
            result = 1.0 / USD_TO_EUR_RATE;
        } else {
            throw std::invalid_argument("Нет курса для пары " + from + "/" + to);
        }
        return result;
    }
};

/**
 * Концепт политики конвертации: у типа есть статический rate(from, to),
 * возвращающий число.
 */
template <typename Converter>
concept RateConverter = requires(const std::string& from, const std::string& to) {
    { Converter::rate(from, to) } -> std::convertible_to<double>;
};

/**
 * Кошелёк: карта «код валюты -> сумма». Конвертация делегируется политике Converter.
 */
template <RateConverter Converter>
class Wallet {
private:
    std::map<std::string, double> _balances;

public:
    /**
     * Увеличивает баланс валюты currency на amount.
     */
    void add(const std::string& currency, double amount){
        _balances[currency] += amount;
    }

    /**
     * Перегрузка: добавление типобезопасной суммы Money.
     */
    template <typename T, CurrencyTag C>
    void add(const Money<T, C>& money){
        add(std::string(C::code), static_cast<double>(money.amount));
    }

    /**
     * Пересчитывает все суммы кошелька в базовую валюту.
     */
    double totalIn(const std::string& base_currency) const {
        double total = 0.0;
        for (const auto& [currency, amount] : _balances) {
            total += amount * Converter::rate(currency, base_currency);
        }
        return total;
    }

    void print() const {
        std::cout << "Кошелёк:" << std::endl;
        for (const auto& [currency, amount] : _balances) {
            std::cout << "  " << currency << ": " << std::fixed << std::setprecision(MONEY_PRECISION)
                      << amount << std::endl;
        }
    }
};

int main(){
    std::cout << "===== Базовый вариант: Money<T, C> =====" << std::endl;
    Money<double, USD> salary(100.0);
    Money<double, USD> bonus(50.0);
    Money<double, USD> income = salary + bonus;
    std::cout << salary << " + " << bonus << " = " << income << std::endl;

    Money<double, EUR> rent(40.0);
    Money<double, EUR> food(25.5);
    std::cout << rent << " + " << food << " = " << (rent + food) << std::endl;

    Money<int, USD> coins(7);
    std::cout << "Целочисленная сумма: " << (coins + coins) << std::endl;

    // Money<double, USD> wrong = salary + rent;  // ошибка компиляции: разные валюты
    std::cout << "USD + EUR запрещено на этапе компиляции (см. static_assert)" << std::endl;

    std::cout << std::endl << "===== Усложнённый вариант: FixedRateConverter =====" << std::endl;
    std::cout << "rate(USD, EUR) = " << FixedRateConverter::rate("USD", "EUR") << std::endl;
    std::cout << "rate(EUR, USD) = " << FixedRateConverter::rate("EUR", "USD") << std::endl;

    std::cout << std::endl << "===== Усложнённый вариант: Wallet<FixedRateConverter> =====" << std::endl;
    Wallet<FixedRateConverter> wallet;
    wallet.add("USD", 100.0);
    wallet.add("EUR", 90.0);
    wallet.add(income);
    wallet.add(rent);
    wallet.print();
    std::cout << "Итого в USD: " << wallet.totalIn("USD") << " USD" << std::endl;
    std::cout << "Итого в EUR: " << wallet.totalIn("EUR") << " EUR" << std::endl;

    std::cout << std::endl << "===== Валюта без курса =====" << std::endl;
    wallet.add("RUB", 1000.0);
    try {
        double total_usd = wallet.totalIn("USD");
        std::cout << "Итого в USD: " << total_usd << std::endl;
    } catch (const std::invalid_argument& error) {
        std::cout << "Ошибка: " << error.what() << std::endl;
    }
    return 0;
}
