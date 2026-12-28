// The display of the Push 2 and 3 on macOS, through IOKit, which is part of the system.
// WRITTEN ON WINDOWS: never compiled, never run. Everything it could break is out of its reach:
// like the others it only opens and transfers, FrameWriter (UsbScreen.cpp) decides what leaves.
#ifdef __APPLE__
#include "UsbScreen.hpp"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/usb/IOUSBLib.h>
#include <pthread.h>

namespace push {
namespace {

using Face = IOUSBInterfaceInterface190;

class MacPort : public UsbPort {
public:
	~MacPort() override { close(); }

	const char* open(PushModel m) override {
		close();
		const uint16_t product = usb::productOf(m);
		if (!product)
			return "not a Push 2 or 3";
		CFMutableDictionaryRef want = IOServiceMatching("IOUSBHostInterface");
		if (!want)
			return "the USB devices cannot be listed";
		put(want, CFSTR("idVendor"), usb::kVendor);
		put(want, CFSTR("idProduct"), product);
		put(want, CFSTR("bInterfaceNumber"), usb::kInterface);
		put(want, CFSTR("bConfigurationValue"), 1);
		const io_service_t service = IOServiceGetMatchingService(MACH_PORT_NULL, want);  // takes `want`
		if (!service)
			return "no display found";
		IOCFPlugInInterface** plugin = nullptr;
		SInt32 score = 0;
		const kern_return_t made = IOCreatePlugInInterfaceForService(service, kIOUSBInterfaceUserClientTypeID, kIOCFPlugInInterfaceID, &plugin, &score);
		IOObjectRelease(service);
		if (made != kIOReturnSuccess || !plugin)
			return "the display cannot be opened";
		(*plugin)->QueryInterface(plugin, CFUUIDGetUUIDBytes(kIOUSBInterfaceInterfaceID190), reinterpret_cast<LPVOID*>(&face_));
		(*plugin)->Release(plugin);
		if (!face_)
			return "the display cannot be opened";
		const IOReturn opened = (*face_)->USBInterfaceOpen(face_);
		if (opened != kIOReturnSuccess) {
			(*face_)->Release(face_);
			face_ = nullptr;
			return opened == kIOReturnExclusiveAccess ? "the display is held by another program (Live?)" : "the display cannot be opened";
		}
		held_ = true;
		// Who it is, from the interface opened: not from the search.
		UsbIdentity id;
		UInt16 vendor = 0, made2 = 0;
		UInt8 number = 255, ends = 0;
		(*face_)->GetDeviceVendor(face_, &vendor);
		(*face_)->GetDeviceProduct(face_, &made2);
		(*face_)->GetInterfaceNumber(face_, &number);
		(*face_)->GetNumEndpoints(face_, &ends);
		id.vendor = vendor, id.product = made2, id.part = number;
		for (UInt8 k = 1; k <= ends; k++) {
			UInt8 way = 0, at = 0, type = 0, gap = 0;
			UInt16 most = 0;
			if ((*face_)->GetPipeProperties(face_, k, &way, &at, &type, &most, &gap) == kIOReturnSuccess && way == kUSBOut && at == usb::kEndpoint && type == kUSBBulk)
				pipe_ = k, id.endpoint = at, id.bulkOut = true;
		}
		if (id.vendor != usb::kVendor || id.product != product || id.part != usb::kInterface || !id.bulkOut) {
			close();
			return "this is not the display of a Push";
		}
		id_ = id;
		return nullptr;
	}

	void close() override {
		if (face_) {
			if (held_)
				(*face_)->USBInterfaceClose(face_);
			(*face_)->Release(face_);
		}
		face_ = nullptr;
		held_ = false;
		pipe_ = 0;
		id_ = UsbIdentity();
	}
	UsbIdentity identity() override { return id_; }

private:
	bool bulk(const uint8_t* bytes, int size) override {
		return face_ && pipe_ && (*face_)->WritePipeTO(face_, pipe_, const_cast<uint8_t*>(bytes), UInt32(size), 1000, 1000) == kIOReturnSuccess;
	}
	static void put(CFMutableDictionaryRef d, CFStringRef key, int value) {
		CFNumberRef n = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &value);
		CFDictionarySetValue(d, key, n);
		CFRelease(n);
	}

	Face** face_ = nullptr;
	bool held_ = false;
	UInt8 pipe_ = 0;
	UsbIdentity id_;
};

}  // namespace

std::unique_ptr<UsbPort> systemUsbPort() { return std::make_unique<MacPort>(); }
void quietThread() { pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0); }

}  // namespace push
#endif
