#include "../native-prototype/frame-presentation.h"
#include <iostream>
#include <stdexcept>

int main() {
 try {
  int checks = 0;
  auto check = [&](bool value, const char* why) { ++checks; if (!value) throw std::runtime_error(why); };
  using Cap = tanktics::PresentationCap60;
  for (uint64_t work : {0ull, 1000000ull, 8000000ull, 15000000ull, 16666667ull, 22000000ull}) {
   for (uint64_t driver : {0ull, 1000000ull, 16666667ull, 25000000ull}) {
    Cap cap; uint64_t now = 0, previous = 0;
    for (int frame = 0; frame < 600; ++frame) {
     now += work;
     const auto target = cap.readyAt(now);
     check(target >= now, "Cap never rewinds time");
     if (frame) check(target - previous >= Cap::period, "Submission starts never exceed60Hz");
     if (now >= previous + Cap::period) check(target == now, "Completed driver/work budget adds no second wait");
     cap.submitted(target); previous = target; now = target + driver;
    }
   }
  }
  Cap cap; cap.submitted(9000000000000ull);
  check(cap.readyAt(1) == 1, "Clock reset starts fresh without unsigned underflow");
  cap.submitted(UINT64_MAX - 1);
  check(cap.readyAt(UINT64_MAX) == UINT64_MAX, "Deadline overflow cannot wrap into the past");
  Cap scene; scene.submitted(100);
  check(scene.readyAt(101) == 100 + Cap::period, "Scene transition retains the shared cap");
  std::cout << checks << " submission-cap work/driver/reset/overflow checks passed\n";
  return 0;
 } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
