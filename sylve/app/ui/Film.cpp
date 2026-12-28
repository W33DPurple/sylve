// A film: the song and the image of LUCIOLE in an MP4 (H.264, AAC). The window draws the images one by one
// (core::ImageTap), the graphics card turns them (Nv12.hpp), and a thread of its own writes them with the sound,
// read from the WAV as the recorder writes it. Windows: its own encoders, the graphics card's when it has one.
// Linux, macOS: ffmpeg, when it is installed.
#include "Nv12.hpp"
#include "Shell.hpp"
#include "../engine/SoundFile.hpp"
#include "../../src/core/ImageTap.hpp"
#include <rack.hpp>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#endif
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

using namespace rack;

namespace shell {
namespace {

/// The WAV of the recorder (44 bytes, then 24 bits or 32 float, two channels), read while it grows.
struct Growing {
	FILE* f = nullptr;
	int frame = 6;  // bytes
	int64_t at = 0;  // frames read
	~Growing() {
		if (f) std::fclose(f);
	}
	bool open(const std::string& path) {
		f = appeng::sound::openRead(path);
		return f != nullptr;
	}
	/// Up to `most` frames, left and right.
	int read(float* out, int most) {
		bytes.resize(size_t(most) * size_t(frame));
		appeng::sound::seek64(f, 44 + at * frame, SEEK_SET);
		const int n = int(std::fread(bytes.data(), 1, bytes.size(), f) / size_t(frame));
		const uint8_t* p = bytes.data();
		for (int k = 0; k < 2 * n; k++, p += frame / 2) {
			if (frame == 8) std::memcpy(&out[k], p, 4);
			else out[k] = float(int32_t(uint32_t(p[0]) << 8 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 24)) / 2147483648.f;
		}
		at += n;
		return n;
	}

private:
	std::vector<uint8_t> bytes;
};

/// What writes the file: open(), then images in their order and the sound beside, then close(). Each: "" or why not.
struct Writer {
	int w = 0, h = 0, fps = 60, rate = 48000;  // rate: of the sound given
	virtual ~Writer() {}
	virtual std::string open(const std::string& path) = 0;
	virtual std::string image(const uint8_t* nv12, int64_t n) = 0;
	virtual std::string sound(const int16_t* lr, int frames, int64_t at) = 0;
	virtual std::string close(const std::string& wav) = 0;
};

#ifdef _WIN32

/// Media Foundation, asked for by name as in confluence/Decode.cpp: a Windows without it says so instead of not starting.
struct Mp4 : Writer {
	typedef HRESULT(WINAPI* Startup)(ULONG, DWORD);
	typedef HRESULT(WINAPI* Shutdown)();
	typedef HRESULT(WINAPI* MakeType)(IMFMediaType**);
	typedef HRESULT(WINAPI* MakeAttributes)(IMFAttributes**, UINT32);
	typedef HRESULT(WINAPI* MakeSample)(IMFSample**);
	typedef HRESULT(WINAPI* MakeBuffer)(DWORD, IMFMediaBuffer**);
	typedef HRESULT(WINAPI* MakeWriter)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**);
	Shutdown shutdown = nullptr;
	MakeType makeType = nullptr;
	MakeAttributes makeAttributes = nullptr;
	MakeSample makeSample = nullptr;
	MakeBuffer makeBuffer = nullptr;
	MakeWriter makeWriter = nullptr;
	IMFSinkWriter* out = nullptr;
	DWORD video = 0, audio = 0;
	bool com = false, started = false;

	~Mp4() override {
		if (out) out->Release();
		if (started) shutdown();
		if (com) CoUninitialize();
	}
	static std::string why(const char* what, HRESULT r) { return string::f("%s (Windows says %08lX)", what, (unsigned long) r); }
	template <typename F> static bool named(HMODULE m, const char* name, F& f) {
		f = reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name)));
		return f != nullptr;
	}
	std::string open(const std::string& path) override {
		static const HMODULE plat = LoadLibraryW(L"mfplat.dll"), rw = LoadLibraryW(L"mfreadwrite.dll");
		Startup startup = nullptr;
		if (!plat || !rw || !named(plat, "MFStartup", startup) || !named(plat, "MFShutdown", shutdown) || !named(plat, "MFCreateMediaType", makeType) || !named(plat, "MFCreateAttributes", makeAttributes)
		    || !named(plat, "MFCreateSample", makeSample) || !named(plat, "MFCreateMemoryBuffer", makeBuffer) || !named(rw, "MFCreateSinkWriterFromURL", makeWriter))
			return "This Windows cannot write a film (it lacks the Media Feature Pack)";
		com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
		HRESULT r = startup(MF_VERSION, MFSTARTUP_LITE);
		if (FAILED(r)) return why("This Windows cannot write a film", r);
		started = true;
		std::wstring to = string::UTF8toUTF16(path);
		for (wchar_t& c : to) if (c == L'/') c = L'\\';
		for (int card = 1; card >= 0; card--) {  // the encoder of the graphics card, else Windows' own
			r = begin(to, card != 0);
			if (SUCCEEDED(r)) {
				INFO("Film: %d x %d, %d a second, %s", w, h, fps, card ? "the encoder of the card if there is one" : "the encoder of Windows");
				return "";
			}
			if (out) out->Release(), out = nullptr;
			WARN("Film: %08lX %s", (unsigned long) r, card ? "with the card" : "without");
		}
		return why("The film cannot be written", r);
	}
	HRESULT begin(const std::wstring& to, bool card) {
		IMFAttributes* a = nullptr;
		HRESULT r = makeAttributes(&a, 3);
		if (FAILED(r)) return r;
		a->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, card);
		a->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);  // the sound comes after the images: image() holds them back itself
		a->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4);
		r = makeWriter(to.c_str(), nullptr, a, &out);
		a->Release();
		if (FAILED(r)) return r;
		auto pair = [](UINT32 x, UINT32 y) { return UINT64(x) << 32 | y; };
		auto type = [&](REFGUID major, REFGUID sub, auto&& fill, auto&& use) {
			IMFMediaType* t = nullptr;
			HRESULT q = makeType(&t);
			if (FAILED(q)) return q;
			t->SetGUID(MF_MT_MAJOR_TYPE, major), t->SetGUID(MF_MT_SUBTYPE, sub);
			fill(t), q = use(t);
			t->Release();
			return q;
		};
		auto picture = [&](IMFMediaType* t) {
			t->SetUINT64(MF_MT_FRAME_SIZE, pair(UINT32(w), UINT32(h))), t->SetUINT64(MF_MT_FRAME_RATE, pair(UINT32(fps), 1)), t->SetUINT64(MF_MT_PIXEL_ASPECT_RATIO, pair(1, 1));
			t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
			t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709), t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
			t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709), t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
		};
		r = type(MFMediaType_Video, MFVideoFormat_H264, [&](IMFMediaType* t) {
			picture(t);
			t->SetUINT32(MF_MT_AVG_BITRATE, UINT32(std::max(4e6, double(w) * h * fps * 0.19)));  // 24 Mb/s in 1080p at 60: grain and lines, and YouTube encodes it again
			t->SetUINT32(MF_MT_MPEG2_PROFILE, 100), t->SetUINT32(MF_MT_MAX_KEYFRAME_SPACING, UINT32(2 * fps));  // High
		}, [&](IMFMediaType* t) { return out->AddStream(t, &video); });
		if (FAILED(r)) return r;
		auto pcm = [&](IMFMediaType* t) { t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16), t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, UINT32(rate)), t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); };
		r = type(MFMediaType_Audio, MFAudioFormat_AAC, [&](IMFMediaType* t) { pcm(t), t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000); }, [&](IMFMediaType* t) { return out->AddStream(t, &audio); });
		if (FAILED(r)) return r;
		r = type(MFMediaType_Video, MFVideoFormat_NV12, [&](IMFMediaType* t) { picture(t), t->SetUINT32(MF_MT_DEFAULT_STRIDE, UINT32(w)); }, [&](IMFMediaType* t) { return out->SetInputMediaType(video, t, nullptr); });
		if (FAILED(r)) return r;
		r = type(MFMediaType_Audio, MFAudioFormat_PCM, [&](IMFMediaType* t) {
			pcm(t), t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4), t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, UINT32(rate) * 4), t->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
		}, [&](IMFMediaType* t) { return out->SetInputMediaType(audio, t, nullptr); });
		return FAILED(r) ? r : out->BeginWriting();
	}
	HRESULT write(DWORD stream, const void* p, size_t size, LONGLONG from, LONGLONG to) {
		IMFMediaBuffer* b = nullptr;
		IMFSample* s = nullptr;
		BYTE* q = nullptr;
		HRESULT r = makeBuffer(DWORD(size), &b);
		if (SUCCEEDED(r)) r = b->Lock(&q, nullptr, nullptr);
		if (SUCCEEDED(r)) std::memcpy(q, p, size), b->Unlock(), r = b->SetCurrentLength(DWORD(size));
		if (SUCCEEDED(r)) r = makeSample(&s);
		if (SUCCEEDED(r)) r = s->AddBuffer(b);
		if (SUCCEEDED(r)) r = s->SetSampleTime(from);
		if (SUCCEEDED(r)) r = s->SetSampleDuration(to - from);
		if (SUCCEEDED(r)) r = out->WriteSample(stream, s);
		if (s) s->Release();
		if (b) b->Release();
		return r;
	}
	std::string image(const uint8_t* nv12, int64_t n) override {
		// Forty images on their way at most: an encoder slower than the drawing would fill the memory.
		MF_SINK_WRITER_STATISTICS st{};
		st.cb = sizeof(st);
		for (int k = 0; k < 2000 && SUCCEEDED(out->GetStatistics(video, &st)) && st.qwNumSamplesReceived > st.qwNumSamplesEncoded + 40; k++) Sleep(1);
		auto when = [&](int64_t k) { return LONGLONG(k * 10000000 / fps); };
		const HRESULT r = write(video, nv12, size_t(w) * size_t(h) * 3 / 2, when(n), when(n + 1));
		return SUCCEEDED(r) ? "" : why("The film stopped: an image was refused", r);
	}
	std::string sound(const int16_t* lr, int frames, int64_t at) override {
		auto when = [&](int64_t k) { return LONGLONG(k * 10000000 / rate); };
		const HRESULT r = write(audio, lr, size_t(frames) * 4, when(at), when(at + frames));
		return SUCCEEDED(r) ? "" : why("The film stopped: its sound was refused", r);
	}
	std::string close(const std::string&) override {
		const HRESULT r = out->Finalize();
		return SUCCEEDED(r) ? "" : why("The film could not be closed", r);
	}
};
std::unique_ptr<Writer> makeWriter() { return std::make_unique<Mp4>(); }

#else

/// ffmpeg takes the images, then lays the WAV beside them.
struct Piped : Writer {
	FILE* pipe = nullptr;
	std::string path, bare;
	/// An application opened from the Finder does not know the folders of Homebrew.
	static constexpr const char* kFfmpeg = "export PATH=\"$PATH:/opt/homebrew/bin:/usr/local/bin\"; ffmpeg";
	static std::string quoted(const std::string& s) {
		std::string o = "'";
		for (char c : s) o += c == '\'' ? std::string("'\\''") : std::string(1, c);
		return o + "'";
	}
	~Piped() override {
		if (pipe) pclose(pipe);
		if (!bare.empty()) std::remove(bare.c_str());
	}
	std::string open(const std::string& to) override {
		path = to;
		if (std::system((std::string(kFfmpeg) + " -version > /dev/null 2>&1").c_str()) != 0) return "A film needs ffmpeg here: install it (Linux: your packages; macOS: brew install ffmpeg)";
		bare = to + ".part.mp4";
		pipe = popen(string::f("%s -y -loglevel error -f rawvideo -pix_fmt nv12 -s %dx%d -r %d -colorspace bt709 -color_range tv -i - -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p "
		                       "-colorspace bt709 -color_primaries bt709 -color_trc bt709 ", kFfmpeg, w, h, fps).append(quoted(bare)).c_str(), "w");
		return pipe ? "" : "ffmpeg does not start";
	}
	std::string image(const uint8_t* nv12, int64_t) override {
		const size_t n = size_t(w) * size_t(h) * 3 / 2;
		return std::fwrite(nv12, 1, n, pipe) == n ? "" : "ffmpeg stopped: the film is not written";
	}
	std::string sound(const int16_t*, int, int64_t) override { return ""; }
	std::string close(const std::string& wav) override {
		const bool good = pclose(pipe) == 0;
		pipe = nullptr;
		return good && std::system((std::string(kFfmpeg) + " -y -loglevel error -i " + quoted(bare) + " -i " + quoted(wav) + " -c:v copy -c:a aac -b:a 256k -movflags +faststart " + quoted(path)).c_str()) == 0 ? "" : "ffmpeg could not close the film";
	}
};
std::unique_ptr<Writer> makeWriter() { return std::make_unique<Piped>(); }

#endif

struct Mp4Film : appeng::Film {
	static constexpr size_t kWaiting = 8;  // images, of 3 MB each in 1080p
	typedef std::vector<uint8_t> Image;
	Nv12 card;
	std::thread writer;
	std::mutex lock;
	std::condition_variable turn;
	std::deque<Image> waiting;  // under the lock, with what follows
	std::vector<Image> empty;
	bool whole = false, left = false, open = false, over = false;
	std::string bad;
	std::string wav;
	float rate = 48000.f;
	bool float32 = false;

	~Mp4Film() override { drop(); }

	std::string begin(const std::string& wav_, float rate_) override {
		core::ImageTap& tap = core::ImageTap::get();
		if (tap.views.empty()) return "Add LUCIOLE first: the film is its image";
		wav = wav_, rate = rate_;
		// beside the sound, by the name of the song: no film takes the place of another
		std::string base = system::join(system::getDirectory(wav), system::getStem(wav));
		if (const size_t k = base.rfind("_MASTER"); k != std::string::npos) base = base.substr(0, k);
		path = base + ".mp4";
		for (int k = 2; system::exists(path); k++) path = base + "_" + std::to_string(k) + ".mp4";
		writer = std::thread([this] { run(); });
		std::unique_lock<std::mutex> l(lock);
		turn.wait(l, [&] { return open || over; });
		if (!bad.empty()) return bad;
		tap.film = true;
		return "";
	}
	std::string image(int64_t n) override {
		core::ImageTap& tap = core::ImageTap::get();
		if (tap.views.empty()) return "LUCIOLE is gone: the film is not written";
		const unsigned tex = tap.views.front()->image(w, h, 1.f / float(fps));
		if (!card.ask(tex, w, h)) return "This graphics card does not hand its images over: no film";
		return hand(Nv12::kRing - 1);
	}
	std::string end() override {
		std::string no = hand(0);
		{
			std::lock_guard<std::mutex> l(lock);
			whole = true, left = !no.empty();
		}
		turn.notify_all();
		if (writer.joinable()) writer.join();
		if (no.empty()) no = bad;
		bad = no;
		card.clear();
		core::ImageTap::get().film = false;
		return no;
	}
	void drop() override {
		{
			std::lock_guard<std::mutex> l(lock);
			left = true;
		}
		turn.notify_all();
		const bool ours = writer.joinable() || !bad.empty();
		if (writer.joinable()) writer.join();
		if (card.w) card.clear();
		core::ImageTap::get().film = false;
		if (ours && !path.empty()) system::remove(path), path.clear();
	}

private:
	/// The images the card has turned go to the thread, but the `keep` last.
	std::string hand(int keep) {
		std::string no;
		const bool read = card.take(keep, [&](const uint8_t* p) {
			std::unique_lock<std::mutex> l(lock);
			if (!turn.wait_for(l, std::chrono::seconds(30), [&] { return waiting.size() < kWaiting || over; })) no = "The encoder does not answer: the film is not written";
			if (over || !no.empty()) return;
			Image i;
			if (!empty.empty()) i = std::move(empty.back()), empty.pop_back();
			l.unlock();
			i.assign(p, p + card.bytes());
			l.lock();
			waiting.push_back(std::move(i));
			l.unlock();
			turn.notify_all();
		});
		std::lock_guard<std::mutex> l(lock);
		return !bad.empty() ? bad : !no.empty() ? no : read ? "" : "The graphics card did not give an image back";
	}
	/// The thread: it holds everything of the file.
	void run() {
		const std::string no = write();
		std::lock_guard<std::mutex> l(lock);
		bad = no, over = true;
		turn.notify_all();
	}
	std::string write() {
		const std::unique_ptr<Writer> out = makeWriter();
		out->w = w, out->h = h, out->fps = fps;
		const int given = int(std::lround(rate));
		out->rate = given == 44100 ? 44100 : 48000;  // what the encoder takes
		if (const std::string no = out->open(path); !no.empty()) return no;
		Growing in;
		in.frame = float32 ? 8 : 6;
		if (!in.open(wav)) return "The sound of the film cannot be read back";
		{
			std::lock_guard<std::mutex> l(lock);
			open = true;
		}
		turn.notify_all();
		dsp::SampleRateConverter<2> turner;
		turner.setRates(given, out->rate);
		const int block = 4096;
		std::vector<float> lr(2 * block), other(2 * 4 * block);
		std::vector<int16_t> pcm(2 * 4 * block);
		int64_t sounded = 0, seen = 0;
		auto sound = [&]() -> std::string {  // all there is now
			for (int n; (n = in.read(lr.data(), block)) > 0;) {
				const float* p = lr.data();
				int m = n;
				if (given != out->rate) {
					int from = n, to = 4 * block;
					turner.process(reinterpret_cast<const dsp::Frame<2>*>(lr.data()), &from, reinterpret_cast<dsp::Frame<2>*>(other.data()), &to);
					p = other.data(), m = to;
				}
				for (int k = 0; k < 2 * m; k++) pcm[size_t(k)] = int16_t(std::lround(math::clamp(p[k], -1.f, 1.f) * 32767.f));
				if (m > 0)
					if (const std::string no = out->sound(pcm.data(), m, sounded); !no.empty()) return no;
				sounded += m;
			}
			return "";
		};
		for (;;) {
			Image i;
			{
				std::unique_lock<std::mutex> l(lock);
				turn.wait(l, [&] { return !waiting.empty() || whole || left; });
				if (left) return "";
				if (waiting.empty()) break;
				i = std::move(waiting.front()), waiting.pop_front();
			}
			turn.notify_all();
			if (const std::string no = out->image(i.data(), seen++); !no.empty()) return no;
			{
				std::lock_guard<std::mutex> l(lock);
				empty.push_back(std::move(i));
			}
			if (seen % 15 == 0)
				if (const std::string no = sound(); !no.empty()) return no;
		}
		if (const std::string no = sound(); !no.empty()) return no;
		return out->close(wav);
	}
};

}  // namespace

std::shared_ptr<appeng::Film> makeFilm(int w, int h, bool float32) {
	auto f = std::make_shared<Mp4Film>();
	f->w = w & ~3, f->h = h & ~3, f->float32 = float32;
	return f;
}

}  // namespace shell
