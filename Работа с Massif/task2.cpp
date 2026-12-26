#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

std::string receive_raw_syslog(int packet_id) {
    std::string record = "RULE_" + std::to_string(packet_id % 50'000) + ": ";
    record.append(4096, 'A');
    return record;
}

struct StringHash {
    using is_transparent = void;
    size_t operator()(std::string_view s) const {
        return std::hash<std::string_view>{}(s);
    }
};

class SecurityAggregator {
    std::unordered_map<std::string, size_t, StringHash, std::equal_to<>> rule_hits_;

public:
    void process_record(std::string&& raw_record) {
        size_t sep = raw_record.find(':');
        std::string_view rule_id(raw_record.data(), sep);

        auto it = rule_hits_.find(rule_id);
        if (it == rule_hits_.end()) {
            rule_hits_.emplace(std::string(rule_id), 1); // копия только ID
        } else {
            it->second++;
        }
    }
};

int main() {
    SecurityAggregator aggregator;
    for (int i = 0; i < 100'000; ++i) {
        aggregator.process_record(receive_raw_syslog(i));
    }
    return 0;
}
