// The project's Ed25519 release key: the public half of the key the release workflow signs each release's SHA256SUMS
// with (tools/release_sign.sh, the RELEASE_SIGNING_KEY secret). The same 32 bytes as deploy/release-key.pub. A new
// key is an edit of both; launchers built before it never update to a release signed with the new one.
#pragma once

#include <array>
#include <cstdint>

namespace launcher {

inline constexpr std::array<std::uint8_t, 32> kReleaseKey = {
    0xaf, 0xda, 0xf7, 0x46, 0x18, 0x13, 0x51, 0xaf, 0x23, 0x3a, 0xd5, 0x4b, 0xa3, 0x95, 0x2c, 0x67, 0xde, 0xfe, 0xcb, 0x25, 0x66, 0x3c, 0xb6, 0x98, 0x45, 0x32, 0x7a, 0xa3, 0x48, 0x92, 0x80, 0xc7};

} // namespace launcher
