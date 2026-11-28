#include "ui/imgui/screens/shell/ImGuiApp.h"

#if !defined(_WIN32)
#include <csignal>
#endif

int main() {
#if !defined(_WIN32)
    std::signal(SIGPIPE, SIG_IGN);
#endif
    return ImGuiApp::run();
}
