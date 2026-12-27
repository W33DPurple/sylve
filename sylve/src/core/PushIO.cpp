#include "PushIO.hpp"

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
}

bool PushIO::portsPresent() {
	int in = input.getDeviceId(), out = output.getDeviceId();
	if (in < 0 || out < 0)
		return false;
	// The driver lists its devices again at each call: a Push pulled out is
	// no longer behind its id (the list shrank, or the id names another one).
	return nameLooksLikeUserPort(input.getDeviceName(in), true)
		&& nameLooksLikeUserPort(output.getDeviceName(out), false);
}

void PushIO::scanAndConnect() {
	bool inSeen = false, outSeen = false;
	for (int driverId : midi::getDriverIds()) {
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

bool PushIO::portsOpen() {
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

void PushIO::process(PushSurface& surface, float sampleTime) {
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
