#include "portablecanvas/Application.h"
#include "portablecanvas/Surface.h"
#include "portablecanvas/WindowParameters.h"
#include <chrono>

using namespace pc;
using namespace pc::literals;

// exercises the offscreen paths: paints a card-sized surface with every
// drawing operation, blits it three times scaled from inside the window
// paint handler, and draws onto the surface again mid-paint to prove the
// per-operation framebuffer rebinding leaves the window state untouched;
// the timer stops the binary by itself so CI or an agent can run it headfully
int main() {
	Application application;
	auto & window = application.createWindow(WindowParameters{ .dimensions = 400_w + 300_h, .name = "SURFACE SMOKE" });

	if( ! window.canCreateSurface() ) {
		return 1;
	}
	Surface surface = window.createSurface(64_w + 90_h);
	surface.fillRect(Rect::open(0_x + 0_y,64_w + 90_h),240_r + 240_g + 235_b);
	surface.rectangle(Rect::open(1_x + 1_y,63_w + 89_h),16_r + 48_b);
	surface.fillRect(Rect::open(8_x + 44_y,56_w + 64_h),(220_r + 60_g + 60_b).withAlpha(128));
	surface.line(4_x + 40_y,60_x + 40_y,90_b);
	surface.textOut(6_x + 20_y,"CARD",20_b);

	window.onPaint([&](auto & canvas, auto updateRect) {
		surface.line(2_x + 86_y,62_x + 86_y,20_g);
		canvas.textOut(0_x + 16_y,"SURFACE",255_g);
		canvas.drawImage(20_x + 50_y,surface.image());
		canvas.drawImage(120_x + 50_y,2.0f,surface.image());
		canvas.drawImage(Rect::open(270_x + 50_y,110_w + 180_h),surface.image());
	});
	window.onKeyDown([&](auto key, auto modifiers) { application.stop(); });

	auto started = std::chrono::steady_clock::now();
	window.onTimer([&] {
		auto elapsed = std::chrono::steady_clock::now() - started;
		auto seconds = int(std::chrono::duration_cast<std::chrono::seconds>(elapsed).count());
		if( seconds >= 2 ) {
			application.stop();
		}
	});
	window.startTimer(500);

	application.run();
	return 0;
}
