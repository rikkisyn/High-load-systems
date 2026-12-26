#include <algorithm>
#include <cstdint>
#include <queue>
#include <string>
#include <vector>
#ifdef __GLIBC__
#include <malloc.h> 
#endif

struct TelemetryEvent {
    uint64_t device_id;
    std::string payload;
    std::vector<int> metrics;
};

class IngestionBuffer {
    std::queue<TelemetryEvent> buffer_;
    size_t max_size_ = 0;

    static constexpr size_t kBigQueue = 1'000;

    void shrink() {
        std::queue<TelemetryEvent> fresh;
        while (!buffer_.empty()) {
            fresh.push(std::move(buffer_.front()));
            buffer_.pop();
        }
        buffer_.swap(fresh);
        max_size_ = buffer_.size();
    }

public:
    void enqueue(TelemetryEvent&& event) {
        buffer_.push(std::move(event));
        max_size_ = std::max(max_size_, buffer_.size());
    }

    void flush_batch(size_t batch_size) {
        for (size_t i = 0; i < batch_size && !buffer_.empty(); ++i)
       {
            volatile size_t bytes = buffer_.front().payload.size();
            (void)bytes;
            buffer_.pop();
        }

        if (max_size_ > kBigQueue && buffer_.size() < max_size_ / 4) {
            shrink();
#ifdef __GLIBC__
            malloc_trim(0);
#endif
        }
    }
};

int main() {
    IngestionBuffer buffer;
    for (int i = 0; i < 200'000; ++i) {
        buffer.enqueue(TelemetryEvent{
            static_cast<uint64_t>(i), std::string(256, 'x'), std::vector<int>(64, i)
        });
    }
    buffer.flush_batch(199'990);

    for (int i = 0; i < 50'000; ++i) {
        buffer.enqueue(TelemetryEvent{1, "ping", {1, 2}});
        buffer.flush_batch(1);
    }
    return 0;
}
