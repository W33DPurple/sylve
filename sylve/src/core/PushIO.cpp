#include "PushIO.hpp"

#include <cctype>
#include <chrono>
#include <string>

using namespace push;

PushIO::PushIO() {
	sink_.io = this;
	// -1: never rewrite the channel, pad animations use channels 2..16.
	input.setChannel(-1);
	output.setChannel(-1);
	sender_ = std::thread([this]() { senderLoop(); });
}

PushIO::~PushIO() {
	stop_.store(true, std::memory_order_release);
	if (sender_.joinable())
		sender_.join();
}

void PushIO::Sink::send(const uint8_t* bytes, int size) {
	if (!io || size <= 0 || size > raw::kSysexMax)
		return;
	OutMsg m;
	m.size = static_cast<uint8_t>(size);
	std::memcpy(m.bytes, bytes, static_cast<size_t>(size));
	// Counted before the sender can take it: the count never goes below zero.
	io->outPending_.fetch_add(1, std::memory_order_acq_rel);
	if (!io->outQueue_.push(m)) {
		io->outPending_.fetch_sub(1, std::memory_order_acq_rel);
		io->outDropped_.store(true, std::memory_order_relaxed);
	}
}

// ---------------------------------------------------------------------------
// Sender thread
// ---------------------------------------------------------------------------

void PushIO::senderLoop() {
	system::setThreadName("PushRack MIDI out");
	midi::Message msg;  // no frame: Rack sends it at once, on this thread
	msg.bytes.reserve(128);
	OutMsg m;
	while (!stop_.load(std::memory_order_acquire)) {
		if (!outQueue_.pop(m)) {
			// Nothing to send: the surface is flushed 60 times a second, a
			// millisecond of sleep is not seen on the LEDs.
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			continue;
		}
		msg.bytes.assign(m.bytes, m.bytes + m.size);
		try {
			std::lock_guard<std::mutex> lock(outMutex_);
			if (!modern())
				output.sendMessage(msg);
			else if (!push::allowed(model(), m.bytes, m.size))  // the last door: the closed list
				modernRefused_.fetch_add(1, std::memory_order_relaxed);
			else if (false_) {
				std::vector<uint8_t> answer;
				false_->take(m.bytes, m.size, answer);
				if (!answer.empty()) {
					midi::Message back;
					back.bytes = answer;
					input.onMessage(back);
				}
			}
			else
				output.sendMessage(msg);
		}
		catch (...) {
			// A port that went away under the send: nothing may leave this thread.
		}
		outPending_.fetch_sub(1, std::memory_order_acq_rel);
	}
}

void PushIO::drain(float seconds) {
	int limit = static_cast<int>(seconds * 1000.f);
	for (int ms = 0; ms < limit && outPending_.load(std::memory_order_acquire) > 0; ms++)
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

const char* PushIO::statusText() const {
	if (modern()) {
		static const char* const said[2][4] = {
			{"Push 2: not found", "Push 2: port busy", "Push 2: connected", "Push 2: no answer"},
			{"Push 3: not found", "Push 3: port busy", "Push 3: connected", "Push 3: no answer"}};
		return said[model() == push::PushModel::Push3 ? 1 : 0][static_cast<int>(status()) & 3];
	}
	switch (status()) {
		case Status::NoDevice: return "Push: not found";
		case Status::Busy: return "Push: port busy";
		case Status::Connected: return "Push: connected";
		case Status::Silent: return "Push: no answer";
	}
	return "";
}

// ---------------------------------------------------------------------------
// UI thread
// ---------------------------------------------------------------------------

static bool nameLooksLikeUserPort(const std::string& name, bool isInput) {
	if (name.find("Push") == std::string::npos)
		return false;
	// A Push 2 or 3 has the same name and another language: left alone. The digit stands by itself,
	// ALSA writes "Ableton Push 24:0" for the first one.
	for (const char* other : {"Push 2", "Push 3"})
		if (const size_t at = name.find(other); at != std::string::npos && (at + 6 >= name.size() || !std::isdigit((unsigned char) name[at + 6])))
			return false;
	// Windows: "MIDIIN2 (Ableton Push)" / "MIDIOUT2 (Ableton Push)".  VERIFIED.
	// macOS / Linux: TODO(verify) — Ableton names the pair "... Live Port" and
	// "... User Port".
#ifdef __linux__
	// ALSA, by RtMidi: "Ableton Push:Ableton Push MIDI 2 24:1" when the kernel does not read the name of the port.
	if (name.find("MIDI 2") != std::string::npos)
		return true;
#endif
	const char* hint = isInput ? raw::kUserPortInHint : raw::kUserPortOutHint;
	return name.find(hint) != std::string::npos || name.find("User") != std::string::npos;
}

void PushIO::uiPoll(float dt) {
	pollModern(dt);
	scanTimer_ += dt;
	if (scanTimer_ < kScanInterval)
		return;
	scanTimer_ = 0.f;
	// (2026-11-12, final) A port that stays "open" on a Push that went away is
	// closed and looked for again (push/PushLink.hpp: Rack never says so).
	bool open = portsOpen();
	bool present = open && portsPresent();
	switch (watch_.poll(autoDetect, open, present, silent_.load(std::memory_order_relaxed))) {
		case push::LinkWatch::Act::Reopen:
			closePorts();
			reopens_.fetch_add(1, std::memory_order_relaxed);
			scanAndConnect();
			break;
		case push::LinkWatch::Act::Scan:
			scanAndConnect();
			break;
		case push::LinkWatch::Act::None:
			break;
	}
	if (!autoDetect)
		status_.store(static_cast<int>(portsOpen() ? Status::Connected : Status::NoDevice),
		              std::memory_order_relaxed);
}

void PushIO::closePorts() {
	input.setDeviceId(-1);
	std::lock_guard<std::mutex> lock(outMutex_);
	output.setDeviceId(-1);
	false_.reset();
	pretending_.store(false, std::memory_order_release);
	model_.store(0, std::memory_order_release);
}

bool PushIO::portsPresent() {
	if (pretending_.load(std::memory_order_relaxed))
		return true;
	int in = input.getDeviceId(), out = output.getDeviceId();
	if (in < 0 || out < 0)
		return false;
	// The driver lists its devices again at each call: a Push pulled out is
	// no longer behind its id (the list shrank, or the id names another one).
	if (modern())
		return push::portModel(input.getDeviceName(in).c_str(), true) == model()
			&& push::portModel(output.getDeviceName(out).c_str(), false) == model();
	return nameLooksLikeUserPort(input.getDeviceName(in), true)
		&& nameLooksLikeUserPort(output.getDeviceName(out), false);
}

void PushIO::scanAndConnect() {
	bool inSeen = false, outSeen = false;
	const bool alone = push::pretend().model >= 2;  // the mode without a device looks for no other
	for (int driverId : alone ? std::vector<int>() : midi::getDriverIds()) {
		midi::Driver* drv = midi::getDriver(driverId);
		if (!drv)
			continue;
		if (input.getDeviceId() < 0) {
			for (int id : drv->getInputDeviceIds()) {
				if (!nameLooksLikeUserPort(drv->getInputDeviceName(id), true))
					continue;
				inSeen = true;
				input.setDriverId(driverId);
				input.setDeviceId(id);
				break;
			}
		}
		if (output.getDeviceId() < 0) {
			for (int id : drv->getOutputDeviceIds()) {
				if (!nameLooksLikeUserPort(drv->getOutputDeviceName(id), false))
					continue;
				outSeen = true;
				{
					std::lock_guard<std::mutex> lock(outMutex_);
					output.setDriverId(driverId);
					output.setDeviceId(id);
				}
				break;
			}
		}
	}
	// No Push 1: a Push 2 or 3, when SETTINGS says so.
	if (!inSeen && !outSeen && !portsOpen() && (alone || push::trial23().load(std::memory_order_relaxed)))
		inSeen = scanModern();
	Status s;
	if (portsOpen()) {
		s = Status::Connected;
		// (2026-11-12, final) A new handle: the engine greets the device again
		// and lets go of what was held on the old one.
		if (inSeen || outSeen)
			opens_.fetch_add(1, std::memory_order_release);
	}
	else if (inSeen || outSeen)
		s = Status::Busy;  // name found but open failed (exclusive port held?)
	else
		s = Status::NoDevice;
	status_.store(static_cast<int>(s), std::memory_order_relaxed);
}

/// The ports of a Push 2 or 3, or the one that is not there. True when one was seen.
bool PushIO::scanModern() {
	if (const int m = push::pretend().model; m >= 2) {
		auto f = std::make_unique<push::FalsePush>(static_cast<push::PushModel>(m));
		f->log = std::fopen((push::pretend().folder + "/midi.txt").c_str(), "w");
		std::lock_guard<std::mutex> lock(outMutex_);
		false_ = std::move(f);
		model_.store(m, std::memory_order_release);
		pretending_.store(true, std::memory_order_release);
		return true;
	}
	bool seen = false;
	for (int driverId : midi::getDriverIds()) {
		midi::Driver* drv = midi::getDriver(driverId);
		if (!drv)
			continue;
		for (int in : drv->getInputDeviceIds()) {
			const push::PushModel m = push::portModel(drv->getInputDeviceName(in).c_str(), true);
			if (m == push::PushModel::None)
				continue;
			for (int out : drv->getOutputDeviceIds()) {
				if (push::portModel(drv->getOutputDeviceName(out).c_str(), false) != m)
					continue;
				seen = true;
				{
					// The model first: nothing for a Push 1 may reach these ports.
					std::lock_guard<std::mutex> lock(outMutex_);
					model_.store(static_cast<int>(m), std::memory_order_release);
					output.setDriverId(driverId);
					output.setDeviceId(out);
				}
				input.setDriverId(driverId);
				input.setDeviceId(in);
				if (portsOpen())
					return true;
				closePorts();
			}
		}
	}
	return seen;
}

/// Every image (UI thread): the display's thread follows the link, and SETTINGS off gives the device back.
void PushIO::pollModern(float dt) {
	const bool here = modern() && portsOpen();
	const bool screen = here && screenWanted_.load(std::memory_order_acquire) && !goodbye_.load(std::memory_order_relaxed);
	if (screen && !screen_.running() && !std::strcmp(screen_.text(), "off")) {
		std::unique_ptr<push::UsbPort> port;
		if (pretending_.load(std::memory_order_relaxed))
			port = std::make_unique<push::FalseScreen>(push::pretend().folder);
		else
			port = push::systemUsbPort();
		screen_.start(model(), std::move(port));
	}
	else if (!screen && std::strcmp(screen_.text(), "off"))
		screen_.stop();
	if (!here)
		return;
	const bool wanted = pretending_.load(std::memory_order_relaxed) ? push::pretend().model >= 2 : push::trial23().load(std::memory_order_relaxed) && push::pretend().model < 2;
	if (wanted && !goodbye_.load(std::memory_order_relaxed))
		return;
	if (!goodbye_.exchange(true, std::memory_order_acq_rel)) {
		goodbyeSince_ = 0.f;
		gone_.store(false, std::memory_order_release);
	}
	goodbyeSince_ += dt;
	// The engine turned the lights off, gave the colours back: once all has left, or after five seconds without it.
	if ((gone_.load(std::memory_order_acquire) && outPending_.load(std::memory_order_acquire) <= 0) || goodbyeSince_ > 5.f) {
		closePorts();
		goodbye_.store(false, std::memory_order_release);
		gone_.store(false, std::memory_order_release);
		status_.store(static_cast<int>(Status::NoDevice), std::memory_order_relaxed);
	}
}

std::string PushIO::modernText() const {
	if (!modern())
		return push::trial23().load(std::memory_order_relaxed) ? "none found" : "";
	return std::string(model() == push::PushModel::Push3 ? "Push 3" : "Push 2") + (pretending_.load(std::memory_order_relaxed) ? " (not there)" : "") + ": "
		+ phaseText_.load(std::memory_order_relaxed) + "; display: " + screen_.text()
		+ (modernRefused_.load(std::memory_order_relaxed) ? "; messages refused" : "");
}

void PushIO::pretendMessage(const std::vector<uint8_t>& bytes) {
	std::lock_guard<std::mutex> lock(outMutex_);
	if (!false_ || bytes.empty())
		return;
	false_->write('<', bytes.data(), static_cast<int>(bytes.size()));
	midi::Message m;
	m.bytes = bytes;
	input.onMessage(m);
}

bool PushIO::portsOpen() {
	if (pretending_.load(std::memory_order_acquire))
		return true;
	return input.getDeviceId() >= 0 && output.getDeviceId() >= 0;
}

// ---------------------------------------------------------------------------
// Engine thread
// ---------------------------------------------------------------------------

bool PushIO::handleProtocolEvent(const PushEvent& e) {
	switch (e.type) {
		case PushEvent::Type::InquiryReply:
			alive_ = true;
			silenceTimer_ = 0.f;
			heardPending_ = true;
			return true;
		case PushEvent::Type::ModeEcho:
			// The device only echoes a real mode change. Live mode arriving
			// while we did not ask for it means Live took the surface.
			if (!e.down && keepUserMode && connected_) {
				sendUserMode(true);
				resendAftertouch_.store(true, std::memory_order_relaxed);
			}
			return true;
		default:
			return false;
	}
}

void PushIO::sendSysex(int (*encoder)(uint8_t*, bool), bool arg) {
	uint8_t buf[raw::kSysexMax];
	int n = encoder(buf, arg);
	sink_.send(buf, n);
}

void PushIO::sendUserMode(bool user) {
	sendSysex(&PushSurface::sysexUserMode, user);
}

void PushIO::sendAftertouchMode() {
	sendSysex(&PushSurface::sysexAftertouchMode, polyAftertouch);
}

void PushIO::sendInquiry() {
	uint8_t buf[raw::kSysexMax];
	sink_.send(buf, PushSurface::sysexInquiry(buf));
}

void PushIO::onConnect(PushSurface& surface) {
	sendUserMode(true);
	sendAftertouchMode();
	sendInquiry();
	surface.invalidateAll();
	alive_ = false;
	silenceTimer_ = 0.f;
	heartbeatTimer_ = 0.f;
}

void PushIO::about(push::Line4 role, const char* above, const char* below, uint32_t accent, bool apart) {
	picture_.role = role;
	picture_.apart = apart;
	std::memcpy(picture_.above, above, sizeof(picture_.above));
	std::memcpy(picture_.below, below, sizeof(picture_.below));
	picture_.accent = accent ? accent : push::ScreenState().accent;
}

/// The picture of the display, left to its thread when something in it changed.
void PushIO::showScreen() {
	push::ScreenState s = picture_;
	for (int l = 0; l < kDisplayLines; l++)
		std::memcpy(s.line[l], modern_.line(l), kDisplayWidth);
	s.touched = modern_.touched();
	for (int i = 0; i < kRowButtons; i++) {
		s.aboveLed[i] = modern_.rowLight(true, i);
		s.belowLed[i] = modern_.rowLight(false, i);
	}
	if (modern_.knobSaid()) {
		s.role = push::Line4::Sentence;
		push::writeField(s.line[3], modern_.knobIsSwing() ? "SMALL KNOB: SWING (press it again for the tempo)" : "SMALL KNOB: TEMPO", kDisplayWidth);
	}
	if (s != shown_) {
		shown_ = s;
		screen_.show(s);
	}
}

/// The link of a Push 2 or 3: the same watch as the Push 1, its language in push/Push23.hpp.
void PushIO::processModern(PushSurface& surface, float sampleTime) {
	const bool open = portsOpen();
	if (heardPending_) {
		heardPending_ = false;
		const bool wasLost = link_.lostSaid;
		link_.heard();
		alive_ = true;
		silenceTimer_ = 0.f;
		if (wasLost && open && connected_)
			modern_.start(model());  // back after a silence on the same handle
	}
	const bool silentNow = connected_ && silenceTimer_ >= kSilenceTimeout;
	const push::LinkState::Out lo = link_.step(open, opens_.load(std::memory_order_acquire), silentNow);
	if (lo.lost)
		lostPending_ = true;
	silent_.store(silentNow, std::memory_order_relaxed);
	if (lo.greet) {
		connected_ = true;
		alive_ = false;
		silenceTimer_ = 0.f;
		modern_.start(model());
	}
	else if (!open && connected_) {
		connected_ = false;
		alive_ = false;
		modern_.stop();
	}
	const push::Push23::Phase phase = modern_.phase();
	phaseText_.store(modern_.phaseText(), std::memory_order_relaxed);
	screenWanted_.store(connected_ && !silentNow && !modern_.stranger() && phase >= push::Push23::Phase::Opening && phase <= push::Push23::Phase::Ready, std::memory_order_release);
	if (!connected_)
		return;
	if (goodbye_.load(std::memory_order_acquire)) {
		if (phase == push::Push23::Phase::Off)
			gone_.store(true, std::memory_order_release);
		else if (phase != push::Push23::Phase::Closing)
			modern_.close();
	}

	silenceTimer_ += sampleTime;
	const Status s = (alive_ && silenceTimer_ < kSilenceTimeout) ? Status::Connected : Status::Silent;
	if (status() != s)
		status_.store(static_cast<int>(s), std::memory_order_relaxed);
	if (outDropped_.exchange(false, std::memory_order_relaxed))
		modern_.forget();
	if (modern_.wantsAll())
		surface.invalidateAll();

	flushTimer_ += sampleTime;
	if (flushTimer_ >= kFlushInterval) {
		flushTimer_ -= kFlushInterval;
		surface.flush(modern_, 1024, true);  // to the adapter, not to the port: tick() says it bit by bit
		showScreen();
	}
	tickTimer_ += sampleTime;
	if (tickTimer_ >= 0.001f) {
		modern_.tick(tickTimer_, sink_);
		tickTimer_ = 0.f;
	}
}

void PushIO::process(PushSurface& surface, float sampleTime) {
	if (modern())
		return processModern(surface, sampleTime);
	bool open = portsOpen();
	// (2026-11-12, final) push/PushLink.hpp: greet the device at each new
	// handle (not only the first), let go of what was held when it is lost.
	if (heardPending_) {
		heardPending_ = false;
		bool wasLost = link_.lostSaid;
		link_.heard();
		alive_ = true;
		silenceTimer_ = 0.f;
		if (wasLost && open && connected_) {
			onConnect(surface);  // back after a silence on the same handle: everything again
			alive_ = true;
		}
	}
	bool silentNow = connected_ && silenceTimer_ >= kSilenceTimeout;
	push::LinkState::Out lo = link_.step(open, opens_.load(std::memory_order_acquire), silentNow);
	if (lo.lost)
		lostPending_ = true;  // the releases are given at the next drainInput()
	silent_.store(silentNow, std::memory_order_relaxed);
	if (lo.greet) {
		connected_ = true;
		onConnect(surface);
	}
	else if (!open && connected_) {
		connected_ = false;
		alive_ = false;
	}
	if (!connected_)
		return;

	if (resendAftertouch_.exchange(false, std::memory_order_relaxed)) {
		sendAftertouchMode();
		surface.invalidateAll();
	}

	heartbeatTimer_ += sampleTime;
	if (heartbeatTimer_ >= kHeartbeatInterval) {
		heartbeatTimer_ = 0.f;
		sendInquiry();
	}
	silenceTimer_ += sampleTime;
	Status s = (alive_ && silenceTimer_ < kSilenceTimeout) ? Status::Connected : Status::Silent;
	if (status() != s && status() != Status::Busy)
		status_.store(static_cast<int>(s), std::memory_order_relaxed);

	// The sender did not keep up (a port that stalls): what was dropped is not
	// on the device, so the whole surface goes again.
	if (outDropped_.exchange(false, std::memory_order_relaxed))
		surface.invalidateAll();

	flushTimer_ += sampleTime;
	if (flushTimer_ >= kFlushInterval) {
		flushTimer_ -= kFlushInterval;
		// LEDs at 60 Hz, display lines every other pass (<= 30 Hz per line).
		displayTurn_ = !displayTurn_;
		surface.flush(sink_, kFlushBudget, displayTurn_);
	}
}

void PushIO::shutdown(PushSurface& surface) {
	if (!portsOpen())
		return;
	if (modern()) {
		screen_.stop();
		modern_.close();
		for (int i = 0; i < 4000 && !modern_.closed(); i++)
			modern_.tick(0.001f, sink_);
		drain(2.f);
		return;
	}
	PushSurface::sendAllOff(sink_);
	sendUserMode(false);
	// The sender has them: they leave before the ports close with the module.
	drain(1.f);
	(void) surface;
}

json_t* PushIO::toJson() {
	json_t* j = json_object();
	json_object_set_new(j, "input", input.toJson());
	json_object_set_new(j, "output", output.toJson());
	json_object_set_new(j, "autoDetect", json_boolean(autoDetect));
	json_object_set_new(j, "polyAftertouch", json_boolean(polyAftertouch));
	json_object_set_new(j, "keepUserMode", json_boolean(keepUserMode));
	return j;
}

void PushIO::fromJson(json_t* j) {
	if (!j)
		return;
	if (json_t* v = json_object_get(j, "autoDetect"))
		autoDetect = json_boolean_value(v);
	if (json_t* v = json_object_get(j, "polyAftertouch"))
		polyAftertouch = json_boolean_value(v);
	if (json_t* v = json_object_get(j, "keepUserMode"))
		keepUserMode = json_boolean_value(v);
	if (!autoDetect) {
		if (json_t* v = json_object_get(j, "input"))
			input.fromJson(v);
		if (json_t* v = json_object_get(j, "output")) {
			std::lock_guard<std::mutex> lock(outMutex_);
			output.fromJson(v);
		}
	}
}
