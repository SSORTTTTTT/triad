// The mouse for the mock-up films (Linux, Xvfb): the real X pointer, moved and pressed with XTest, so the window
// answers as it would a hand (hover light, knobs turning, menus opening). Kept apart from JUCE's headers (X11's names).
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>

namespace mockpointer
{
static Display* display()
{
    static Display* d = XOpenDisplay (nullptr);
    return d;
}
bool available() { return display() != nullptr; }
void moveTo (int x, int y)
{
    if (auto* d = display()) { XTestFakeMotionEvent (d, -1, x, y, CurrentTime); XFlush (d); }
}
void press (int which, bool down)   // 1 left, 3 right, 4 and 5 the wheel up and down
{
    if (auto* d = display()) { XTestFakeButtonEvent (d, (unsigned int) which, down ? True : False, CurrentTime); XFlush (d); }
}
void button (bool down) { press (1, down); }
}
