#ifndef PORTABLE_CANVAS_LIST_VIEW_2026_11_29_H
#define PORTABLE_CANVAS_LIST_VIEW_2026_11_29_H

#include <cstddef>
#include <functional>
#include <optional>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "portablecanvas/widgets/ScrollView.h"

namespace pc {

// a scrolling vertical list; the widget owns no row data, only the line
// count: the client draws each visible row through drawRow (given the row
// index), gets clicks through onActivate, and may add a fixed header band
// through drawHeader + headerHeight
class ListView: public ScrollView {
	struct RowInfo {
		Rect rect;
		bool selected;
	};

	std::size_t numLines_;
	std::optional<std::size_t> selected_;

	int pinnedTop() const override;
	void paintContent(Canvas & canvas, Font const & font, Rect viewportRect) const override;
	void ensureVisible(std::size_t index);

public:
	ListView(Rect rect, ScrollViewParameters parameters);

	// all four default to no-op stubs, so the widget calls them unchecked
	std::function<void(Canvas &, Font const &, RowInfo const &, std::size_t index)> drawRow = [](Canvas &, Font const &, RowInfo const &, std::size_t) {};
	std::function<void(Canvas &, Font const &, Rect headerArea)> drawHeader = [](Canvas &, Font const &, Rect) {};
	std::function<void(std::size_t index)> onActivate = [](std::size_t) {};
	std::function<void(std::size_t index)> onSelectionChanged = [](std::size_t) {};
	int rowHeight = 24;
	int headerHeight = 0;

	void setLines(std::size_t count);
	std::size_t numLines() const;

	void setSelected(std::optional<std::size_t> index);
	std::optional<std::size_t> selection() const;

	Rect headerRect() const;

	void paintWith(Canvas & canvas, Font const & font) const override;

	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
	std::optional<Rect> onKeyDown(Key key, KeyModifiers modifiers) override;
};

}

#endif
