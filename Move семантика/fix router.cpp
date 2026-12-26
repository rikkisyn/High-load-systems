#include <charconv>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string_view>

static int g_allocations = 0;

void* operator new(std::size_t size) {
    ++g_allocations;
    if (void* ptr = std::malloc(size)) return ptr;
    throw std::bad_alloc();
}
void operator delete(void* ptr) noexcept { 
    std::free(ptr); 
}
void operator delete(void* ptr, std::size_t) noexcept { 
    std::free(ptr); 
}

void handleApple(double price, int qty) {
    std::cout << "[AAPL handler]  цена=" << price << " кол-во=" << qty << '\n';
}
void handleGoogle(double price, int qty) {
    std::cout << "[GOOG handler]  цена=" << price << " кол-во=" << qty << '\n';
}
void handleMicrosoft(double price, int qty) {
    std::cout << "[MSFT handler]  цена=" << price << " кол-во=" << qty << '\n';
}

class FixMessageRouter {
public:
    void route(std::string_view message) const {
        std::string_view ticker = find(message, "55=");
        double price = toNumber<double>(find(message, "44="));
        int qty = toNumber<int>(find(message, "38="));

        if (price <= 0 || qty <= 0) std::cout << "Ошибка: некорректное сообщение\n";
        else if (ticker == "AAPL") handleApple(price, qty);
        else if (ticker == "GOOG") handleGoogle(price, qty);
        else if (ticker == "MSFT") handleMicrosoft(price, qty);
        else std::cout << "Ошибка: неизвестный тикер " << ticker << '\n';
    }

private:
    static std::string_view find(std::string_view message, std::string_view key) {
        while (!message.empty()) {
            std::size_t end = message.find(';');
            std::string_view field = message.substr(0, end);
            if (field.substr(0, key.size()) == key) return field.substr(key.size());
            if (end == std::string_view::npos) break;
            message.remove_prefix(end + 1);
        }
        return {};
    }

    template <typename T>
    static T toNumber(std::string_view text) {
        T value{};
        const char* end = text.data() + text.size();
        auto [ptr, error] = std::from_chars(text.data(), end, value);
        return error == std::errc() && ptr == end ? value : T{};
    }
};

int main() {
    std::string_view messages[] = {
        "8=FIX.4.4;35=D;49=BROKER;56=EXCHANGE;55=AAPL;44=150.25;38=100",
        "8=FIX.4.4;35=D;49=BROKER;56=EXCHANGE;55=MSFT;44=410.5;38=20",
        "8=FIX.4.4;35=D;49=BROKER;56=EXCHANGE;55=XXXX;44=10;38=5",
        "8=FIX.4.4;35=D;49=BROKER;56=EXCHANGE;55=GOOG;44=abc;38=5",
    };

    FixMessageRouter router;
    int before = g_allocations;
    for (std::string_view message : messages) router.route(message);
    int used = g_allocations - before;

    std::cout << "Аллокаций в куче: " << used << '\n';
}