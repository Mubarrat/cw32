#pragma once

#include "layout.h"

#include <array>
#include <cstddef>
#include <span>

namespace cw32
{
	struct LayoutOptions
	{
		INT rowGap = 0;
		INT colGap = 0;
		INT padding = 0;
	};

	struct GridTrack
	{
		enum class Kind : unsigned char
		{
			Pixel,
			Star,
			Auto
		};

		Kind kind = Kind::Auto;
		INT pixels = 0;
		float weight = 1.0f;

		[[nodiscard]] static constexpr GridTrack Px(INT value) noexcept
			{ return { Kind::Pixel, value, 1.0f }; }
		[[nodiscard]] static constexpr GridTrack Star(float value = 1.0f) noexcept
			{ return { Kind::Star, 0, value }; }
		[[nodiscard]] static constexpr GridTrack Auto() noexcept
			{ return { Kind::Auto, 0, 1.0f }; }
	};

	struct StackItem
	{
		Wnd* wnd = nullptr;
		GridTrack size = GridTrack::Auto();
	};
	using VStackItem = StackItem;
	using HStackItem = StackItem;

	enum class DockEdge : unsigned char
	{
		Left,
		Top,
		Right,
		Bottom,
		Fill
	};

	struct DockItem
	{
		Wnd* wnd = nullptr;
		DockEdge edge = DockEdge::Fill;
		INT extent = 0;
	};

	enum class Orientation : unsigned char
	{
		Horizontal,
		Vertical
	};

	struct WrapItem
	{
		Wnd* wnd = nullptr;
		INT width = 0;
		INT height = 0;
	};

	struct CanvasPin
	{
		Wnd* wnd = nullptr;
		INT left = -1;
		INT top = -1;
		INT right = -1;
		INT bottom = -1;
		INT width = 0;
		INT height = 0;
	};

	namespace detail
	{
		[[nodiscard]] constexpr INT MaxInt(INT left, INT right) noexcept
			{ return left > right ? left : right; }
		[[nodiscard]] constexpr INT MinInt(INT left, INT right) noexcept
			{ return left < right ? left : right; }

		template<std::size_t Rows, std::size_t Cols>
		[[nodiscard]] bool GridCellIsOrigin(Wnd* const (&cells)[Rows][Cols],
			std::size_t row, std::size_t column) noexcept
		{
			Wnd* const value = cells[row][column];
			if (!value) return false;
			if (column > 0 && cells[row][column - 1] == value) return false;
			if (row > 0 && cells[row - 1][column] == value) return false;
			return true;
		}

		template<std::size_t Rows, std::size_t Cols>
		void GridCellSpan(Wnd* const (&cells)[Rows][Cols], std::size_t row,
			std::size_t column, std::size_t& lastRow, std::size_t& lastColumn) noexcept
		{
			Wnd* const value = cells[row][column];
			lastColumn = column;
			while (lastColumn + 1 < Cols && cells[row][lastColumn + 1] == value)
				++lastColumn;
			lastRow = row;
			while (lastRow + 1 < Rows)
			{
				bool matches = true;
				for (std::size_t c = column; c <= lastColumn; ++c)
					if (cells[lastRow + 1][c] != value) { matches = false; break; }
				if (!matches) break;
				++lastRow;
			}
		}

		template<std::size_t Count>
		void DistributeGridStars(const GridTrack (&tracks)[Count], INT (&sizes)[Count],
			INT starSpace) noexcept
		{
			if (starSpace < 0) starSpace = 0;
			double weightSum = 0.0;
			std::size_t starCount = 0;
			std::size_t lastStar = 0;
			std::size_t lastPositiveStar = 0;
			bool hasPositive = false;
			for (std::size_t i = 0; i < Count; ++i)
			{
				if (tracks[i].kind != GridTrack::Kind::Star) continue;
				lastStar = i;
				++starCount;
				const double weight = tracks[i].weight > 0.0f ? static_cast<double>(tracks[i].weight) : 0.0;
				if (weight > 0.0)
				{
					weightSum += weight;
					lastPositiveStar = i;
					hasPositive = true;
				}
			}
			if (starCount == 0) return;
			const bool equalFallback = !hasPositive;
			const double denominator = equalFallback ? static_cast<double>(starCount) : weightSum;
			const std::size_t remainderIndex = equalFallback ? lastStar : lastPositiveStar;
			INT used = 0;
			for (std::size_t i = 0; i < Count; ++i)
			{
				if (tracks[i].kind != GridTrack::Kind::Star) continue;
				const double weight = equalFallback
					? 1.0
					: (tracks[i].weight > 0.0f ? static_cast<double>(tracks[i].weight) : 0.0);
				INT size = 0;
				if (weight > 0.0 && denominator > 0.0)
				{
					if (i == remainderIndex)
						size = starSpace - used;
					else
						size = static_cast<INT>((static_cast<double>(starSpace) * weight) / denominator);
				}
				if (size < 0) size = 0;
				sizes[i] = size;
				used += size;
			}
		}

		template<std::size_t Rows, std::size_t Cols>
		void ResolveGridTracks(std::span<const GridTrack> rowDefinitions,
			std::span<const GridTrack> columnDefinitions,
			Wnd* const (&cells)[Rows][Cols],
			INT totalWidth, INT totalHeight, LayoutOptions options,
			INT (&rowPositions)[Rows + 1], INT (&columnPositions)[Cols + 1]) noexcept
		{
			GridTrack rowTracks[Rows]{};
			GridTrack columnTracks[Cols]{};
			for (std::size_t r = 0; r < Rows; ++r)
				rowTracks[r] = r < rowDefinitions.size() ? rowDefinitions[r] : GridTrack::Auto();
			for (std::size_t c = 0; c < Cols; ++c)
				columnTracks[c] = c < columnDefinitions.size() ? columnDefinitions[c] : GridTrack::Auto();

			INT rowSizes[Rows]{};
			INT columnSizes[Cols]{};
			for (std::size_t r = 0; r < Rows; ++r)
				if (rowTracks[r].kind == GridTrack::Kind::Pixel)
					rowSizes[r] = MaxInt(0, rowTracks[r].pixels);
			for (std::size_t c = 0; c < Cols; ++c)
				if (columnTracks[c].kind == GridTrack::Kind::Pixel)
					columnSizes[c] = MaxInt(0, columnTracks[c].pixels);

			for (std::size_t r = 0; r < Rows; ++r)
			{
				for (std::size_t c = 0; c < Cols; ++c)
				{
					if (!GridCellIsOrigin(cells, r, c)) continue;
					std::size_t lastRow = r;
					std::size_t lastColumn = c;
					GridCellSpan(cells, r, c, lastRow, lastColumn);

					std::size_t autoColumns = 0;
					INT existingWidth = 0;
					for (std::size_t k = c; k <= lastColumn; ++k)
					{
						if (columnTracks[k].kind == GridTrack::Kind::Auto) ++autoColumns;
						else existingWidth += columnSizes[k];
					}
					std::size_t autoRows = 0;
					INT existingHeight = 0;
					for (std::size_t k = r; k <= lastRow; ++k)
					{
						if (rowTracks[k].kind == GridTrack::Kind::Auto) ++autoRows;
						else existingHeight += rowSizes[k];
					}
					const SIZE intrinsic = (autoColumns > 0 || autoRows > 0)
						? QueryIntrinsicSize(cells[r][c])
						: SIZE{ 0, 0 };
					if (autoColumns > 0)
					{
						INT existingAuto = 0;
						for (std::size_t k = c; k <= lastColumn; ++k)
							if (columnTracks[k].kind == GridTrack::Kind::Auto) existingAuto += columnSizes[k];
						INT needed = intrinsic.cx - existingWidth - existingAuto;
						if (needed > 0)
						{
							const INT count = static_cast<INT>(autoColumns);
							const INT share = (needed + count - 1) / count;
							for (std::size_t k = c; k <= lastColumn; ++k)
								if (columnTracks[k].kind == GridTrack::Kind::Auto) columnSizes[k] += share;
						}
					}
					if (autoRows > 0)
					{
						INT existingAuto = 0;
						for (std::size_t k = r; k <= lastRow; ++k)
							if (rowTracks[k].kind == GridTrack::Kind::Auto) existingAuto += rowSizes[k];
						INT needed = intrinsic.cy - existingHeight - existingAuto;
						if (needed > 0)
						{
							const INT count = static_cast<INT>(autoRows);
							const INT share = (needed + count - 1) / count;
							for (std::size_t k = r; k <= lastRow; ++k)
								if (rowTracks[k].kind == GridTrack::Kind::Auto) rowSizes[k] += share;
						}
					}
				}
			}

			const INT availableWidth = MaxInt(0,
				totalWidth - options.padding * 2 - options.colGap * static_cast<INT>(Cols - 1));
			const INT availableHeight = MaxInt(0,
				totalHeight - options.padding * 2 - options.rowGap * static_cast<INT>(Rows - 1));
			INT nonStarWidth = 0;
			INT nonStarHeight = 0;
			for (std::size_t c = 0; c < Cols; ++c)
				if (columnTracks[c].kind != GridTrack::Kind::Star) nonStarWidth += columnSizes[c];
			for (std::size_t r = 0; r < Rows; ++r)
				if (rowTracks[r].kind != GridTrack::Kind::Star) nonStarHeight += rowSizes[r];
			DistributeGridStars(columnTracks, columnSizes, availableWidth - nonStarWidth);
			DistributeGridStars(rowTracks, rowSizes, availableHeight - nonStarHeight);

			columnPositions[0] = options.padding;
			for (std::size_t c = 0; c < Cols; ++c)
				columnPositions[c + 1] = columnPositions[c] + columnSizes[c] +
					(c + 1 < Cols ? options.colGap : 0);
			rowPositions[0] = options.padding;
			for (std::size_t r = 0; r < Rows; ++r)
				rowPositions[r + 1] = rowPositions[r] + rowSizes[r] +
					(r + 1 < Rows ? options.rowGap : 0);
		}

		template<std::size_t Rows, std::size_t Cols>
		void PlaceGridCells(Wnd* const (&cells)[Rows][Cols],
			const INT (&rowPositions)[Rows + 1], const INT (&columnPositions)[Cols + 1],
			LayoutOptions options) noexcept
		{
			DeferBatch batch(static_cast<INT>(Rows * Cols));
			for (std::size_t r = 0; r < Rows; ++r)
			{
				for (std::size_t c = 0; c < Cols; ++c)
				{
					if (!GridCellIsOrigin(cells, r, c)) continue;
					std::size_t lastRow = r;
					std::size_t lastColumn = c;
					GridCellSpan(cells, r, c, lastRow, lastColumn);
					const INT left = columnPositions[c];
					const INT right = columnPositions[lastColumn + 1] -
						(lastColumn + 1 < Cols ? options.colGap : 0);
					const INT top = rowPositions[r];
					const INT bottom = rowPositions[lastRow + 1] -
						(lastRow + 1 < Rows ? options.rowGap : 0);
					batch.Place(cells[r][c], left, top, MaxInt(0, right - left), MaxInt(0, bottom - top));
				}
			}
		}

		inline void ApplyLinearStack(std::span<const StackItem> items,
			INT totalWidth, INT totalHeight, bool vertical, LayoutOptions options) noexcept
		{
			const INT totalPrimary = vertical ? totalHeight : totalWidth;
			const INT totalCross = vertical ? totalWidth : totalHeight;
			const INT innerPrimary = MaxInt(0, totalPrimary - options.padding * 2);
			const INT innerCross = MaxInt(0, totalCross - options.padding * 2);
			const INT gap = vertical ? options.rowGap : options.colGap;
			const INT itemCount = static_cast<INT>(items.size());
			const INT gaps = itemCount > 1 ? gap * (itemCount - 1) : 0;
			const INT available = MaxInt(0, innerPrimary - gaps);

			INT usedPrimary = 0;
			double starWeightSum = 0.0;
			std::size_t starCount = 0;
			std::size_t lastStar = 0;
			std::size_t lastPositiveStar = 0;
			bool hasPositive = false;
			for (std::size_t i = 0; i < items.size(); ++i)
			{
				const GridTrack& track = items[i].size;
				if (track.kind == GridTrack::Kind::Star)
				{
					++starCount;
					lastStar = i;
					const double weight = track.weight > 0.0f ? static_cast<double>(track.weight) : 0.0;
					if (weight > 0.0)
					{
						starWeightSum += weight;
						lastPositiveStar = i;
						hasPositive = true;
					}
				}
				else if (track.kind == GridTrack::Kind::Pixel)
					usedPrimary += MaxInt(0, track.pixels);
				else
				{
					const SIZE intrinsic = QueryIntrinsicSize(items[i].wnd);
					usedPrimary += vertical ? intrinsic.cy : intrinsic.cx;
				}
			}

			const INT starSpace = MaxInt(0, available - usedPrimary);
			const bool equalFallback = starCount > 0 && !hasPositive;
			const double denominator = equalFallback ? static_cast<double>(starCount) : starWeightSum;
			const std::size_t remainderIndex = equalFallback ? lastStar : lastPositiveStar;

			DeferBatch batch(itemCount);
			INT cursor = options.padding;
			INT usedStar = 0;
			for (std::size_t i = 0; i < items.size(); ++i)
			{
				const StackItem& item = items[i];
				const GridTrack& track = item.size;
				INT primarySize = 0;
				if (track.kind == GridTrack::Kind::Pixel)
					primarySize = MaxInt(0, track.pixels);
				else if (track.kind == GridTrack::Kind::Auto)
				{
					const SIZE intrinsic = QueryIntrinsicSize(item.wnd);
					primarySize = MaxInt(0, vertical ? intrinsic.cy : intrinsic.cx);
				}
				else
				{
					const double weight = equalFallback
						? 1.0
						: (track.weight > 0.0f ? static_cast<double>(track.weight) : 0.0);
					if (weight > 0.0 && denominator > 0.0)
					{
						if (i == remainderIndex)
							primarySize = starSpace - usedStar;
						else
							primarySize = static_cast<INT>((static_cast<double>(starSpace) * weight) / denominator);
					}
					if (primarySize < 0) primarySize = 0;
					usedStar += primarySize;
				}
				if (vertical)
					batch.Place(item.wnd, options.padding, cursor, innerCross, primarySize);
				else
					batch.Place(item.wnd, cursor, options.padding, primarySize, innerCross);
				cursor += primarySize + gap;
			}
		}
	}

	using detail::MaxInt;
	using detail::MinInt;

	struct GridLayout
	{
		template<std::size_t Rows, std::size_t Cols>
		static void Apply(std::span<const GridTrack> rowDefinitions,
			std::span<const GridTrack> columnDefinitions,
			Wnd* const (&cells)[Rows][Cols],
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			static_assert(Rows > 0 && Cols > 0);
			INT rowPositions[Rows + 1]{};
			INT columnPositions[Cols + 1]{};
			Apply(rowDefinitions, columnDefinitions, cells, totalWidth, totalHeight,
				options, rowPositions, columnPositions);
		}

		template<std::size_t Rows, std::size_t Cols>
		static void Apply(std::span<const GridTrack> rowDefinitions,
			std::span<const GridTrack> columnDefinitions,
			Wnd* const (&cells)[Rows][Cols],
			INT totalWidth, INT totalHeight, LayoutOptions options,
			INT (&rowPositions)[Rows + 1], INT (&columnPositions)[Cols + 1]) noexcept
		{
			static_assert(Rows > 0 && Cols > 0);
			detail::ResolveGridTracks(rowDefinitions, columnDefinitions, cells,
				totalWidth, totalHeight, options, rowPositions, columnPositions);
			detail::PlaceGridCells(cells, rowPositions, columnPositions, options);
		}

		template<std::size_t Rows, std::size_t Cols>
		static void Apply(std::span<const GridTrack> rowDefinitions,
			std::span<const GridTrack> columnDefinitions,
			const std::array<std::array<Wnd*, Cols>, Rows>& cells,
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			Wnd* raw[Rows][Cols]{};
			for (std::size_t r = 0; r < Rows; ++r)
				for (std::size_t c = 0; c < Cols; ++c)
					raw[r][c] = cells[r][c];
			Apply(rowDefinitions, columnDefinitions, raw, totalWidth, totalHeight, options);
		}

		template<std::size_t Rows, std::size_t Cols>
		static void Apply(std::span<const GridTrack> rowDefinitions,
			std::span<const GridTrack> columnDefinitions,
			const std::array<Wnd*, Cols> (&cells)[Rows],
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			Wnd* raw[Rows][Cols]{};
			for (std::size_t r = 0; r < Rows; ++r)
				for (std::size_t c = 0; c < Cols; ++c)
					raw[r][c] = cells[r][c];
			Apply(rowDefinitions, columnDefinitions, raw, totalWidth, totalHeight, options);
		}
	};

	struct VStackLayout
	{
		using Item = StackItem;
		static void Apply(std::span<const StackItem> items,
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			detail::ApplyLinearStack(items, totalWidth, totalHeight, true, options);
		}
	};

	struct HStackLayout
	{
		using Item = StackItem;
		static void Apply(std::span<const StackItem> items,
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			detail::ApplyLinearStack(items, totalWidth, totalHeight, false, options);
		}
	};

	struct DockLayout
	{
		using Item = DockItem;
		using Edge = DockEdge;

		static void Apply(std::span<const DockItem> items,
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			DeferBatch batch(static_cast<INT>(items.size()));
			RECT remaining{
				options.padding,
				options.padding,
				totalWidth - options.padding,
				totalHeight - options.padding
			};
			if (remaining.right < remaining.left) remaining.right = remaining.left;
			if (remaining.bottom < remaining.top) remaining.bottom = remaining.top;

			for (const DockItem& item : items)
			{
				if (!item.wnd || item.edge == DockEdge::Fill) continue;
				const SIZE intrinsic = item.extent > 0 ? SIZE{ 0, 0 } : QueryIntrinsicSize(item.wnd);
				switch (item.edge)
				{
				case DockEdge::Left:
				{
					const INT requested = item.extent > 0 ? item.extent : intrinsic.cx;
					const INT width = MinInt(MaxInt(0, requested), MaxInt(0, remaining.right - remaining.left));
					batch.Place(item.wnd, remaining.left, remaining.top, width,
						MaxInt(0, remaining.bottom - remaining.top));
					remaining.left += width + options.colGap;
					break;
				}
				case DockEdge::Top:
				{
					const INT requested = item.extent > 0 ? item.extent : intrinsic.cy;
					const INT height = MinInt(MaxInt(0, requested), MaxInt(0, remaining.bottom - remaining.top));
					batch.Place(item.wnd, remaining.left, remaining.top,
						MaxInt(0, remaining.right - remaining.left), height);
					remaining.top += height + options.rowGap;
					break;
				}
				case DockEdge::Right:
				{
					const INT requested = item.extent > 0 ? item.extent : intrinsic.cx;
					const INT width = MinInt(MaxInt(0, requested), MaxInt(0, remaining.right - remaining.left));
					batch.Place(item.wnd, remaining.right - width, remaining.top, width,
						MaxInt(0, remaining.bottom - remaining.top));
					remaining.right -= width + options.colGap;
					break;
				}
				case DockEdge::Bottom:
				{
					const INT requested = item.extent > 0 ? item.extent : intrinsic.cy;
					const INT height = MinInt(MaxInt(0, requested), MaxInt(0, remaining.bottom - remaining.top));
					batch.Place(item.wnd, remaining.left, remaining.bottom - height,
						MaxInt(0, remaining.right - remaining.left), height);
					remaining.bottom -= height + options.rowGap;
					break;
				}
				default:
					break;
				}
			}

			const INT fillWidth = MaxInt(0, remaining.right - remaining.left);
			const INT fillHeight = MaxInt(0, remaining.bottom - remaining.top);
			for (const DockItem& item : items)
				if (item.wnd && item.edge == DockEdge::Fill)
					batch.Place(item.wnd, remaining.left, remaining.top, fillWidth, fillHeight);
		}
	};

	struct WrapLayout
	{
		using Item = WrapItem;
		using Direction = Orientation;

		static void Apply(std::span<const WrapItem> items,
			INT totalWidth, INT totalHeight, LayoutOptions options) noexcept
		{
			Apply(items, totalWidth, totalHeight, Orientation::Horizontal, options);
		}

		static void Apply(std::span<const WrapItem> items,
			INT totalWidth, INT totalHeight, Orientation orientation = Orientation::Horizontal,
			LayoutOptions options = {}) noexcept
		{
			DeferBatch batch(static_cast<INT>(items.size()));
			if (orientation == Orientation::Horizontal)
			{
				const INT rightLimit = totalWidth - options.padding;
				INT x = options.padding;
				INT y = options.padding;
				INT lineHeight = 0;
				for (const WrapItem& item : items)
				{
					if (!item.wnd) continue;
					SIZE intrinsic{};
					if (item.width <= 0 || item.height <= 0) intrinsic = QueryIntrinsicSize(item.wnd);
					const INT width = MaxInt(0, item.width > 0 ? item.width : intrinsic.cx);
					const INT height = MaxInt(0, item.height > 0 ? item.height : intrinsic.cy);
					if (x > options.padding && x + width > rightLimit)
					{
						x = options.padding;
						y += lineHeight + options.rowGap;
						lineHeight = 0;
					}
					batch.Place(item.wnd, x, y, width, height);
					x += width + options.colGap;
					lineHeight = MaxInt(lineHeight, height);
				}
			}
			else
			{
				const INT bottomLimit = totalHeight - options.padding;
				INT x = options.padding;
				INT y = options.padding;
				INT lineWidth = 0;
				for (const WrapItem& item : items)
				{
					if (!item.wnd) continue;
					SIZE intrinsic{};
					if (item.width <= 0 || item.height <= 0) intrinsic = QueryIntrinsicSize(item.wnd);
					const INT width = MaxInt(0, item.width > 0 ? item.width : intrinsic.cx);
					const INT height = MaxInt(0, item.height > 0 ? item.height : intrinsic.cy);
					if (y > options.padding && y + height > bottomLimit)
					{
						y = options.padding;
						x += lineWidth + options.colGap;
						lineWidth = 0;
					}
					batch.Place(item.wnd, x, y, width, height);
					y += height + options.rowGap;
					lineWidth = MaxInt(lineWidth, width);
				}
			}
		}
	};

	struct UniformGridLayout
	{
		template<std::size_t Rows, std::size_t Cols>
		static void Apply(Wnd* const (&cells)[Rows][Cols],
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			static_assert(Rows > 0 && Cols > 0);
			const INT rows = static_cast<INT>(Rows);
			const INT columns = static_cast<INT>(Cols);
			const INT availableWidth = detail::MaxInt(0,
				totalWidth - options.padding * 2 - options.colGap * (columns - 1));
			const INT availableHeight = detail::MaxInt(0,
				totalHeight - options.padding * 2 - options.rowGap * (rows - 1));
			const INT baseWidth = availableWidth / columns;
			const INT remainderWidth = availableWidth % columns;
			const INT baseHeight = availableHeight / rows;
			const INT remainderHeight = availableHeight % rows;

			DeferBatch batch(rows * columns);
			INT y = options.padding;
			for (std::size_t r = 0; r < Rows; ++r)
			{
				const INT height = baseHeight + (static_cast<INT>(r) < remainderHeight ? 1 : 0);
				INT x = options.padding;
				for (std::size_t c = 0; c < Cols; ++c)
				{
					const INT width = baseWidth + (static_cast<INT>(c) < remainderWidth ? 1 : 0);
					batch.Place(cells[r][c], x, y, width, height);
					x += width + options.colGap;
				}
				y += height + options.rowGap;
			}
		}

		template<std::size_t Rows, std::size_t Cols>
		static void Apply(const std::array<std::array<Wnd*, Cols>, Rows>& cells,
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			static_assert(Rows > 0 && Cols > 0);
			const INT rows = static_cast<INT>(Rows);
			const INT columns = static_cast<INT>(Cols);
			const INT availableWidth = detail::MaxInt(0,
				totalWidth - options.padding * 2 - options.colGap * (columns - 1));
			const INT availableHeight = detail::MaxInt(0,
				totalHeight - options.padding * 2 - options.rowGap * (rows - 1));
			const INT baseWidth = availableWidth / columns;
			const INT remainderWidth = availableWidth % columns;
			const INT baseHeight = availableHeight / rows;
			const INT remainderHeight = availableHeight % rows;

			DeferBatch batch(rows * columns);
			INT y = options.padding;
			for (std::size_t r = 0; r < Rows; ++r)
			{
				const INT height = baseHeight + (static_cast<INT>(r) < remainderHeight ? 1 : 0);
				INT x = options.padding;
				for (std::size_t c = 0; c < Cols; ++c)
				{
					const INT width = baseWidth + (static_cast<INT>(c) < remainderWidth ? 1 : 0);
					batch.Place(cells[r][c], x, y, width, height);
					x += width + options.colGap;
				}
				y += height + options.rowGap;
			}
		}

		template<std::size_t Rows, std::size_t Cols>
		static void Apply(const std::array<Wnd*, Cols> (&cells)[Rows],
			INT totalWidth, INT totalHeight, LayoutOptions options = {}) noexcept
		{
			Wnd* raw[Rows][Cols]{};
			for (std::size_t r = 0; r < Rows; ++r)
				for (std::size_t c = 0; c < Cols; ++c)
					raw[r][c] = cells[r][c];
			Apply<Rows, Cols>(raw, totalWidth, totalHeight, options);
		}
	};

	struct CanvasLayout
	{
		static void Apply(std::span<const CanvasPin> pins,
			INT totalWidth, INT totalHeight) noexcept
		{
			DeferBatch batch(static_cast<INT>(pins.size()));
			for (const CanvasPin& pin : pins)
			{
				if (!pin.wnd) continue;
				const bool stretchX = pin.left >= 0 && pin.right >= 0;
				const bool stretchY = pin.top >= 0 && pin.bottom >= 0;
				const bool needWidth = !stretchX && pin.width <= 0;
				const bool needHeight = !stretchY && pin.height <= 0;
				SIZE intrinsic{};
				if (needWidth || needHeight) intrinsic = QueryIntrinsicSize(pin.wnd);

				INT x = 0;
				INT width = 0;
				if (stretchX)
				{
					x = pin.left;
					width = detail::MaxInt(0, totalWidth - pin.right - pin.left);
				}
				else if (pin.right >= 0)
				{
					width = detail::MaxInt(0, pin.width > 0 ? pin.width : intrinsic.cx);
					x = totalWidth - pin.right - width;
				}
				else
				{
					x = detail::MaxInt(0, pin.left);
					width = detail::MaxInt(0, pin.width > 0 ? pin.width : intrinsic.cx);
				}

				INT y = 0;
				INT height = 0;
				if (stretchY)
				{
					y = pin.top;
					height = detail::MaxInt(0, totalHeight - pin.bottom - pin.top);
				}
				else if (pin.bottom >= 0)
				{
					height = detail::MaxInt(0, pin.height > 0 ? pin.height : intrinsic.cy);
					y = totalHeight - pin.bottom - height;
				}
				else
				{
					y = detail::MaxInt(0, pin.top);
					height = detail::MaxInt(0, pin.height > 0 ? pin.height : intrinsic.cy);
				}

				batch.Place(pin.wnd, x, y, width, height);
			}
		}
	};
}
