#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace lexi {
struct NativeLine {
 std::int32_t time=0; std::string prefix,text; int type=0;
 std::uint32_t text_color=0,prefix_color=0;
 bool operator==(const NativeLine& b) const;
};
// SA-MP exposes a chronological rolling buffer, not stable message IDs.
class NativeFeed {
 std::vector<NativeLine> previous;
public:
 std::vector<NativeLine> update(std::vector<NativeLine> snapshot);
 void reset(){previous.clear();}
};
// Native input buffer is 129 bytes including terminator. Validate encoded bytes, not UTF-8.
bool native_payload_ok(const std::string& encoded);
}
