#include "portablecanvas/Application.h"
#include "portablecanvas/WindowParameters.h"
#include "portablecanvas/widgets/Button.h"
#include "portablecanvas/widgets/IconGridView.h"
#include "portablecanvas/widgets/Label.h"
#include "portablecanvas/widgets/ListView.h"
#include "portablecanvas/widgets/ScrollView.h"
#include "portablecanvas/widgets/TextArea.h"
#include "portablecanvas/widgets/TextField.h"
#include <algorithm>
#include <cstddef>
#include <string>

using namespace pc;
using namespace pc::literals;

namespace {

const Color bg(20,22,28);
const Color panel(30,34,42);
const Color panelAlt(40,44,52);
const Color ink(220,220,220);
const Color dimInk(140,140,140);
const Color accent(255,210,90);
const Color notice(120,220,160);

// a direct ScrollView subclass: stripes in content coordinates, scrolling
// with the wheel or its own scrollbar
class Stripes: public ScrollView {
	void paintContent(Canvas & canvas, Font const & font, Rect vp) const override {
		std::ptrdiff_t stripeHeight = 30;
		auto visible = vp.rightBottom.y - vp.leftTop.y;
		auto first = std::max<std::ptrdiff_t>(0,(scrollOffset() - stripeHeight) / stripeHeight);
		auto last = (scrollOffset() + visible) / stripeHeight + 1;
		for( auto i = first; i <= last; ++ i ) {
			auto y = vp.leftTop.y + int(i * stripeHeight - scrollOffset());
			auto stripe = Rect{
				.leftTop = Point{ .x = vp.leftTop.x, .y = y },
				.rightBottom = Point{ .x = vp.rightBottom.x, .y = y + int(stripeHeight) }
			};
			canvas.fillRect(stripe,i % 2 ? panelAlt : panel);
			auto metrics = font.metrics();
			canvas.textOut(Point{ .x = vp.leftTop.x + 6, .y = y + metrics.ascent },
				"stripe " + std::to_string(i),font,dimInk);
		}
	}

public:
	Stripes(Rect rect, ScrollViewParameters parameters): ScrollView(rect,std::move(parameters)) {
		setContentHeight(600);
	}
};

}

// an interactive tour of every widget and event hook: the window routes all
// input to the widgets added with addWidget, the widgets report through
// their callbacks, and the window-level handlers below log what the widgets
// cannot show: raw key, mouse, wheel, timer and close events
int main() {
	Application application;
	auto & window = application.createWindow(WindowParameters{
		.dimensions = 900_w + 600_h,
		.name = "WIDGET GALLERY"
	});

	auto font = window.createFont(FontParameters{});
	window.setFont(font);

	// the paint handler fills the background; the window paints the widgets
	// over it after the handler runs
	window.onPaint([&](Canvas & canvas, Rect area) {
		canvas.fillRect(area,bg);
	});

	TextArea log(
		Rect::open(580_x + 12_y,308_w + 540_h),
		TextAreaParameters{
			.textColor = ink,
			.fillColor = panel,
			.borderColor = 70_g,
			.scrollbarColor = 130_g,
			.alignBottom = true
		}
	);
	log.maxLines = 300;
	auto show = [&log](std::string line, Color color) {
		log.appendLine(std::move(line),color);
	};

	Label title(
		Rect::open(12_x + 8_y,400_w + 22_h),
		LabelParameters{
			.text = "PortableCanvas widget gallery (Tab cycles focus)",
			.color = accent
		}
	);
	Label status(
		Rect::open(12_x + 566_y,480_w + 22_h),
		LabelParameters{
			.text = "move the mouse",
			.color = dimInk
		}
	);
	Label echo(
		Rect::open(12_x + 162_y,380_w + 20_h),
		LabelParameters{
			.text = "the text field mirror",
			.color = dimInk
		}
	);
	Label clock(
		Rect::open(12_x + 34_y,180_w + 22_h),
		LabelParameters{
			.text = "tick 0",
			.color = dimInk
		}
	);

	int clicks = 0;
	bool clickerEnabled = true;
	Button clicker(
		Rect::open(12_x + 64_y,120_w + 28_h),
		ButtonParameters{
			.label = "click me",
			.textColor = ink,
			.borderColor = 90_g,
			.fillColor = panel,
			.focusedBorderColor = accent
		}
	);
	clicker.onClick = [&] {
		show("button clicked " + std::to_string(++clicks) + " time(s)",notice);
	};
	Button toggle(
		Rect::open(144_x + 64_y,148_w + 28_h),
		ButtonParameters{
			.label = "disable / enable",
			.textColor = ink,
			.borderColor = 90_g,
			.fillColor = panel,
			.focusedBorderColor = accent
		}
	);
	toggle.onClick = [&] {
		clickerEnabled = ! clickerEnabled;
		clicker.setEnabled(clickerEnabled);
		show("clicker " + std::string(clickerEnabled ? "enabled" : "disabled"),notice);
	};

	TextField name(
		Rect::open(12_x + 100_y,380_w + 26_h),
		TextFieldParameters{
			.hint = "onTextChanged fires while typing, onEnter on Enter",
			.textColor = ink,
			.hintColor = 110_g,
			.borderColor = 70_g,
			.focusedBorderColor = accent,
			.fillColor = panel,
			.caretColor = accent
		}
	);
	name.onTextChanged = [&](std::string_view text) {
		echo.setText(std::string(text));
		// the field only repaints itself; mirror changes need their own region
		window.invalidate(echo.rect());
	};
	name.onEnter = [&] {
		show("Enter pressed in the text field",notice);
	};

	TextField search(
		Rect::open(12_x + 132_y,380_w + 26_h),
		TextFieldParameters{
			.hint = "a field with a glyph",
			.textColor = ink,
			.hintColor = 110_g,
			.borderColor = 70_g,
			.focusedBorderColor = accent,
			.fillColor = panel,
			.caretColor = accent
		}
	);
	search.glyph = Glyph::search;

	ListView list(
		Rect::open(12_x + 188_y,250_w + 166_h),
		ScrollViewParameters{
			.fillColor = panel,
			.borderColor = 70_g,
			.textColor = ink
		}
	);
	list.rowHeight = 24;
	list.headerHeight = 22;
	list.setLines(25);
	list.drawHeader = [&](Canvas & canvas, Font const & rowFont, Rect headerArea) {
		canvas.fillRect(headerArea,panelAlt);
		auto metrics = rowFont.metrics();
		canvas.textOut(
			Point{ .x = headerArea.leftTop.x + 6, .y = headerArea.leftTop.y + metrics.ascent },
			"rows: click selects, Enter activates",
			rowFont,
			dimInk
		);
	};
	list.drawRow = [&](Canvas & canvas, Font const & rowFont, auto const & row, std::size_t index) {
		auto metrics = rowFont.metrics();
		canvas.textOut(
			Point{ .x = row.rect.leftTop.x + 6, .y = row.rect.leftTop.y + metrics.ascent },
			"row " + std::to_string(index),
			rowFont,
			row.selected ? accent : ink
		);
	};
	list.onSelectionChanged = [&](std::size_t index) {
		show("selection -> row " + std::to_string(index),notice);
	};
	list.onActivate = [&](std::size_t index) {
		show("activated row " + std::to_string(index),notice);
	};

	Stripes stripes(
		Rect::open(272_x + 188_y,120_w + 166_h),
		ScrollViewParameters{
			.fillColor = panel,
			.borderColor = 70_g
		}
	);

	IconGridView grid(
		Rect::open(12_x + 366_y,480_w + 188_h),
		IconGridViewParameters{
			.headerHeight = 22,
			.cellWidth = 112,
			.cellHeight = 70,
			.iconSize = 34,
			.slotColor = panelAlt,
			.selectedColor = accent
		}
	);
	grid.setLabels({ "alpha", "beta", "gamma", "delta", "epsilon", "zeta", });
	grid.drawHeader = [&](Canvas & canvas, Font const & rowFont, Rect headerArea) {
		canvas.fillRect(headerArea,panelAlt);
		auto metrics = rowFont.metrics();
		canvas.textOut(
			Point{ .x = headerArea.leftTop.x + 6, .y = headerArea.leftTop.y + metrics.ascent },
			"cells: no icons (imageForIndex -> nullptr), decorate paints them",
			rowFont,
			dimInk
		);
	};
	// no image assets: imageForIndex keeps its nullptr stub and decorate draws
	// a colored slab into each icon slot instead
	grid.decorate = [&](Canvas & canvas, Font const &, std::size_t index, Rect iconRect) {
		auto color = Color(60 + int(index) * 30,100,200 - int(index) * 24);
		canvas.fillRect(iconRect,color);
	};
	grid.onSelect = [&](std::size_t index) {
		show("grid selection -> cell " + std::to_string(index),notice);
	};
	grid.onClickCell = [&](std::size_t index) {
		show("clicked cell " + std::to_string(index),notice);
	};

	window.addWidget(title);
	window.addWidget(clock);
	window.addWidget(status);
	window.addWidget(echo);
	window.addWidget(clicker);
	window.addWidget(toggle);
	window.addWidget(name);
	window.addWidget(search);
	window.addWidget(list);
	window.addWidget(stripes);
	window.addWidget(grid);
	window.addWidget(log);
	window.focusWidget(name);

	// raw window events: the widgets still receive and consume them first
	window.onKeyDown([&](Key key, KeyModifiers modifiers) {
		std::string prefix = modifiers.controlPressed ? "ctrl " : "";
		show("keydown " + prefix + std::to_string(int(key)),dimInk);
	});
	window.onChar([&](std::uint32_t) {
		// typing into the focused field; not logged to keep the log readable
	});
	window.onMouseMove([&](MouseHits, Point point) {
		status.setText("mouse at " + std::to_string(point.x) + "," + std::to_string(point.y));
		// window handlers report no dirty region, so invalidate the label
		window.invalidate(status.rect());
	});
	window.onMouseUp([&](MouseHits mouse, Point point) {
		std::string button = mouse.leftClick() ? " (left)" : mouse.rightClick() ? " (right)" : "";
		show("mouse up at " + std::to_string(point.x) + "," + std::to_string(point.y) + button,dimInk);
	});
	window.onMouseWheel([&](int lines, Point) {
		show("wheel " + std::to_string(lines),dimInk);
	});

	int tick = 0;
	window.onTimer([&] {
		clock.setText("tick " + std::to_string(++ tick));
		window.invalidate(clock.rect());
	});
	window.startTimer(1000);

	// the first close attempt is vetoed to show the veto path
	bool warned = false;
	window.onClose([&] {
		if( warned ) return true;
		warned = true;
		show("close vetoed to demo the veto; close again to exit",accent);
		return false;
	});

	show("welcome to the widget gallery",accent);
	show("every widget here is live: type, click, drag scrollbars, wheel, Tab",ink);
	show("this log is a TextArea with word wrap, a scrollbar and maxLines",ink);

	application.run();

	// the window only borrows the widgets, and the widgets die as soon as
	// main returns while the window lives on until ~Application; nothing
	// pumps events in between, but emptying the roster here is the habit
	// that screen switches (widgets destroyed while the window keeps running)
	// strictly require
	window.clearWidgets();
}
