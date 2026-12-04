#ifndef PORTABLE_CANVAS_BUTTON_2026_11_24_H
#define PORTABLE_CANVAS_BUTTON_2026_11_24_H

#include "Widget.h"
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include <functional>
#include <optional>
#include <string>

namespace pc {

struct ButtonParameters {
	std::string label;
	Color textColor;
	Color borderColor;
	Color fillColor;
	Color focusedBorderColor;
	bool enabled = true;
};

class Button: public Widget {
	ButtonParameters parameters_;
	bool pressed_ = false;
	bool focused_ = false;

public:
	Button(Rect rect, ButtonParameters parameters);

	// called when the button is activated; defaults to a no-op stub, so it
	// is always callable
	std::function<void()> onClick = [] {};

	void setLabel(std::string label);
	void setEnabled(bool enabled);

	void paintWith(Canvas & canvas, Font const & font) const override;
	bool focusable() const override;
	void setFocused(bool focused) override;
	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point) override;
	std::optional<Rect> onKeyDown(Key key, KeyModifiers modifiers) override;
};

}

#endif
