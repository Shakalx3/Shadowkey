#include <memory>
#include <thread>
#include "window_server.h"

namespace {
struct RunState { int exit_code = 0; };
}

int main() {
  const auto run = std::make_shared<RunState>();
  std::thread event_thread([run] { run->exit_code = GuiWindowServerMain(); });
  event_thread.join();
  return run->exit_code;
}
