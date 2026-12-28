// The display of the Push 2 and 3 on Windows, through WinUSB, which is part of Windows: no driver
// is installed, nothing is written to the registry. See UsbScreen.hpp: only FrameWriter writes.
#ifdef _WIN32
#include "UsbScreen.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <winusb.h>

#include <cstdio>
#include <string>
#include <vector>

namespace push {
namespace {

class WinPort : public UsbPort {
public:
	~WinPort() override { close(); }

	const char* open(PushModel m) override {
		close();
		const uint16_t product = usb::productOf(m);
		if (!product)
			return "not a Push 2 or 3";
		std::wstring path;
		if (const char* why = find(product, path))
			return why;
		file_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
		if (file_ == INVALID_HANDLE_VALUE)
			return GetLastError() == ERROR_ACCESS_DENIED ? "the display is held by another program (Live?)" : "the display cannot be opened";
		if (!WinUsb_Initialize(file_, &usb_)) {
			usb_ = nullptr;
			close();
			return "the display is held by another program (Live?)";
		}
		// Who it is, from its own descriptors: not from the name of the path.
		USB_DEVICE_DESCRIPTOR d = {};
		USB_INTERFACE_DESCRIPTOR i = {};
		ULONG got = 0;
		UsbIdentity id;
		if (WinUsb_GetDescriptor(usb_, USB_DEVICE_DESCRIPTOR_TYPE, 0, 0, reinterpret_cast<PUCHAR>(&d), sizeof(d), &got) && got == sizeof(d))
			id.vendor = d.idVendor, id.product = d.idProduct;
		if (WinUsb_QueryInterfaceSettings(usb_, 0, &i)) {
			id.part = i.bInterfaceNumber;
			for (UCHAR k = 0; k < i.bNumEndpoints; k++) {
				WINUSB_PIPE_INFORMATION p = {};
				if (WinUsb_QueryPipe(usb_, 0, k, &p) && p.PipeId == usb::kEndpoint && p.PipeType == UsbdPipeTypeBulk)
					id.endpoint = p.PipeId, id.bulkOut = true;
			}
		}
		if (id.vendor != usb::kVendor || id.product != product || id.part != usb::kInterface || !id.bulkOut) {
			close();
			return "this is not the display of a Push";
		}
		ULONG timeout = 1000;
		WinUsb_SetPipePolicy(usb_, usb::kEndpoint, PIPE_TRANSFER_TIMEOUT, sizeof(timeout), &timeout);
		id_ = id;
		return nullptr;
	}

	void close() override {
		if (usb_)
			WinUsb_Free(usb_);
		if (file_ != INVALID_HANDLE_VALUE)
			CloseHandle(file_);
		usb_ = nullptr;
		file_ = INVALID_HANDLE_VALUE;
		id_ = UsbIdentity();
	}
	UsbIdentity identity() override { return id_; }

private:
	bool bulk(const uint8_t* bytes, int size) override {
		ULONG done = 0;
		return usb_ && WinUsb_WritePipe(usb_, usb::kEndpoint, const_cast<PUCHAR>(bytes), ULONG(size), &done, nullptr) && done == ULONG(size);
	}

	/// The path of the display among the devices plugged in now. Reads only.
	static const char* find(uint16_t product, std::wstring& path) {
		wchar_t want[48];
		std::swprintf(want, 48, L"VID_%04X&PID_%04X", unsigned(usb::kVendor), unsigned(product));
		HDEVINFO all = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
		if (all == INVALID_HANDLE_VALUE)
			return "the USB devices cannot be listed";
		const char* why = "no display found";
		SP_DEVINFO_DATA dev = {};
		dev.cbSize = sizeof(dev);
		for (DWORD n = 0; path.empty() && SetupDiEnumDeviceInfo(all, n, &dev); n++) {
			wchar_t id[256] = {};
			if (!SetupDiGetDeviceInstanceIdW(all, &dev, id, 255, nullptr))
				continue;
			CharUpperW(id);
			// Interface 0 of the composite device, or a device that has no other.
			const wchar_t* at = wcsstr(id, want);
			const wchar_t* part = at ? wcsstr(at, L"&MI_") : nullptr;
			if (!at || (part && wcsncmp(part, L"&MI_00", 6)))
				continue;
			HKEY key = SetupDiOpenDevRegKey(all, &dev, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
			if (key == INVALID_HANDLE_VALUE)
				continue;
			for (const wchar_t* name : {L"DeviceInterfaceGUIDs", L"DeviceInterfaceGUID"}) {
				wchar_t text[256] = {};
				DWORD size = sizeof(text) - 2 * sizeof(wchar_t), type = 0;
				if (!path.empty() || RegQueryValueExW(key, name, nullptr, &type, reinterpret_cast<BYTE*>(text), &size) != ERROR_SUCCESS || (type != REG_SZ && type != REG_MULTI_SZ))
					continue;
				for (const wchar_t* g = text; *g && path.empty(); g += wcslen(g) + 1) {
					GUID guid;
					if (guidOf(g, guid))
						path = pathOf(guid, id);
				}
			}
			RegCloseKey(key);
			if (part)
				why = "the driver of the display is missing";
		}
		SetupDiDestroyDeviceInfoList(all);
		return path.empty() ? why : nullptr;
	}

	/// The interface of this class that belongs to the device `id`.
	static std::wstring pathOf(const GUID& guid, const wchar_t* id) {
		std::wstring out;
		HDEVINFO set = SetupDiGetClassDevsW(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
		if (set == INVALID_HANDLE_VALUE)
			return out;
		SP_DEVICE_INTERFACE_DATA face = {};
		face.cbSize = sizeof(face);
		for (DWORD n = 0; out.empty() && SetupDiEnumDeviceInterfaces(set, nullptr, &guid, n, &face); n++) {
			DWORD size = 0;
			SetupDiGetDeviceInterfaceDetailW(set, &face, nullptr, 0, &size, nullptr);
			if (size < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W) || size > 8192)
				continue;
			std::vector<uint8_t> room(size);
			auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(room.data());
			detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
			SP_DEVINFO_DATA dev = {};
			dev.cbSize = sizeof(dev);
			wchar_t other[256] = {};
			if (SetupDiGetDeviceInterfaceDetailW(set, &face, detail, size, nullptr, &dev) && SetupDiGetDeviceInstanceIdW(set, &dev, other, 255, nullptr)
				&& !lstrcmpiW(other, id))
				out = detail->DevicePath;
		}
		SetupDiDestroyDeviceInfoList(set);
		return out;
	}

	/// "{8 4 4 4 12}" in hexadecimal.
	static bool guidOf(const wchar_t* s, GUID& g) {
		unsigned v[11];
		if (std::swscanf(s, L"{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10) != 11)
			return false;
		g.Data1 = v[0], g.Data2 = WORD(v[1]), g.Data3 = WORD(v[2]);
		for (int i = 0; i < 8; i++)
			g.Data4[i] = BYTE(v[3 + i]);
		return true;
	}

	HANDLE file_ = INVALID_HANDLE_VALUE;
	WINUSB_INTERFACE_HANDLE usb_ = nullptr;
	UsbIdentity id_;
};

}  // namespace

std::unique_ptr<UsbPort> systemUsbPort() { return std::make_unique<WinPort>(); }
void quietThread() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); }

}  // namespace push
#endif
