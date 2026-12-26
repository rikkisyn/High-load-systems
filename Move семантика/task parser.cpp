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
void operator delete(void* ptr) noexcept { std::free(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { std::free(ptr); }

struct ParsedPacket {
    std::string_view id;
    std::string_view command;
    std::string_view payload;
};

ParsedPacket parsePacket(std::string_view raw) {
    ParsedPacket packet;

    std::size_t first = raw.find(':');
    if (first == std::string_view::npos) return packet;

    std::size_t second = raw.find(':', first + 1);
    if (second == std::string_view::npos) return packet;

    // Как и в исходном коде: полей должно быть ровно три
    if (raw.find(':', second + 1) != std::string_view::npos) return packet;

    packet.id = raw.substr(0, first);
    packet.command = raw.substr(first + 1, second - first - 1);
    packet.payload = raw.substr(second + 1);
    return packet;
}

int main() {
    std::string_view raw = "1234567890:SEND_MESSAGE:hello_from_api_gateway_client";

    int before = g_allocations;
    ParsedPacket packet = parsePacket(raw);
    int used = g_allocations - before;

    std::cout << "ID:      " << packet.id << '\n';
    std::cout << "COMMAND: " << packet.command << '\n';
    std::cout << "PAYLOAD: " << packet.payload << '\n';
    std::cout << "Аллокаций в куче: " << used << '\n';
}
