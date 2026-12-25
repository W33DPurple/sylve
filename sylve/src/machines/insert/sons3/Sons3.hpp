#pragma once
// (2026-11-17, lot SONS3, agent effets) The Sound Design family of the insert
// (core/Insert.hpp), appended after the Downtempo:
//   CONV REV   the convolution reverb (ConvReverb.hpp): fourteen generated
//              spaces and the player's own files, 5.5 s at 48 kHz at most;
//   MB DRIVE   a distortion in three bands, the bass mono (MultiDrive.hpp);
//   SPECTRAL   freeze, blur, shift of the spectrum (Spectral.hpp);
//   KEY RES    six resonators tuned to Core's key (KeyRes.hpp);
//   GRAINS     the sound resampled live into grains (Grains.hpp).
// Each is made on the UI thread the first time it is wanted (as the Space
// Echo, the house's Big, BOUNCE and REVERSE are) and kept until the insert
// goes. One object here holds the five: core::Insert calls it with the
// effect's place in the family (S3_CONV ...), so that the insert names them
// in a few lines only. Free of <rack.hpp>.
#include "ConvReverb.hpp"
#include "Grains.hpp"
#include "KeyRes.hpp"
#include "MultiDrive.hpp"
#include "Spectral.hpp"

#include <atomic>

namespace sons3 {

enum InsertPlace { S3_CONV, S3_MBDRIVE, S3_SPECTRAL, S3_KEYRES, S3_GRAINS, kS3Fx };

/// The insert's convolution: a capacity of 2^18 samples (8 MB with its response).
struct ConvInsert : ConvReverb {
	ConvInsert() : ConvReverb(kInsertCap) {}
};

/// Made on the UI thread when first wanted, handed to the audio thread.
template <class T>
struct Lazy {
	T* audio = nullptr;
	std::atomic<T*> ready{nullptr};
	std::atomic<bool> wanted{false};
	Lazy() = default;
	Lazy(const Lazy&) = delete;
	Lazy& operator=(const Lazy&) = delete;
	~Lazy() { delete ready.load(std::memory_order_acquire); }
	void service(bool want, float rate) {
		if (ready.load(std::memory_order_acquire) || (!want && !wanted.load(std::memory_order_relaxed)))
			return;
		T* t = new T;
		t->setSampleRate(rate);
		ready.store(t, std::memory_order_release);
	}
	bool take() {
		if (!audio)
			audio = ready.load(std::memory_order_acquire);
		if (!audio)
			wanted.store(true, std::memory_order_relaxed);
		return audio != nullptr;
	}
};

struct InsertFx {
	Lazy<ConvInsert> conv;
	Lazy<MultiDrive> drive;
	Lazy<Spectral> spectral;
	Lazy<KeyRes> keyres;
	Lazy<Grains> grains;

	/// UI thread, each frame: `chosen` / `asked` the places wanted (-1 none).
	void serviceUi(int chosen, int asked, float sr) {
		conv.service(chosen == S3_CONV || asked == S3_CONV, sr);
		drive.service(chosen == S3_MBDRIVE || asked == S3_MBDRIVE, sr);
		spectral.service(chosen == S3_SPECTRAL || asked == S3_SPECTRAL, sr);
		keyres.service(chosen == S3_KEYRES || asked == S3_KEYRES, sr);
		grains.service(chosen == S3_GRAINS || asked == S3_GRAINS, sr);
		if (ConvInsert* c = conv.ready.load(std::memory_order_acquire))
			c->serviceUi();  // its responses, built on their own thread
	}
	bool ready(int p) {
		switch (p) {
			case S3_CONV: return conv.take();
			case S3_MBDRIVE: return drive.take();
			case S3_SPECTRAL: return spectral.take();
			case S3_KEYRES: return keyres.take();
			case S3_GRAINS: return grains.take();
			default: return true;
		}
	}
	/// The audio thread's rate change (nothing allocated for the convolution;
	/// the others as the house's Big).
	void setSampleRate(float sr) {
		if (conv.audio)
			conv.audio->setSampleRate(sr);
		if (drive.audio)
			drive.audio->setSampleRate(sr);
		if (spectral.audio)
			spectral.audio->setSampleRate(sr);
		if (keyres.audio)
			keyres.audio->setSampleRate(sr);
		if (grains.audio)
			grains.audio->setSampleRate(sr);
	}
	/// Silence: every tail of place `p` forgotten (-1: of the five).
	void reset(int p) {
		if ((p == S3_CONV || p < 0) && conv.audio)
			conv.audio->reset();
		if ((p == S3_MBDRIVE || p < 0) && drive.audio)
			drive.audio->reset();
		if ((p == S3_SPECTRAL || p < 0) && spectral.audio)
			spectral.audio->reset();
		if ((p == S3_KEYRES || p < 0) && keyres.audio)
			keyres.audio->reset();
		if ((p == S3_GRAINS || p < 0) && grains.audio)
			grains.audio->reset();
	}
	/// Samples the dry side of MIX waits (the half-band of MB DRIVE; the
	/// others' delay is the effect itself: 0).
	static int latency(int p, float sr) {
		(void)sr;
		return p == S3_MBDRIVE ? 2 : 0;
	}
	/// Place `p` on (l, r) in place; `q` its settings; `beats` Core's clock;
	/// `root`, `mood` Core's key.
	void process(int p, float& l, float& r, const float* q, bool mono, double beats, int root, int mood) {
		switch (p) {
			case S3_CONV:
				if (conv.audio) {
					float a = l, b = r;
					conv.audio->process(a, b, q, l, r);
				}
				break;
			case S3_MBDRIVE:
				if (drive.audio)
					drive.audio->process(l, r, q, mono);
				break;
			case S3_SPECTRAL:
				if (spectral.audio)
					spectral.audio->process(l, r, q);
				break;
			case S3_KEYRES:
				if (keyres.audio)
					keyres.audio->process(l, r, q, root, mood);
				break;
			case S3_GRAINS:
				if (grains.audio)
					grains.audio->process(l, r, q, beats);
				break;
			default: break;
		}
	}
};

}  // namespace sons3
