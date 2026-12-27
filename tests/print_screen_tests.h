#pragma once

#include "../src/print_screen.h"
#include <iostream>

// Exercise the exact key state machine without installing a global hook or
// sending synthetic keyboard input to the user's desktop.
inline void PrintScreenTests() {
    print_screen::KeyState keys;
    int posts = 0;
    const auto post = [&] { ++posts; return true; };
    RequireCapture(!keys.Handle('A', true, false, true, post), "pass unrelated keys");
    RequireCapture(keys.Handle(VK_SNAPSHOT, true, false, false, post), "capture Print Screen");
    RequireCapture(keys.Handle(VK_SNAPSHOT, true, true, false, post), "consume held Print Screen");
    RequireCapture(keys.Handle(VK_SNAPSHOT, false, true, false, post), "consume release after modifier");
    RequireCapture(posts == 1, "one capture per press");

    RequireCapture(!keys.Handle(VK_SNAPSHOT, true, true, false, post), "pass modified Print Screen");
    RequireCapture(!keys.Handle(VK_SNAPSHOT, true, false, false, post), "pass repeat after modifier up");
    RequireCapture(!keys.Handle(VK_SNAPSHOT, false, false, false, post), "pass modified release");
    print_screen::KeyState renewed(true);
    RequireCapture(!renewed.Handle(VK_SNAPSHOT, true, false, false, post), "no duplicate after reservation");
    RequireCapture(!renewed.Handle(VK_SNAPSHOT, false, false, false, post), "release after reservation");
    RequireCapture(posts == 1 && renewed.Handle(VK_SNAPSHOT, true, false, false, post),
                   "next press after renewal");
    RequireCapture(!keys.Handle(VK_SNAPSHOT, true, false, false, [] { return false; }),
                   "fall through to reservation if posting failed");
    RequireCapture(!keys.Handle(VK_SNAPSHOT, false, false, false, post), "pass release after failed post");

    for (DWORD key : {VK_RETURN, VK_ESCAPE}) {
        RequireCapture(!keys.Handle(key, true, false, false, post), "pass Enter/Escape outside selector");
        RequireCapture(!keys.Handle(key, false, false, true, post), "pass key-up after selector opens");
        RequireCapture(keys.Handle(key, true, false, true, post), "route Enter/Escape to selector");
        RequireCapture(keys.Handle(key, true, false, false, post), "consume repeat after selector closes");
        RequireCapture(keys.Handle(key, false, false, false, post), "consume release after selector closes");
    }
    RequireCapture(posts == 4, "only post once for each intercepted key");
    std::cout << "PASS: Print Screen, modifiers, reservation, repeats and selector routing\n";
}
