#pragma once
// Rack-side MIDI adapter for the Push 1: owns the two ports, finds the User
// port automatically, keeps the device in User mode, and drains the surface
// to the hardware at a bounded rate.
//
// Threads: uiPoll() runs on the UI thread (port enumeration is slow and
// irregular on Windows, never do it on the audio thread). Everything else
// runs on the engine thread from PushCore::process(), except the driver's
// send: a message with no frame is sent by Rack at once, on the caller's
// thread, and on Windows a display line (a sysex) waits there a millisecond or
// more. A page that redraws the surface (Scales, Session, the wall) sends the
// four lines and 32 LEDs in one pass: from the engine thread that was a click
// in the audio. So the engine thread only queues the messages, and a thread
// of this adapter (senderLoop()) hands them to the driver.
#include "../plugin.hpp"
#include "../push/Push1.hpp"
#include "../push/PushLink.hpp"
#include "../push/FalsePush.hpp"  // Push 2 and 3 (a trial): Push23.hpp, UsbScreen.hpp, and the one that is not there
#include "SpscQueue.hpp"

#include <atomic>
#include <mutex>
#include <thread>

struct PushIO {
	enum class Status : int {
		NoDevice,   // no port matching the Push was found
		Busy,       // found but could not be opened (Live / another app?)
		Connected,  // ports open
		Silent,     // ports open but the device does not answer inquiries
	};

	midi::InputQueue input;
	midi::Output output;

	// Settings (saved in the patch).
	bool autoDetect = true;
	bool polyAftertouch = false;  // device default is channel aftertouch
	bool keepUserMode = true;     // re-assert User mode when Live steals it

	PushIO();
	~PushIO();

	// --- UI thread ------------------------------------------------------------
	/// Call from the widget's step(). Scans and opens the ports when needed.
	void uiPoll(float dt);
	/// Force a rescan (after a manual port change).
	void requestScan() { scanTimer_ = kScanInterval; }
	/// Resend the aftertouch mode sysex on the next engine frame.
	void requestAftertouchResend() { resendAftertouch_.store(true, std::memory_order_relaxed); }
	Status status() const { return static_cast<Status>(status_.load(std::memory_order_relaxed)); }
	const char* statusText() const;
	/// (Push 2 and 3) What SETTINGS says of it.
	std::string modernText() const;
	/// (Push 2 and 3) The mode without a device: a message as if the hand had made it.
	void pretendMessage(const std::vector<uint8_t>& bytes);

	// --- engine thread --------------------------------------------------------
	/// Pop hardware events for this engine frame. The callback receives
	/// decoded PushEvents; unknown MIDI is dropped.
	///
	/// (2026-11-12, final) When the device was lost (cable out, port closed,
	/// silence), the callback first receives the release of everything that
	/// was held on it (pads, buttons, Shift, Accent, pedals...), once, so that
	/// nothing stays pressed for the rack: push/PushLink.hpp.
	template <typename F>
	void drainInput(int64_t frame, F&& onEvent) {
		if (lostPending_) {
			lostPending_ = false;
			held_.releaseAll(onEvent);
		}
		// (corr console, A14) A member message: a local one allocated its byte
		// vector on every engine frame (malloc + free per sample).
		midi::Message& msg = drainMsg_;
		while (input.tryPop(&msg, frame)) {
			heardPending_ = true;  // anything the device sends says it is there
			push::PushEvent e;
			if (modern() ? !modern_.receive(msg.bytes.data(), static_cast<int>(msg.bytes.size()), e)
			             : !push::decode(msg.bytes.data(), static_cast<int>(msg.bytes.size()), e))
				continue;
			if (handleProtocolEvent(e))
				continue;
			held_.track(e);
			if (!ease_.pass(e, push::encoderPercent().load(std::memory_order_relaxed)))
				continue;
			onEvent(e);
		}
	}
	/// (2026-11-12, final) How many times the ports were closed and opened
	/// again for a Push that went away (menu, tests).
	uint32_t reopens() const { return reopens_.load(std::memory_order_relaxed); }
	/// Connection bookkeeping, heartbeat and LED/display drain. Call once per
	/// engine frame after handling events.
	void process(push::PushSurface& surface, float sampleTime);
	/// Blank the device and hand it back to Live mode (called at destruction).
	void shutdown(push::PushSurface& surface);
	bool connected() const { return connected_; }
	/// A Push 2 or 3 is behind the ports (push/Push23.hpp; a trial, off in SETTINGS at first).
	bool modern() const { return model_.load(std::memory_order_relaxed) >= 2; }
	/// What Core knows of the picture of its display (ScreenState), after each redraw.
	void about(push::Line4 role, const char* above, const char* below, uint32_t accent, bool apart);

	json_t* toJson();
	void fromJson(json_t* rootJ);

private:
	/// One MIDI message on its way to the device; the longest is a display line.
	struct OutMsg {
		uint8_t size = 0;
		uint8_t bytes[push::raw::kSysexMax];
	};
	static constexpr size_t kOutQueue = 1024;  // an all-off (shutdown()) is about 200 messages

	/// Engine thread: queues the message, never touches the driver.
	struct Sink : push::MidiSink {
		PushIO* io = nullptr;
		void send(const uint8_t* bytes, int size) override;
	};

	static constexpr float kScanInterval = 2.f;
	static constexpr float kHeartbeatInterval = 2.f;
	static constexpr float kSilenceTimeout = 6.f;
	static constexpr float kFlushInterval = 1.f / 60.f;
	static constexpr int kFlushBudget = 32;

	// --- Push 2 and 3 ---
	push::PushModel model() const { return static_cast<push::PushModel>(model_.load(std::memory_order_relaxed)); }
	bool scanModern();
	void pollModern(float dt);
	void processModern(push::PushSurface& surface, float sampleTime);
	void showScreen();
	std::atomic<int> model_{0};                  // written by the UI thread under outMutex_, before the ports open
	push::Push23 modern_;                        // engine thread
	push::ScreenState picture_, shown_;          // engine thread
	push::ScreenLink screen_;                    // its own thread; started and stopped by the UI thread
	std::unique_ptr<push::FalsePush> false_;     // under outMutex_
	std::atomic<bool> pretending_{false};
	std::atomic<bool> goodbye_{false}, gone_{false};  // SETTINGS off: the engine gives the device back, then says so
	std::atomic<bool> screenWanted_{false};
	std::atomic<const char*> phaseText_{""};
	std::atomic<uint32_t> modernRefused_{0};     // by the closed list, on the way out: 0, or a fault
	float tickTimer_ = 0.f;
	float goodbyeSince_ = 0.f;                   // UI thread

	bool handleProtocolEvent(const push::PushEvent& e);
	void scanAndConnect();
	bool portsOpen();
	void onConnect(push::PushSurface& surface);
	void sendSysex(int (*encoder)(uint8_t*, bool), bool arg);
	void sendUserMode(bool user);
	void sendAftertouchMode();
	void sendInquiry();
	/// The sender thread: what the engine thread queued goes to the driver.
	void senderLoop();
	/// Waits until what was queued has left, `seconds` at most (never on the
	/// engine thread).
	void drain(float seconds);

	Sink sink_;
	SpscQueue<OutMsg, kOutQueue> outQueue_;
	std::atomic<int> outPending_{0};       // queued, not yet given to the driver
	std::atomic<bool> outDropped_{false};  // the queue was full: the surface is sent again
	std::atomic<bool> stop_{false};
	std::mutex outMutex_;  // the output port, between the sender and a change of device here
	std::thread sender_;
	std::atomic<int> status_{static_cast<int>(Status::NoDevice)};
	float scanTimer_ = kScanInterval;  // first scan is immediate
	bool connected_ = false;
	bool alive_ = false;
	float heartbeatTimer_ = 0.f;
	float silenceTimer_ = 0.f;
	float flushTimer_ = 0.f;
	bool displayTurn_ = false;
	std::atomic<bool> resendAftertouch_{false};

	// (2026-11-12, final) The Push unplugged and plugged back (push/PushLink.hpp).
	/// Closes both ports (UI thread): the dead handle of a device that went away.
	void closePorts();
	/// The names behind the open ids are still the Push's User port (UI thread).
	bool portsPresent();
	push::EncoderEase ease_;                     // engine thread
	push::LinkWatch watch_;                     // UI thread
	push::LinkState link_;                      // engine thread
	push::HeldSet held_;                        // engine thread
	std::atomic<uint32_t> opens_{0};            // raised by the UI thread at each opening
	std::atomic<uint32_t> reopens_{0};
	std::atomic<bool> silent_{false};           // engine -> UI: no answer for kSilenceTimeout
	bool lostPending_ = false;                  // engine: releases to give on the next drain
	midi::Message drainMsg_;                    // engine: reused by drainInput (corr console)
	bool heardPending_ = false;                 // engine: something came in this frame
};
