#ifndef PORTABLE_CANVAS_ICON_GRID_VIEW_2026_11_29_H
#define PORTABLE_CANVAS_ICON_GRID_VIEW_2026_11_29_H

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "portablecanvas/Image.h"
#include "portablecanvas/widgets/ScrollView.h"

namespace pc {

struct IconGridViewParameters: ScrollViewParameters {
	// fixed band at the top of the box that scrolls with the frame, not the cells
	int headerHeight = 0;
	int cellWidth = 130;
	int cellHeight = 68;
	int iconSize = 34;
	// icon slot background; unset leaves cells with no background at all, so
	// transparent icons show whatever is behind the grid
	std::optional<Color> slotColor = Color(34,38,46);
	// outline around the selected cell's icon slot
	Color selectedColor = Color(255,255,255);
};

// a scrolling grid of icon cells (icon over a centered label), arranged in as
// many columns as the box width fits; the client supplies cell titles plus
// callbacks that resolve and draw each cell's icon
class IconGridView: public ScrollView {
	IconGridViewParameters grid_;
	std::vector<std::string> labels_;
	std::optional<std::size_t> selected_;
	int columns_;

	int pinnedTop() const override;
	void paintContent(Canvas & canvas, Font const & font, Rect viewportRect) const override;
	std::size_t cellIndex(Point point) const;

public:
	IconGridView(Rect rect, IconGridViewParameters parameters);

	// all default to no-op stubs (imageForIndex to one returning nullptr), so
	// the widget calls them unchecked
	// resolves a cell index to an already-loaded icon image, or nullptr for a
	// cell drawn without an icon
	std::function<Image const *(std::size_t index)> imageForIndex = [](std::size_t) -> Image const * { return nullptr; };
	std::function<void(Canvas &, Font const &, std::size_t index, Rect iconRect)> decorate = [](Canvas &, Font const &, std::size_t, Rect) {};
	std::function<void(Canvas &, Font const &, Rect headerArea)> drawHeader = [](Canvas &, Font const &, Rect) {};
	std::function<void(std::size_t index)> onSelect = [](std::size_t) {};
	std::function<void(std::size_t index)> onClickCell = [](std::size_t) {};

	void paintWith(Canvas & canvas, Font const & font) const override;

	void setLabels(std::vector<std::string> labels);
	std::vector<std::string> const & labels() const;

	void setSelected(std::optional<std::size_t> index);
	std::optional<std::size_t> selection() const;

	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
};

}

#endif
