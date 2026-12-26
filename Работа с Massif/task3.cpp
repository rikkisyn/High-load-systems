#include <iostream>
#include <memory>
#include <unordered_map>

struct RasterTile {
    int zoom_x;
    int zoom_y;
    char bitmap[1024 * 1024];
};

class TileCache {
    std::unordered_map<int, std::weak_ptr<RasterTile>> registry_;
    size_t created_ = 0;

public:
    std::shared_ptr<RasterTile> acquire_tile(int tile_id) {
        auto it = registry_.find(tile_id);
        if (it != registry_.end()) {
            if (auto existing = it->second.lock()) {
                return existing;
            }
        }
        std::shared_ptr<RasterTile> tile(new RasterTile());
        tile->zoom_x = tile_id;
        registry_[tile_id] = tile;

        if (++created_ % 100 == 0) {
            std::erase_if(registry_, [](const auto& entry) {
                return entry.second.expired();
            });
        }
        return tile;
    }
};

int main() {
    TileCache cache;
    for (int i = 0; i < 500; ++i) {
        auto tile = cache.acquire_tile(i);
        tile->bitmap[0] = static_cast<char>(i);
    }
    std::cout << "Active sessions: 0\n";
    return 0;
}
