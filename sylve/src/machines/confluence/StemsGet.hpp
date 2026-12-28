#pragma once
// CONFLUENCE, the weights of the stems: taken from Deezer when the user asks for them, never before,
// and never given away by Sylve (LICENSE-3rdparty.md says why). No Rack here.
#include <atomic>
#include <cstdint>
#include <string>

namespace confluence {
namespace stems {

constexpr const char* kFrom = "https://github.com/deezer/spleeter/releases/download/v1.4.0/4stems.tar.gz";
constexpr int64_t kSize = 146308147;  // bytes
constexpr const char* kSum = "3adb4a50ad4eb18c7c4d65fcf4cf2367a07d48408a5eb7d03cd20067429dfaa8";  // SHA-256, in the release's own checksum.json

/// Deezer's archive into `file`; what a call before left there goes on from where it stopped.
/// `got`: bytes there so far. False: why, in a few words (the file stays, for the next time).
bool fetch(const std::string& file, std::atomic<int64_t>& got, const std::atomic<bool>& stop, std::string& why);
/// The archive checked, opened, and its model written at `to` in our own way (StemsNet.hpp). The archive stays.
/// `wrong`: it is not Deezer's file (its size, its checksum); any other failure is not its fault.
bool unpackModel(const std::string& archive, const std::string& to, std::string& why, bool* wrong = nullptr, const std::atomic<bool>* stop = nullptr);
std::string sha256(const uint8_t* p, size_t n);  // 64 letters

}  // namespace stems
}  // namespace confluence
