#include "../app/MidiRxStatus.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

int main() {
  using Status = band::MidiRxStatus;
  using State = Status::Connection;
  Status s;
  assert(s.connection(false, false, 1500) == State::Off);
  assert(s.connection(true, false, 1500) == State::Disconnected);
  assert(s.connection(true, true, 1500) == State::Ready);
  s.observe(1, 0xf8, 0, 1500, true); // system clock must not light either badge
  s.observe(2, 0x90, 0, 1500, true); // incomplete packet
  s.observe(3, 0xe0, 64, 1500, false); // chord route ignores bend
  assert(s.received == 0);
  s.observe(3, 0x9e, 86, 1500, true);
  assert(s.received == 1 && s.channel == 15 && s.status == 0x9e);
  assert(s.connection(true, true, 3499) == State::Active);
  assert(s.connection(true, true, 3500) == State::Ready);
  assert(s.connection(true, false, 1501) == State::Disconnected);
  s.observe(3, 0x9f, 0, 3501, false); // zero velocity is Note Off
  assert(s.channel == 16 && s.status == 0x80 && s.received == 2);
  s = {};
  assert(s.connection(true, true, 3502) == State::Ready);
}
