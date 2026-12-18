#pragma once
#include <cstdint>

namespace band {
// Message-thread UI statistics; no MIDI callback work and no captured payload.
struct MidiRxStatus {
  enum class Connection { Off, Disconnected, Ready, Active };
  std::int64_t last = -1;
  unsigned received = 0;
  int channel = 0, status = 0;

  void observe(int bytes, int firstByte, int velocity, std::int64_t when,
               bool melody) {
    if (bytes != 3 || firstByte < 0x80 || firstByte >= 0xf0)
      return;
    const auto kind = firstByte >> 4;
    if (kind != 8 && kind != 9 && kind != 11 && !(melody && kind == 14))
      return;
    last = when;
    ++received;
    channel = (firstByte & 15) + 1;
    status = kind == 9 && velocity == 0 ? 0x80 : firstByte;
  }

  Connection connection(bool configured, bool attached, std::int64_t now) const {
    if (!configured)
      return Connection::Off;
    if (!attached)
      return Connection::Disconnected;
    if (last >= 0 && now >= last && now - last < 2000)
      return Connection::Active;
    return Connection::Ready;
  }
};
} // namespace band
