// app: the engine that plays by blocks (included by Engine.cpp, inside rack::engine).
//
// A quantum = n samples (32) of every module, each one n samples in a row on
// one thread, all modules in parallel, one rendezvous at the end. What passes
// between modules (cables, qt::Timed cells) is one quantum late, sample
// accurate, the same whatever the threads. Rack's own engine meets at every
// sample: 48000 rendezvous a second in place of 1500, and each module's code
// and state leave the caches between two samples.

#ifdef _WIN32
static inline uint64_t tsc() { return __rdtsc(); }
static double tscPerSecond() {
	static const double hz = [] {
		LARGE_INTEGER f, a, b;
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&a);
		uint64_t t0 = tsc();
		do QueryPerformanceCounter(&b);
		while (b.QuadPart - a.QuadPart < f.QuadPart / 50);
		return double(tsc() - t0) * f.QuadPart / double(b.QuadPart - a.QuadPart);
	}();
	return hz;
}
#else
using unixsys::tsc;
using unixsys::tscPerSecond;
#endif

void Core::add(Module* m) {
	auto* s = new appeng::Slot;
	s->module = m;
	s->who = nextWho++;
	if (appeng::tapHook().of)
		s->tap = appeng::tapHook().of(m);
	s->stereo = m->outputs.size() >= 2;
	bySlot[m] = s;
	order.push_back(s);
}
void Core::remove(Module* m) {
	auto it = bySlot.find(m);
	if (it == bySlot.end())
		return;
	order.erase(std::find(order.begin(), order.end(), it->second));
	delete it->second;
	bySlot.erase(it);
}
void Core::wire(const std::vector<Cable*>& cables) {
	for (auto& s : bySlot)
		s.second->ins.clear(), s.second->outs.clear();
	for (auto* c : cin) delete c;
	for (auto* c : cout) delete c;
	cin.clear(), cout.clear();
	std::map<Output*, appeng::CableOut*> outOf;
	std::map<Input*, appeng::CableIn*> inOf;
	for (Cable* c : cables) {
		Output* o = &c->outputModule->outputs[c->outputId];
		Input* i = &c->inputModule->inputs[c->inputId];
		appeng::CableOut*& co = outOf[o];
		if (!co) {
			co = new appeng::CableOut();
			co->port = o;
			for (auto& ch : co->ch) ch = o->channels;
			cout.push_back(co);
			bySlot[c->outputModule]->outs.push_back(co);
		}
		appeng::CableIn*& ci = inOf[i];
		if (!ci) {
			ci = new appeng::CableIn();
			ci->port = i;
			for (auto& ch : ci->ch) ch = 1;
			cin.push_back(ci);
			bySlot[c->inputModule]->ins.push_back(ci);
		}
		ci->from.push_back(co);
	}
}

/// One module, n samples.
static void playModule(Core& c, appeng::Slot& s, qt::Now& now) {
	Module* m = s.module;
	Module::ProcessArgs a = c.args;
	now.who = s.who;
	const uint64_t t0 = tsc();
	const int n = c.n;
	const bool cables = !s.ins.empty() || !s.outs.empty();
	const int outs = std::min<int>(2, m->outputs.size());
	bool fed = false;
	appeng::Frozen* ice = s.tap ? s.frozen.load(std::memory_order_acquire) : nullptr;
	for (int f = 0; f < c.feedCount; f++)
		fed |= c.feeds[f].m == m;
	for (int k = 0; k < n; k++, a.frame++) {
		now.offset = k;
		if (cables)
			for (appeng::CableIn* i : s.ins) {
				Input* p = i->port;
				const int ch = i->ch[k], was = p->channels;
				for (int x = 0; x < ch; x++) p->voltages[x] = i->v[k][x];
				for (int x = ch; x < was; x++) p->voltages[x] = 0.f;
				p->channels = ch;
			}
		if (fed)
			for (int f = 0; f < c.feedCount; f++) {
				const appeng::Feed& fd = c.feeds[f];
				if (fd.m != m || fd.port >= int(m->inputs.size())) continue;
				Input& p = m->inputs[fd.port];
				p.channels = 1;
				p.voltages[0] = fd.data ? fd.data[k * fd.stride] : 0.f;
			}
		if (ice && ice->before(s.tap, a.frame, s.outL[k], s.outR[k])) {
			if (outs > 0) m->outputs[0].voltages[0] = s.outL[k];
			if (outs > 1) m->outputs[1].voltages[0] = s.outR[k];
		}
		else {
		// Off: its tap keeps its last sample (a constant in the tracks recorded and on its meter), and so
		// do its outputs without a cable (Port::setChannels leaves them): zero, then what its input lets
		// through (ORAGE).
		const bool off = m->isBypassed();
		if (off) {
			s.outL[k] = s.outR[k] = 0.f;
			for (int o = 0; o < outs; o++) m->outputs[o].voltages[0] = 0.f;
		}
		m->doProcess(a);
		if (off || !s.tap || !appeng::tapHook().read(s.tap, a.frame, s.outL[k], s.outR[k])) {
			if (outs > 0) s.outL[k] = m->outputs[0].voltages[0];
			if (outs > 1) s.outR[k] = m->outputs[1].voltages[0];
		}
		if (ice) ice->after(s.tap, a.frame, s.outL[k], s.outR[k]);
		}
		if (s.extra[0] >= 0) s.exL[k] = m->outputs[s.extra[0]].voltages[0];
		if (s.extra[1] >= 0) s.exR[k] = m->outputs[s.extra[1]].voltages[0];
		if (cables)
			for (appeng::CableOut* o : s.outs) {
				const int ch = o->port->channels;
				o->ch[k] = ch;
				for (int x = 0; x < ch; x++) {
					const float v = o->port->voltages[x];
					o->v[k][x] = std::isfinite(v) ? v : 0.f;
				}
			}
	}
	const double sec = double(tsc() - t0) / tscPerSecond();
	const double share = sec / (n * c.args.sampleTime);
	s.blockTop = std::max(s.blockTop, sec);
	s.cost += 0.02 * (share - s.cost);
	s.worst = std::max(share, s.worst * 0.9993);
	s.load.store(float(s.cost), std::memory_order_relaxed);
	s.loadPeak.store(float(s.worst), std::memory_order_relaxed);
	float pl = 0.f, pr = 0.f;
	for (int k = 0; k < n; k++) {
		pl = std::max(pl, std::fabs(s.outL[k]));
		pr = std::max(pr, std::fabs(outs > 1 ? s.outR[k] : s.outL[k]));
	}
	s.fallL = std::max(pl, s.fallL * 0.997f), s.fallR = std::max(pr, s.fallR * 0.997f);
	s.peakL.store(s.fallL, std::memory_order_relaxed), s.peakR.store(s.fallR, std::memory_order_relaxed);
}

/// A ticket taken belongs to its quantum: that quantum cannot end before the
/// module is played, so a thread that wakes late joins the one in progress, and
/// nobody ever waits for a thread that has nothing to play.
void Core::work(int thread) {
	qt::Now& now = nows[thread];
	while (true) {
		const uint64_t t = ticket.fetch_add(1, std::memory_order_acq_rel);
		// The low half counts up to 2^31: a ticket of an ended quantum says so by itself.
		if (uint32_t(t) >= 0x80000000u)
			break;
		const uint32_t i = uint32_t(t) - (0x80000000u - uint32_t(count_.load(std::memory_order_acquire)));
		now.epoch = uint32_t(t >> 32);
		now.n = n;
		playModule(*this, *order[i], now);
		now.who = 0;
		left.fetch_sub(1, std::memory_order_acq_rel);
	}
}

#ifdef _WIN32
/// Real-time class of the audio threads, one fast core each (a preference:
/// Windows may still move the thread when the core is taken).
static void audioThread(int id) {
	system::resetFpuFlags();
	DWORD task = 0;
	if (HANDLE h = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task))
		AvSetMmThreadPriority(h, AVRT_PRIORITY_HIGH);
	THREAD_POWER_THROTTLING_STATE pt{};
	pt.Version = THREAD_POWER_THROTTLING_CURRENT_VERSION;
	pt.ControlMask = THREAD_POWER_THROTTLING_EXECUTION_SPEED;
	SetThreadInformation(GetCurrentThread(), ThreadPowerThrottling, &pt, sizeof(pt));
	std::vector<ULONG> sets = appeng::fastCpuSets();
	if (id > 0 && !sets.empty()) {
		// The first fast core is left to the callback's thread and to Windows' own work.
		ULONG s = sets[id % sets.size()];
		SetThreadSelectedCpuSets(GetCurrentThread(), &s, 1);
	}
	else if (!sets.empty())
		SetThreadSelectedCpuSets(GetCurrentThread(), sets.data(), sets.size());
}
#else
/// Real-time class of the audio threads. No core of their own: Linux only knows how to tie a thread to it, and a
/// thread tied waits when the core is taken; macOS goes by the class alone.
static void audioThread(int id) {
	system::resetFpuFlags();
	static std::atomic<bool> said{false};
	if (!unixsys::realTime(id) && !said.exchange(true))
		INFO("Audio: no real-time priority for the threads (BUILDING.md, Linux: rtprio)");
}
#endif

void Core::stop() {
	quit.store(true);
	gen.fetch_add(1);
#ifdef _WIN32
	WakeByAddressAll(&gen);
#else
	unixsys::wakeAll(gen);
#endif
	for (auto& t : threads)
		t.join();
	threads.clear();
	quit.store(false);
	threadCount = 0;
}

void Core::launch(int count, Context* ctx) {
	count = math::clamp(count, 1, kMaxThreads);
	if (count == threadCount)
		return;
	stop();
	threadCount = count;
	for (int i = 0; i < count; i++)
		nows[i].dirty.reserve(4096);  // no allocation while it plays
	const uint32_t g0 = gen.load();
	for (int id = 1; id < count; id++)
		threads.emplace_back([this, id, ctx, g0] {
			contextSet(ctx);
			system::setThreadName(string::f("Audio %d", id));
			audioThread(id);
			qt::setNow(&nows[id]);
			uint32_t seen = g0;
			while (true) {
				int spins = 0;
				while (gen.load(std::memory_order_acquire) == seen) {
					if (hot.load(std::memory_order_relaxed) && ++spins < 20000) {
						_mm_pause();
						continue;
					}
					sleeping.fetch_add(1, std::memory_order_seq_cst);
					if (gen.load(std::memory_order_seq_cst) == seen)
#ifdef _WIN32
						WaitOnAddress(&gen, &seen, sizeof(seen), INFINITE);
#else
						unixsys::sleepOn(gen, seen);
#endif
					sleeping.fetch_sub(1, std::memory_order_seq_cst);
				}
				seen = gen.load(std::memory_order_acquire);
				if (quit.load())
					break;
				work(id);
			}
			qt::setNow(nullptr);
		});
}

/// All the modules, one quantum; then, alone: what they said to each other, the cables, the listener.
void Core::quantum(Engine* e) {
	left.store(int(order.size()), std::memory_order_relaxed);
	count_.store(int(order.size()), std::memory_order_relaxed);
	ticket.store((uint64_t(epoch) << 32) | (0x80000000u - uint32_t(order.size())), std::memory_order_release);
	gen.fetch_add(1, std::memory_order_seq_cst);
	if (threadCount > 1 && sleeping.load(std::memory_order_seq_cst) > 0)
#ifdef _WIN32
		WakeByAddressAll(&gen);
#else
		unixsys::wakeAll(gen);
#endif
	qt::Now* outer = qt::now();
	qt::setNow(&nows[0]);
	work(0);
	qt::setNow(outer);
	const uint64_t w0 = tsc();
	while (left.load(std::memory_order_acquire) > 0)
		_mm_pause();
	waited += tsc() - w0;

	for (int t = 0; t < threadCount; t++) {
		for (qt::CellBase* c : nows[t].dirty)
			c->commit();
		nows[t].dirty.clear();
	}
	qt::settlePosted();
	epoch++;
	for (appeng::CableIn* i : cin) {
		if (i->from.size() == 1) {
			appeng::CableOut* o = i->from[0];
			for (int k = 0; k < n; k++) {
				i->ch[k] = o->ch[k];
				std::copy(o->v[k], o->v[k] + o->ch[k], i->v[k]);
			}
			continue;
		}
		for (int k = 0; k < n; k++) {  // several cables: their sum, a mono one to every channel
			int ch = 0;
			for (auto* o : i->from) ch = std::max<int>(ch, o->ch[k]);
			std::fill(i->v[k], i->v[k] + ch, 0.f);
			i->ch[k] = ch;
			for (auto* o : i->from)
				for (int x = 0; x < (o->ch[k] == 1 ? ch : o->ch[k]); x++)
					i->v[k][x] += o->v[k][o->ch[k] == 1 ? 0 : x];
		}
	}
	for (appeng::Slot* s : order)
		for (Module::Expander* x : {&s->module->leftExpander, &s->module->rightExpander})
			if (x->messageFlipRequested) {
				std::swap(x->producerMessage, x->consumerMessage);
				x->messageFlipRequested = false;
			}
	if (--sortIn <= 0) {  // the heaviest first: the threads end together
		sortIn = 256;
		std::sort(order.begin(), order.end(), [](const appeng::Slot* a, const appeng::Slot* b) { return a->cost > b->cost; });
	}
}


/// A param turned with the mouse, glided at each quantum.
static void smoothParam(Engine::Internal* in, int n) {
	Module* m = in->smoothModule;
	if (!m)
		return;
	Param* p = &m->params[in->smoothParamId];
	const float value = p->value, k = 1.f - std::exp(-60.f * in->sampleTime * n);
	const float nv = value + (in->smoothValue - value) * k;
	if (value == nv || std::fabs(in->smoothValue - nv) < 1e-6f * std::max(1.f, std::fabs(in->smoothValue))) {
		p->setValue(in->smoothValue);
		in->smoothModule = NULL;
		in->smoothParamId = 0;
	}
	else
		p->setValue(nv);
}

} // namespace engine
} // namespace rack

namespace appeng {
using namespace rack;
using namespace rack::engine;

Settings& settings() { static Settings s; return s; }
LateLog& lateLog() { static LateLog l; return l; }
TapHook& tapHook() { static TapHook t; return t; }
Meter& meter() { static Meter m; return m; }
Engine* gEngine = nullptr;

void setFeeds(const Feed* f, int count) {
	rack::engine::Core& c = gEngine->internal->core;
	c.feedCount = std::min(count, 16);
	std::copy(f, f + c.feedCount, c.feeds);
}
Slot* slotOf(Module* m) {
	auto& map = gEngine->internal->core.bySlot;
	auto it = map.find(m);
	return it == map.end() ? nullptr : it->second;
}
void setListener(Listener* l) {
	std::lock_guard<SharedMutex> lock(gEngine->internal->mutex);
	gEngine->internal->core.listener = l;
}

void render(Engine* e, int frames, Module* m, const Out& to) {
	Engine::Internal* in = e->internal;
	std::lock_guard<std::mutex> stepLock(in->blockMutex);
	SharedLock<SharedMutex> lock(in->mutex);
	rack::engine::Core& c = in->core;
	const uint64_t t0 = tsc();
#ifdef _WIN32
	const uint32_t fp = _mm_getcsr();
#else
	const uint32_t fp = system::getFpuFlags();
#endif
	static thread_local bool raised = false;
	if (!raised) {
		raised = true;
		audioThread(0);
	}
	system::resetFpuFlags();
	c.waited = 0;
	in->blockFrame = in->frame;
	in->blockTime = system::getTime();
	in->blockFrames = frames;
	for (Module* mod : in->modules) {
		Engine_updateExpander_NoLock(e, mod, 0);
		Engine_updateExpander_NoLock(e, mod, 1);
	}
	const int want = settings().threads.load(std::memory_order_relaxed);
	c.launch(std::min<int>(want > 0 ? want : autoThreads(), std::max<size_t>(1, in->modules.size())), in->context);
	c.hot.store(true, std::memory_order_relaxed);
	int done = 0;
	Slot* out = nullptr;
	if (m) {
		auto it = c.bySlot.find(m);
		out = it == c.bySlot.end() ? nullptr : it->second;
	}
	while (done < frames) {
		if (c.have == 0) {
			int q = settings().quantum.load(std::memory_order_relaxed);
			q = q == 2 ? 2 : q <= 16 ? 16 :  // 2: the bench only, as near to Rack's one sample as the links allow
			    q >= 64 ? 64 : 32;
			if (q != c.n) {  // a new length: the histories of the last quantum are not this one's
				c.epoch++;
				for (CableIn* i : c.cin)
					for (int k = c.n; k < q; k++) {
						i->ch[k] = i->ch[c.n - 1];
						std::copy(i->v[c.n - 1], i->v[c.n - 1] + 16, i->v[k]);
					}
				c.n = q;
			}
			smoothParam(in, c.n);
			c.args.sampleRate = in->sampleRate;
			c.args.sampleTime = in->sampleTime;
			c.args.frame = in->frame;
			c.frame = in->frame;
			for (int f = 0; f < c.feedCount; f++)  // the samples not yet heard, 0 past the block's end
				if (c.feeds[f].data && done + c.n > frames)
					c.feeds[f].data = nullptr;
			c.quantum(e);
			for (int f = 0; f < c.feedCount; f++)
				if (c.feeds[f].data)
					c.feeds[f].data += c.n * c.feeds[f].stride;
			if (c.listener)
				{  // it listens like a module played after the others: Timed cells at each offset of this quantum
					qt::Now* outer = qt::now();
					qt::Now& w = c.nows[0];
					w.who = 0xFFFFFFFFu, w.epoch = c.epoch, w.n = c.n, w.offset = c.n - 1;
					qt::setNow(&w);
					for (Listener* l = c.listener; l; l = l->next)
						w.offset = c.n - 1, l->quantum(c.frame, c.n);
					qt::setNow(outer);
				}
			in->frame += c.n;
			c.have = c.n;
			c.at = 0;
		}
		const int k = std::min(c.have, frames - done);
		auto give = [&](float* dst, const float* src) {
			if (!dst) return;
			for (int i = 0; i < k; i++) dst[done + i] = src ? src[c.at + i] : 0.f;
		};
		give(to.mainL, out ? out->outL : nullptr);
		give(to.mainR, out ? out->outR : nullptr);
		give(to.cueL, out ? out->exL : nullptr);
		give(to.cueR, out ? out->exR : nullptr);
		c.at += k, c.have -= k, done += k;
	}
	c.hot.store(false, std::memory_order_relaxed);
	in->block++;
#ifdef _WIN32
	_mm_setcsr(fp);
#else
	system::setFpuFlags(fp);
#endif

	const double used = double(tsc() - t0) / tscPerSecond() / (frames * in->sampleTime);
	Meter& mt = meter();
	mt.threads.store(c.threadCount, std::memory_order_relaxed);
	if (used > 1.0) {
		mt.late.fetch_add(1, std::memory_order_relaxed);
		LateLog& log = lateLog();
		Late& l = log.l[log.count.load(std::memory_order_relaxed) % 32];
		l = Late();
		const double block = frames * in->sampleTime;
		l.time = system::getTime(), l.used = float(used), l.wait = float(c.waited / tscPerSecond() / block), l.quantum = c.n;
		for (Slot* s : c.order)
			if (s->blockTop / block > l.top) l.top = float(s->blockTop / block), l.module = s->module->id;
		log.count.fetch_add(1, std::memory_order_release);
	}
	for (Slot* s : c.order) s->blockTop = 0.0;
	c.sum += used, c.count++, c.worst = std::max(c.worst, used), c.since += frames * in->sampleTime;
	if (c.since >= 0.5) {
		mt.average.store(float(c.sum / c.count), std::memory_order_relaxed);
		mt.worst.store(float(c.worst), std::memory_order_relaxed);
		in->meterLastAverage = c.sum / c.count;
		in->meterLastMax = c.worst;
		c.sum = c.worst = c.since = 0.0;
		c.count = 0;
	}
}
}  // namespace appeng

namespace rack {
namespace engine {
