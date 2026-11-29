#include "portablecanvas/Application.h"
#include "portablecanvas/WindowParameters.h"
#include "portablecanvas/widgets/Button.h"
#include "portablecanvas/widgets/Label.h"
#include "portablecanvas/widgets/TextArea.h"
#include "portablecanvas/widgets/TextField.h"
#include <chrono>

using namespace pc;
using namespace pc::literals;

// drives the widget dispatchers and the partial-repaint paths: the window
// timer keeps the focused TextField's caret blinking and stops after a few
// seconds so the binary can be run headfully by CI or an agent
int main() {
	Application application;
	auto & window = application.createWindow(WindowParameters{ .dimensions = 400_w + 300_h, .name = "WIDGET SMOKE" });

	auto font = window.createFont(FontParameters{});
	window.setFont(font);

	Label label{ LabelParameters{
		.rect = Rect::open(10_x + 10_y,200_w + 30_h),
		.text = "partial repaint smoke test",
		.color = 255_r
	} };
	TextField field{ TextFieldParameters{
		.rect = Rect::open(10_x + 60_y,300_w + 30_h),
		.text = "type here",
		.hint = "hint",
		.textColor = 255_g,
		.hintColor = 128_g,
		.borderColor = 64_g,
		.focusedBorderColor = 255_b,
		.fillColor = 32_g,
		.caretColor = 255_r
	} };
	TextArea area{ TextAreaParameters{
		.rect = Rect::open(10_x + 110_y,380_w + 120_h),
		.textColor = 255_g,
		.fillColor = 16_g,
		.borderColor = 96_g,
		.scrollbarColor = 200_g
	} };
	Button button{ ButtonParameters{
		.rect = Rect::open(10_x + 250_y,120_w + 30_h),
		.label = "ok",
		.textColor = 255_r,
		.borderColor = 255_g,
		.fillColor = 16_g,
		.focusedBorderColor = 255_b
	} };
	area.appendLine("first line");
	area.appendLine("a second, longer line that should wrap at the border of the text area when the view is narrow");

	window.addWidget(label);
	window.addWidget(field);
	window.addWidget(area);
	window.addWidget(button);
	window.focusWidget(field);

	auto started = std::chrono::steady_clock::now();
	window.onTimer([&] {
		auto elapsed = std::chrono::steady_clock::now() - started;
		int seconds = int(std::chrono::duration_cast<std::chrono::seconds>(elapsed).count());
		if( seconds >= 4 ) {
			application.stop();
		}
	});
	window.startTimer(500);

	application.run();
}
