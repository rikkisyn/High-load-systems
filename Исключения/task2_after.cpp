#include <chrono>
#include <cstring>
#include <iostream>
#include <vector>

const size_t ELEMENTS_COUNT = 100'000;
const size_t BUFFER_SIZE = 1024;

class Payload {
public:
    static inline size_t copy_count = 0, move_count = 0;

    Payload() : data_(new char[BUFFER_SIZE]) { std::memset(data_, 1, BUFFER_SIZE); }

    Payload(const Payload& other) : data_(new char[BUFFER_SIZE]) {
        std::memcpy(data_, other.data_, BUFFER_SIZE);
        copy_count++;
    }

    Payload(Payload&& other) noexcept : data_(other.data_) {
        other.data_ = nullptr;
        move_count++;
    }

    ~Payload() { delete[] data_; }

private:
    char* data_;
};

int main() {
    std::vector<Payload> vec;

    auto start = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < ELEMENTS_COUNT; ++i) vec.push_back(Payload());
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Time: " << std::chrono::duration<double, std::milli>(end - start).count()
              << " ms | Copies: " << Payload::copy_count << " | Moves: " << Payload::move_count << "\n";
}
