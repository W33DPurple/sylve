#pragma once
// (ultime) BRUME's wavetable layer reads the PPG's own sixteen tables
// (wave22::WaveStore, src/machines/ppgwave/Waves.hpp, not edited) band-limited:
// each of their 60 waves of 128 bytes is taken apart once (its 63 harmonics)
// and kept as seven versions, from all 63 harmonics down to the fundamental
// alone, so that a high note does not fold its harmonics back (the PPG reads
// its bytes raw: the grit of the instrument, which the layer's "Grit" keeps).
// Built once, on the thread that first asks (the module's constructor: never
// the audio thread), 16 x 60 x 7 x 128 values of 16 bits (1.7 MB). Pure C++17.
#include "../ppgwave/Waves.hpp"

#include <cmath>
#include <cstdint>
#include <memory>

namespace brume {

struct WaveBank {
	static constexpr int kTables = wave22::kOwnTables;   // 16
	static constexpr int kWaves = wave22::kSweepWaves;   // 60
	static constexpr int kLen = wave22::kWaveLength;     // 128
	static constexpr int kLevels = 7;                    // 63, 32, 16, 8, 4, 2, 1 harmonics
	static constexpr float kScale = 1.6f / 32767.f;      // the band-limited waves overshoot the bytes a little
	int16_t* data = nullptr;
	const wave22::WaveStore* store = nullptr;

	WaveBank() {
		store = &wave22::WaveStore::get();
		static std::unique_ptr<int16_t[]> keep(new int16_t[static_cast<size_t>(kTables) * kWaves * kLevels * kLen]);
		data = keep.get();
		float sn[kLen], cs[kLen];
		for (int n = 0; n < kLen; n++) {
			sn[n] = static_cast<float>(std::sin(2.0 * 3.14159265358979323846 * n / kLen));
			cs[n] = static_cast<float>(std::cos(2.0 * 3.14159265358979323846 * n / kLen));
		}
		static const int caps[kLevels] = {63, 32, 16, 8, 4, 2, 1};
		for (int t = 0; t < kTables; t++)
			for (int w = 0; w < kWaves; w++) {
				const uint8_t* b = store->own[t][w];
				float x[kLen], re[kLen / 2] = {}, im[kLen / 2] = {};
				for (int n = 0; n < kLen; n++)
					x[n] = (static_cast<float>(b[n]) - 127.5f) / 127.5f;
				for (int k = 1; k < kLen / 2; k++) {
					float r = 0.f, i = 0.f;
					for (int n = 0; n < kLen; n++) {
						r += x[n] * cs[(k * n) & (kLen - 1)];
						i += x[n] * sn[(k * n) & (kLen - 1)];
					}
					re[k] = 2.f * r / kLen;
					im[k] = 2.f * i / kLen;
				}
				// From the fundamental up: each level is the one below and its harmonics.
				float y[kLen] = {};
				int have = 0;
				for (int lv = kLevels - 1; lv >= 0; lv--) {
					for (int k = have + 1; k <= caps[lv]; k++)
						for (int n = 0; n < kLen; n++)
							y[n] += re[k] * cs[(k * n) & (kLen - 1)] + im[k] * sn[(k * n) & (kLen - 1)];
					have = caps[lv];
					int16_t* out = wave(t, w, lv);
					for (int n = 0; n < kLen; n++) {
						float v = y[n] / kScale;
						out[n] = static_cast<int16_t>(v > 32767.f ? 32767 : (v < -32767.f ? -32767 : std::lround(v)));
					}
				}
			}
	}
	int16_t* wave(int t, int w, int lv) const { return data + ((static_cast<size_t>(t) * kWaves + w) * kLevels + lv) * kLen; }
	/// The level for a note of `hz` at `sr`: the most harmonics under 0.45 sr.
	static int levelFor(float hz, float sr) {
		float most = 0.45f * sr / (hz > 1.f ? hz : 1.f);
		int lv = 0, cap = 63;
		while (lv < kLevels - 1 && static_cast<float>(cap) > most) {
			lv++;
			cap = lv == 1 ? 32 : cap / 2;
		}
		return lv;
	}
	static const WaveBank& get() {
		static const WaveBank bank;
		return bank;
	}
};

}  // namespace brume
