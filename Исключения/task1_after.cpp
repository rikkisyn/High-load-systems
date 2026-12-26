#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

const size_t TOTAL_PACKETS = 1'000'000;

struct Order {
    uint64_t id;
    double price;
    uint32_t quantity;
};

enum class ParseError { 
    InvalidFormat 
};

std::vector<std::string> generate_traffic(size_t count) {
    std::vector<std::string> packets;
    packets.reserve(count);
    for (size_t i = 0; i < count; ++i)
        packets.push_back(i % 20 == 0 ? "BAD_PACKET_DATA" : "OK_ORDER");
    return packets;
}

std::variant<Order, ParseError> parse_order(std::string_view raw_packet, uint64_t id) noexcept {
    if (raw_packet != "OK_ORDER")
        {
            return ParseError::InvalidFormat;
        }
    return Order{id, 105.5, 10};
}

int main() {
    auto traffic = generate_traffic(TOTAL_PACKETS);

    auto start = std::chrono::high_resolution_clock::now();
    uint64_t valid_orders = 0, rejected_orders = 0, total_quantity = 0;
    for (size_t i = 0; i < traffic.size(); ++i) {
        auto result = parse_order(traffic[i], i);
        if (const Order* ord = std::get_if<Order>(&result)) {
            valid_orders++;
            total_quantity += ord->quantity;
        } else {
            rejected_orders++;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Time: " << std::chrono::duration<double, std::milli>(end - start).count()
              << " ms | Valid: " << valid_orders << " | Rejected: " << rejected_orders
              << " | Quantity: " << total_quantity << "\n";
}
