#pragma once
// The headphones made flat: a list of filters measured for a model, as Equalizer APO and AutoEq write it
// (ParametricEQ.txt), put on what the card plays and on nothing that is recorded. Free of Rack.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace appeng {

struct PhonesCurve {
	enum Kind : int { PEAK, LOW, HIGH };
	struct Filter { int kind; float hz, db, q; };
	static constexpr int kMax = 24;
	float preamp = 0.f;  // dB
	std::vector<Filter> f;
	std::string name, text;

	/// "Filter 1: ON PK Fc 105 Hz Gain -2.3 dB Q 0.70". Null: nothing in it that is known.
	static std::unique_ptr<PhonesCurve> read(const std::string& text) {
		std::unique_ptr<PhonesCurve> c(new PhonesCurve);
		auto number = [](const std::string& l, const char* after, float& v) {
			const size_t k = l.find(after);
			if (k == std::string::npos) return false;
			const char* from = l.c_str() + k + std::strlen(after);
			char* end = nullptr;
			const double x = std::strtod(from, &end);
			if (end == from || !std::isfinite(x)) return false;
			return v = float(x), true;
		};
		for (size_t at = 0; at < text.size();) {
			const size_t end = std::min(text.find('\n', at), text.size());
			const std::string l = text.substr(at, end - at);
			at = end + 1;
			if (l.find("Preamp:") != std::string::npos) number(l, "Preamp:", c->preamp);
			else if (l.find("Filter") != std::string::npos && l.find(" ON ") != std::string::npos && c->f.size() < size_t(kMax)) {
				Filter x{PEAK, 0.f, 0.f, 0.7071f};
				if (l.find(" LS") != std::string::npos) x.kind = LOW;
				else if (l.find(" HS") != std::string::npos) x.kind = HIGH;
				else if (l.find(" PK") == std::string::npos && l.find(" PEQ") == std::string::npos) continue;
				if (!number(l, " Fc", x.hz) || !number(l, " Gain", x.db)) continue;
				number(l, " Q", x.q);
				if (x.hz < 5.f || x.hz > 24000.f || x.q < 0.05f || std::fabs(x.db) > 30.f) continue;
				c->f.push_back(x);
			}
		}
		if (c->f.empty()) return nullptr;
		c->preamp = std::fmin(0.f, std::fmax(-40.f, c->preamp));
		c->text = text;
		return c;
	}
};

/// UI thread: set(). Audio thread: run().
struct PhonesEq {
	std::atomic<int> where{-1};  // 0 the main outputs, 1 those of the headphones, 2 both, -1 off
	/// Null: flat again. A curve replaced stays: the audio thread may still read it.
	void set(std::unique_ptr<PhonesCurve> c) {
		const PhonesCurve* p = c.get();
		if (c) kept_.push_back(std::move(c));
		now_.store(p, std::memory_order_release);
	}
	const PhonesCurve* curve() const { return now_.load(std::memory_order_acquire); }
	void run(float* l, float* r, int n, int out, float sr) {
		const PhonesCurve* c = curve();
		Side& s = side_[out];
		if (c != s.of || sr != s.sr) work(s, c, sr);
		const float to = c && (where.load(std::memory_order_relaxed) == 2 || where.load(std::memory_order_relaxed) == out) ? 1.f : 0.f;
		if (!s.n || (to == 0.f && s.on < 1e-4f)) {
			s.on = 0.f;
			return;
		}
		const float slide = std::fmin(1.f, 120.f / sr);
		for (int i = 0; i < n; i++) {
			s.on += slide * (to - s.on);
			float* x[2] = {l + i, r + i};
			for (int e = 0; e < 2; e++) {
				double y = std::isfinite(*x[e]) ? double(*x[e]) * s.gain : 0.0;
				for (int k = 0; k < s.n; k++) {
					Bi& b = s.b[k];
					const double o = b.b0 * y + b.z[e][0];
					b.z[e][0] = b.b1 * y - b.a1 * o + b.z[e][1];
					b.z[e][1] = b.b2 * y - b.a2 * o;
					y = o;
				}
				*x[e] += s.on * (float(y) - *x[e]);
			}
		}
	}

private:
	struct Bi { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {}; };
	struct Side {
		const PhonesCurve* of = nullptr;
		float sr = 0.f, on = 0.f, gain = 1.f;
		int n = 0;
		Bi b[PhonesCurve::kMax];
	};
	/// R. Bristow-Johnson's filters, as Equalizer APO works them out.
	static void work(Side& s, const PhonesCurve* c, float sr) {
		if (c && c != s.of) s.on = 0.f;
		s.of = c, s.sr = sr;
		if (!c) return;  // it goes out on the filters it had
		s.n = 0, s.gain = std::pow(10.f, c->preamp / 20.f);
		for (const PhonesCurve::Filter& f : c->f) {
			if (f.hz > 0.47f * sr) continue;
			const double w = 6.283185307179586 * f.hz / sr, cs = std::cos(w), al = std::sin(w) / (2.0 * f.q), A = std::pow(10.0, f.db / 40.0), r = 2.0 * std::sqrt(A) * al;
			Bi b;
			double a0;
			if (f.kind == PhonesCurve::PEAK) {
				a0 = 1 + al / A;
				b.b0 = 1 + al * A, b.b1 = -2 * cs, b.b2 = 1 - al * A, b.a1 = -2 * cs, b.a2 = 1 - al / A;
			}
			else {
				const double m = f.kind == PhonesCurve::LOW ? 1.0 : -1.0;
				a0 = (A + 1) + m * (A - 1) * cs + r;
				b.b0 = A * ((A + 1) - m * (A - 1) * cs + r), b.b1 = m * 2 * A * ((A - 1) - m * (A + 1) * cs), b.b2 = A * ((A + 1) - m * (A - 1) * cs - r);
				b.a1 = -m * 2 * ((A - 1) + m * (A + 1) * cs), b.a2 = (A + 1) + m * (A - 1) * cs - r;
			}
			b.b0 /= a0, b.b1 /= a0, b.b2 /= a0, b.a1 /= a0, b.a2 /= a0;
			s.b[s.n++] = b;
		}
	}
	std::vector<std::unique_ptr<PhonesCurve>> kept_;
	std::atomic<const PhonesCurve*> now_{nullptr};
	Side side_[2];
};

/// How alike the two sides are, over a third of a second: +1 the same, 0 nothing in common, below 0 the mix
/// loses sound in mono. Audio thread: run(); read anywhere.
struct SideMeter {
	std::atomic<float> alike{1.f}, loss{0.f};  // loss: dB that mono takes away
	void run(const float* l, const float* r, int n, float sr) {
		double a = 0, b = 0, c = 0;
		for (int i = 0; i < n; i++) a += double(l[i]) * l[i], b += double(r[i]) * r[i], c += double(l[i]) * r[i];
		if (!std::isfinite(a + b + c)) return;
		const double k = std::exp(-double(n) / (0.33 * sr));
		ll_ = k * ll_ + a, rr_ = k * rr_ + b, lr_ = k * lr_ + c;
		const double e = ll_ + rr_;
		if (e < 1e-4 * sr) return alike.store(1.f, std::memory_order_relaxed), loss.store(0.f, std::memory_order_relaxed);
		alike.store(ll_ < 1e-3 * e || rr_ < 1e-3 * e ? 0.f : float(lr_ / std::sqrt(ll_ * rr_)), std::memory_order_relaxed);
		// The two speakers together against the two sides summed into both.
		loss.store(float(10.0 * std::log10(std::fmax(1e-4, 0.5 * (e + 2.0 * lr_) / e))), std::memory_order_relaxed);
	}

private:
	double ll_ = 0, rr_ = 0, lr_ = 0;
};

}  // namespace appeng
