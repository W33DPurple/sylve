#pragma once
// A picture of the screen written as a PNG: for the tests and the mode without a device.
// Own code, no library: runs of equal bytes and rows equal to the one above are all it packs.
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace push {
namespace png {

struct Bits {
	std::vector<uint8_t>& out;
	uint32_t acc = 0;
	int n = 0;
	void put(uint32_t v, int bits) {  // low bit first
		acc |= v << n;
		for (n += bits; n >= 8; n -= 8, acc >>= 8)
			out.push_back(uint8_t(acc));
	}
	void code(uint32_t v, int bits) {  // a Huffman code: high bit first
		for (int i = bits - 1; i >= 0; i--)
			put(v >> i & 1, 1);
	}
	void literal(int v) {
		if (v < 144) code(uint32_t(0x30 + v), 8);
		else if (v < 256) code(uint32_t(0x190 + v - 144), 9);
		else if (v < 280) code(uint32_t(v - 256), 7);
		else code(uint32_t(0xC0 + v - 280), 8);
	}
	/// `len` of 3 to 258 bytes again, one byte back.
	void repeat(int len) {
		static const int base[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
		static const int extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
		int k = 28;
		while (base[k] > len) k--;
		literal(257 + k);
		put(uint32_t(len - base[k]), extra[k]);
		code(0, 5);  // distance 1
	}
};

inline uint32_t crc(const uint8_t* p, size_t n) {
	uint32_t c = 0xFFFFFFFFu;
	for (size_t i = 0; i < n; i++) {
		c ^= p[i];
		for (int k = 0; k < 8; k++)
			c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1;
	}
	return ~c;
}

/// `rgb`: w * h * 3 bytes, red first.
inline std::vector<uint8_t> encode(const uint8_t* rgb, int w, int h) {
	std::vector<uint8_t> raw;
	raw.reserve(size_t(w * 3 + 1) * h);
	for (int y = 0; y < h; y++) {  // each row less the one above it (filter 2)
		raw.push_back(2);
		for (int i = 0; i < w * 3; i++)
			raw.push_back(uint8_t(rgb[y * w * 3 + i] - (y ? rgb[(y - 1) * w * 3 + i] : 0)));
	}
	std::vector<uint8_t> z = {0x78, 0x01};
	Bits b{z};
	b.put(1, 1), b.put(1, 2);
	for (size_t i = 0; i < raw.size();) {
		size_t e = i + 1;
		while (e < raw.size() && raw[e] == raw[i] && e - i < 259) e++;
		b.literal(raw[i]);
		if (e - i >= 4) b.repeat(int(e - i - 1)), i = e;
		else i++;
	}
	b.literal(256);
	if (b.n) b.put(0, 8 - b.n);
	uint32_t a1 = 1, a2 = 0;
	for (uint8_t v : raw) a1 = (a1 + v) % 65521, a2 = (a2 + a1) % 65521;
	for (uint32_t v = a2 << 16 | a1, k = 0; k < 4; k++) z.push_back(uint8_t(v >> (24 - 8 * k)));

	std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
	auto word = [](std::vector<uint8_t>& v, uint32_t x) { for (int k = 24; k >= 0; k -= 8) v.push_back(uint8_t(x >> k)); };
	auto chunk = [&](const char* name, const std::vector<uint8_t>& data) {
		word(out, uint32_t(data.size()));
		std::vector<uint8_t> body(name, name + 4);
		body.insert(body.end(), data.begin(), data.end());
		out.insert(out.end(), body.begin(), body.end());
		word(out, crc(body.data(), body.size()));
	};
	std::vector<uint8_t> head;
	word(head, uint32_t(w)), word(head, uint32_t(h));
	head.insert(head.end(), {8, 2, 0, 0, 0});
	chunk("IHDR", head), chunk("IDAT", z), chunk("IEND", {});
	return out;
}

inline bool write(const std::string& path, const uint8_t* rgb, int w, int h) {
	const std::vector<uint8_t> d = encode(rgb, w, h);
	std::FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) return false;
	const bool ok = std::fwrite(d.data(), 1, d.size(), f) == d.size();
	return std::fclose(f) == 0 && ok;
}

}  // namespace png
}  // namespace push
