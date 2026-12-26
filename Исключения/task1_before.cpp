#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

const size_t TOTAL_PACKETS = 1'000'000;

struct Order {
    uint64_t id;
    double price;
    uint32_t quantity;
};

std::vector<std::string> generate_traffic(size_t count) {
    std::vector<std::string> packets;
    packets.reserve(count);
    for (size_t i = 0; i < count; ++i)
        packets.push_back(i % 20 == 0 ? "BAD_PACKET_DATA" : "OK_ORDER");
    return packets;
}

Order parse_order_with_exceptions(std::string_view raw_packet, uint64_t id) {
    std::string trace_context = "session_trace_log_buffer_allocation"; 
    if (raw_packet != "OK_ORDER")
        throw std::runtime_error("Invalid packet format"); 
    return Order{id, 105.5, 10};
}

int main() {
    auto traffic = generate_traffic(TOTAL_PACKETS);

    auto start = std::chrono::high_resolution_clock::now();
    uint64_t valid_orders = 0, rejected_orders = 0, total_quantity = 0;
    for (size_t i = 0; i < traffic.size(); ++i) {
        try {
            Order ord = parse_order_with_exceptions(traffic[i], i);
            valid_orders++;
            total_quantity += ord.quantity;
        } catch (const std::exception&) {
            rejected_orders++;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Time: " << std::chrono::duration<double, std::milli>(end - start).count()
              << " ms | Valid: " << valid_orders << " | Rejected: " << rejected_orders
              << " | Quantity: " << total_quantity << "\n";
}
