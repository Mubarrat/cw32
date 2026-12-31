#pragma once

#include "layouts.h"
#include "wnd_impl.h"

#include <array>
#include <cstddef>
#include <span>

namespace cw32
{
	CW32_IMPORT(BOOL, ReleaseCapture, ReleaseCapture, 0, ());

	inline constexpr UINT_PTR IDC_SIZEWE = 32644u;
	inline constexpr UINT_PTR IDC_SIZENS = 32645u;

	struct GridSplitModel
	{
		std::span<GridTrack> rows{};
		std::span<GridTrack> cols{};
		std::span<Wnd*> cells{};
		std::size_t rowCount{};
		std::size_t colCount{};
		LayoutOptions options{};
	};

	struct StackSplitModel
	{
		Orientation orientation = Orientation::Horizontal;
		std::span<StackItem> items{};
		INT gap = 0;
		INT padding = 0;
	};

	struct SplitLayoutModel
	{
		enum class Kind : unsigned char
		{
			None,
			Grid,
			Stack
		};

		Kind kind = Kind::None;
		GridSplitModel grid{};
		StackSplitModel stack{};

		SplitLayoutModel() noexcept = default;
		SplitLayoutModel(const GridSplitModel& gridModel) noexcept
			: kind(Kind::Grid), grid(gridModel) {}
		SplitLayoutModel(const StackSplitModel& stackModel) noexcept
			: kind(Kind::Stack), stack(stackModel) {}
	};

	template<std::size_t Rows = 0, std::size_t Cols = 0>
	class SplitContainer : public WndImpl<>
	{
		static_assert((Rows == 0 && Cols == 0) || (Rows > 0 && Cols > 0));

		static constexpr bool StaticGrid = Rows > 0 && Cols > 0;
		static constexpr std::size_t StorageRows = Rows > 0 ? Rows : 1;
		static constexpr std::size_t StorageCols = Cols > 0 ? Cols : 1;
		static constexpr std::size_t inlineTrackLimit = 32;

		std::array<GridTrack, Rows> m_rows_{};
		std::array<GridTrack, Cols> m_cols_{};
		Wnd* m_cells_[StorageRows][StorageCols]{};
		LayoutOptions m_opts_{};
		INT m_staticRowPos_[StorageRows + 1]{};
		INT m_staticColPos_[StorageCols + 1]{};
		GridTrack m_staticRowRestore_[StorageRows]{};
		GridTrack m_staticColRestore_[StorageCols]{};
		bool m_staticRowCollapsed_[StorageRows]{};
		bool m_staticColCollapsed_[StorageCols]{};

		SplitLayoutModel m_model_{};
		bool m_dynamic_{};

		std::array<INT, inlineTrackLimit + 1> m_inlineRowPos_{};
		std::array<INT, inlineTrackLimit + 1> m_inlineColPos_{};
		std::array<INT, inlineTrackLimit> m_inlineRowSizes_{};
		std::array<INT, inlineTrackLimit> m_inlineColSizes_{};
		std::array<GridTrack, inlineTrackLimit> m_inlineRowRestore_{};
		std::array<GridTrack, inlineTrackLimit> m_inlineColRestore_{};
		std::array<bool, inlineTrackLimit> m_inlineRowCollapsed_{};
		std::array<bool, inlineTrackLimit> m_inlineColCollapsed_{};
		VirtualWndArena m_largeTrackArena_{};
		INT* m_dynRowPos_{ m_inlineRowPos_.data() };
		INT* m_dynColPos_{ m_inlineColPos_.data() };
		INT* m_dynRowSizes_{ m_inlineRowSizes_.data() };
		INT* m_dynColSizes_{ m_inlineColSizes_.data() };
		GridTrack* m_dynRowRestore_{ m_inlineRowRestore_.data() };
		GridTrack* m_dynColRestore_{ m_inlineColRestore_.data() };
		bool* m_dynRowCollapsed_{ m_inlineRowCollapsed_.data() };
		bool* m_dynColCollapsed_{ m_inlineColCollapsed_.data() };
		std::size_t m_cacheRowCount_{};
		std::size_t m_cacheColCount_{};
		bool m_cacheUsesArena_{};
		bool m_cacheNeedsReset_{ true };

		INT m_width_{};
		INT m_height_{};
		INT m_minPaneSize_{};
		UINT_PTR m_hoverCursor_{};
		bool m_dragging_{};
		enum class DragAxis : unsigned char { None, Column, Row };
		DragAxis m_dragAxis_{ DragAxis::None };
		std::size_t m_dragBoundary_{};
		INT m_dragOrigin_{};
		INT m_dragLeadingStart_{};
		INT m_dragTrailingStart_{};

		struct GapHit
		{
			UINT_PTR cursor{};
			DragAxis axis{ DragAxis::None };
			std::size_t boundary{};
		};

		struct ActiveMetrics
		{
			const INT* rowPos{};
			const INT* colPos{};
			std::size_t rowCount{};
			std::size_t colCount{};
			INT rowGap{};
			INT colGap{};
			INT padding{};
			bool stack{};
			Orientation orientation{ Orientation::Horizontal };
		};

		[[nodiscard]] ActiveMetrics Metrics() const noexcept
		{
			if (!m_dynamic_)
			{
				if constexpr (StaticGrid)
				{
					return { m_staticRowPos_, m_staticColPos_, Rows, Cols,
						m_opts_.rowGap, m_opts_.colGap, m_opts_.padding,
						false, Orientation::Horizontal };
				}
				else
					return {};
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Grid)
			{
				const auto& grid = m_model_.grid;
				return { m_dynRowPos_, m_dynColPos_, grid.rowCount, grid.colCount,
					grid.options.rowGap, grid.options.colGap, grid.options.padding,
					false, Orientation::Horizontal };
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Stack)
			{
				const auto& stack = m_model_.stack;
				const std::size_t count = stack.items.size();
				if (stack.orientation == Orientation::Horizontal)
				{
					return { nullptr, m_dynColPos_, 0, count,
						0, stack.gap, stack.padding, true, Orientation::Horizontal };
				}
				return { m_dynRowPos_, nullptr, count, 0,
					stack.gap, 0, stack.padding, true, Orientation::Vertical };
			}

			return {};
		}

		[[nodiscard]] INT LeadingExtent(DragAxis axis, std::size_t boundary) const noexcept
		{
			const ActiveMetrics metrics = Metrics();
			if (axis == DragAxis::Column)
			{
				if (!metrics.colPos || boundary == 0 || boundary >= metrics.colCount) return 0;
				return detail::MaxInt(0, metrics.colPos[boundary] - metrics.colGap -
					metrics.colPos[boundary - 1]);
			}
			if (!metrics.rowPos || boundary == 0 || boundary >= metrics.rowCount) return 0;
			return detail::MaxInt(0, metrics.rowPos[boundary] - metrics.rowGap -
				metrics.rowPos[boundary - 1]);
		}

		[[nodiscard]] INT TrailingExtent(DragAxis axis, std::size_t boundary) const noexcept
		{
			const ActiveMetrics metrics = Metrics();
			if (axis == DragAxis::Column)
			{
				if (!metrics.colPos || boundary == 0 || boundary >= metrics.colCount) return 0;
				const INT edge = metrics.colPos[boundary + 1] -
					(boundary + 1 < metrics.colCount ? metrics.colGap : 0);
				return detail::MaxInt(0, edge - metrics.colPos[boundary]);
			}
			if (!metrics.rowPos || boundary == 0 || boundary >= metrics.rowCount) return 0;
			const INT edge = metrics.rowPos[boundary + 1] -
				(boundary + 1 < metrics.rowCount ? metrics.rowGap : 0);
			return detail::MaxInt(0, edge - metrics.rowPos[boundary]);
		}

		[[nodiscard]] GapHit FindGap(INT x, INT y) const noexcept
		{
			if (m_width_ <= 0 || m_height_ <= 0) return {};
			const ActiveMetrics metrics = Metrics();
			if (metrics.colGap > 0 && metrics.colPos && metrics.colCount > 1 &&
				y >= metrics.padding && y <= m_height_ - metrics.padding)
			{
				for (std::size_t c = 1; c < metrics.colCount; ++c)
				{
					const INT end = metrics.colPos[c];
					const INT start = end - metrics.colGap;
					if (x >= start && x <= end) return { IDC_SIZEWE, DragAxis::Column, c };
				}
			}
			if (metrics.rowGap > 0 && metrics.rowPos && metrics.rowCount > 1 &&
				x >= metrics.padding && x <= m_width_ - metrics.padding)
			{
				for (std::size_t r = 1; r < metrics.rowCount; ++r)
				{
					const INT end = metrics.rowPos[r];
					const INT start = end - metrics.rowGap;
					if (y >= start && y <= end) return { IDC_SIZENS, DragAxis::Row, r };
				}
			}
			return {};
		}

		[[nodiscard]] GridTrack* LeadingTrack(DragAxis axis, std::size_t boundary) noexcept
		{
			if (!m_dynamic_)
			{
				if constexpr (StaticGrid)
				{
					if (axis == DragAxis::Column)
						return boundary > 0 && boundary < Cols ? &m_cols_[boundary - 1] : nullptr;
					return boundary > 0 && boundary < Rows ? &m_rows_[boundary - 1] : nullptr;
				}
				else
					return nullptr;
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Grid)
			{
				auto& grid = m_model_.grid;
				if (axis == DragAxis::Column)
				{
					return boundary > 0 && boundary < grid.colCount && boundary - 1 < grid.cols.size()
						? &grid.cols[boundary - 1] : nullptr;
				}
				return boundary > 0 && boundary < grid.rowCount && boundary - 1 < grid.rows.size()
					? &grid.rows[boundary - 1] : nullptr;
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Stack)
			{
				auto& stack = m_model_.stack;
				const bool horizontal = stack.orientation == Orientation::Horizontal;
				if (horizontal != (axis == DragAxis::Column)) return nullptr;
				if (boundary == 0 || boundary >= stack.items.size()) return nullptr;
				return &stack.items[boundary - 1].size;
			}
			return nullptr;
		}

		[[nodiscard]] GridTrack* TrailingTrack(DragAxis axis, std::size_t boundary) noexcept
		{
			if (!m_dynamic_)
			{
				if constexpr (StaticGrid)
				{
					if (axis == DragAxis::Column)
						return boundary > 0 && boundary < Cols ? &m_cols_[boundary] : nullptr;
					return boundary > 0 && boundary < Rows ? &m_rows_[boundary] : nullptr;
				}
				else
					return nullptr;
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Grid)
			{
				auto& grid = m_model_.grid;
				if (axis == DragAxis::Column)
				{
					return boundary > 0 && boundary < grid.colCount && boundary < grid.cols.size()
						? &grid.cols[boundary] : nullptr;
				}
				return boundary > 0 && boundary < grid.rowCount && boundary < grid.rows.size()
					? &grid.rows[boundary] : nullptr;
			}

			if (m_model_.kind == SplitLayoutModel::Kind::Stack)
			{
				auto& stack = m_model_.stack;
				const bool horizontal = stack.orientation == Orientation::Horizontal;
				if (horizontal != (axis == DragAxis::Column)) return nullptr;
				if (boundary == 0 || boundary >= stack.items.size()) return nullptr;
				return &stack.items[boundary].size;
			}
			return nullptr;
		}

		[[nodiscard]] bool* CollapsedFlag(DragAxis axis, std::size_t boundary) noexcept
		{
			if (!m_dynamic_)
			{
				if constexpr (StaticGrid)
				{
					if (axis == DragAxis::Column)
						return boundary < Cols ? &m_staticColCollapsed_[boundary] : nullptr;
					return boundary < Rows ? &m_staticRowCollapsed_[boundary] : nullptr;
				}
				else
					return nullptr;
			}
			if (axis == DragAxis::Column)
			{
				return m_dynColCollapsed_ && boundary < m_cacheColCount_
					? &m_dynColCollapsed_[boundary] : nullptr;
			}
			return m_dynRowCollapsed_ && boundary < m_cacheRowCount_
				? &m_dynRowCollapsed_[boundary] : nullptr;
		}

		[[nodiscard]] GridTrack* RestoreSlot(DragAxis axis, std::size_t boundary) noexcept
		{
			if (!m_dynamic_)
			{
				if constexpr (StaticGrid)
				{
					if (axis == DragAxis::Column)
						return boundary < Cols ? &m_staticColRestore_[boundary] : nullptr;
					return boundary < Rows ? &m_staticRowRestore_[boundary] : nullptr;
				}
				else
					return nullptr;
			}
			if (axis == DragAxis::Column)
			{
				return m_dynColRestore_ && boundary < m_cacheColCount_
					? &m_dynColRestore_[boundary] : nullptr;
			}
			return m_dynRowRestore_ && boundary < m_cacheRowCount_
				? &m_dynRowRestore_[boundary] : nullptr;
		}

		void ResetDynamicCache() noexcept
		{
			m_largeTrackArena_.Reset();
			m_cacheUsesArena_ = false;
			m_cacheNeedsReset_ = true;
			m_cacheRowCount_ = 0;
			m_cacheColCount_ = 0;
			m_dynRowPos_ = m_inlineRowPos_.data();
			m_dynColPos_ = m_inlineColPos_.data();
			m_dynRowSizes_ = m_inlineRowSizes_.data();
			m_dynColSizes_ = m_inlineColSizes_.data();
			m_dynRowRestore_ = m_inlineRowRestore_.data();
			m_dynColRestore_ = m_inlineColRestore_.data();
			m_dynRowCollapsed_ = m_inlineRowCollapsed_.data();
			m_dynColCollapsed_ = m_inlineColCollapsed_.data();
		}

		[[nodiscard]] bool PrepareDynamicCache(std::size_t rowCount, std::size_t colCount) noexcept
		{
			const bool useInline = rowCount <= inlineTrackLimit && colCount <= inlineTrackLimit;
			if (useInline)
			{
				if (m_cacheUsesArena_)
				{
					m_largeTrackArena_.Reset();
					m_cacheUsesArena_ = false;
				}
				m_dynRowPos_ = m_inlineRowPos_.data();
				m_dynColPos_ = m_inlineColPos_.data();
				m_dynRowSizes_ = m_inlineRowSizes_.data();
				m_dynColSizes_ = m_inlineColSizes_.data();
				m_dynRowRestore_ = m_inlineRowRestore_.data();
				m_dynColRestore_ = m_inlineColRestore_.data();
				m_dynRowCollapsed_ = m_inlineRowCollapsed_.data();
				m_dynColCollapsed_ = m_inlineColCollapsed_.data();
				if (m_cacheNeedsReset_ || m_cacheRowCount_ != rowCount || m_cacheColCount_ != colCount)
				{
					for (std::size_t i = 0; i <= rowCount && i < m_inlineRowPos_.size(); ++i)
						m_dynRowPos_[i] = 0;
					for (std::size_t i = 0; i <= colCount && i < m_inlineColPos_.size(); ++i)
						m_dynColPos_[i] = 0;
					for (std::size_t i = 0; i < rowCount && i < inlineTrackLimit; ++i)
					{
						m_dynRowSizes_[i] = 0;
						m_dynRowRestore_[i] = GridTrack{};
						m_dynRowCollapsed_[i] = false;
					}
					for (std::size_t i = 0; i < colCount && i < inlineTrackLimit; ++i)
					{
						m_dynColSizes_[i] = 0;
						m_dynColRestore_[i] = GridTrack{};
						m_dynColCollapsed_[i] = false;
					}
					m_cacheRowCount_ = rowCount;
					m_cacheColCount_ = colCount;
					m_cacheNeedsReset_ = false;
				}
				return true;
			}

			if (m_cacheUsesArena_ && !m_cacheNeedsReset_ &&
				m_cacheRowCount_ == rowCount && m_cacheColCount_ == colCount)
				return true;

			m_largeTrackArena_.Reset();
			m_cacheUsesArena_ = false;
			const std::size_t rowPosCount = rowCount + 1;
			const std::size_t colPosCount = colCount + 1;
			const std::size_t totalBytes =
				(rowPosCount + colPosCount + rowCount + colCount) * sizeof(INT) +
				(rowCount + colCount) * sizeof(GridTrack) +
				(rowCount + colCount) * sizeof(bool) + alignof(GridTrack) + 16;
			if (!m_largeTrackArena_.Reserve(totalBytes)) return false;

			auto* rowPos = static_cast<INT*>(m_largeTrackArena_.AllocateBytes(
				rowPosCount * sizeof(INT), alignof(INT)));
			auto* colPos = static_cast<INT*>(m_largeTrackArena_.AllocateBytes(
				colPosCount * sizeof(INT), alignof(INT)));
			INT* rowSizes = nullptr;
			INT* colSizes = nullptr;
			GridTrack* rowRestore = nullptr;
			GridTrack* colRestore = nullptr;
			bool* rowCollapsed = nullptr;
			bool* colCollapsed = nullptr;
			if (rowCount > 0)
			{
				rowSizes = static_cast<INT*>(m_largeTrackArena_.AllocateBytes(
					rowCount * sizeof(INT), alignof(INT)));
				rowRestore = static_cast<GridTrack*>(m_largeTrackArena_.AllocateBytes(
					rowCount * sizeof(GridTrack), alignof(GridTrack)));
				rowCollapsed = static_cast<bool*>(m_largeTrackArena_.AllocateBytes(
					rowCount * sizeof(bool), alignof(bool)));
			}
			if (colCount > 0)
			{
				colSizes = static_cast<INT*>(m_largeTrackArena_.AllocateBytes(
					colCount * sizeof(INT), alignof(INT)));
				colRestore = static_cast<GridTrack*>(m_largeTrackArena_.AllocateBytes(
					colCount * sizeof(GridTrack), alignof(GridTrack)));
				colCollapsed = static_cast<bool*>(m_largeTrackArena_.AllocateBytes(
					colCount * sizeof(bool), alignof(bool)));
			}
			if (!rowPos || !colPos
				|| (rowCount > 0 && (!rowSizes || !rowRestore || !rowCollapsed))
				|| (colCount > 0 && (!colSizes || !colRestore || !colCollapsed)))
			{
				m_largeTrackArena_.Reset();
				return false;
			}
			for (std::size_t i = 0; i < rowPosCount; ++i) rowPos[i] = 0;
			for (std::size_t i = 0; i < colPosCount; ++i) colPos[i] = 0;
			for (std::size_t i = 0; i < rowCount; ++i)
			{
				rowSizes[i] = 0;
				rowRestore[i] = GridTrack{};
				rowCollapsed[i] = false;
			}
			for (std::size_t i = 0; i < colCount; ++i)
			{
				colSizes[i] = 0;
				colRestore[i] = GridTrack{};
				colCollapsed[i] = false;
			}
			m_dynRowPos_ = rowPos;
			m_dynColPos_ = colPos;
			m_dynRowSizes_ = rowSizes;
			m_dynColSizes_ = colSizes;
			m_dynRowRestore_ = rowRestore;
			m_dynColRestore_ = colRestore;
			m_dynRowCollapsed_ = rowCollapsed;
			m_dynColCollapsed_ = colCollapsed;
			m_cacheUsesArena_ = true;
			m_cacheRowCount_ = rowCount;
			m_cacheColCount_ = colCount;
			m_cacheNeedsReset_ = false;
			return true;
		}

		void NormalizeDynamicModel() noexcept
		{
			if (m_model_.kind != SplitLayoutModel::Kind::Grid) return;
			auto& grid = m_model_.grid;
			if (grid.rowCount == 0) grid.rowCount = grid.rows.size();
			if (grid.colCount == 0) grid.colCount = grid.cols.size();
			if (grid.rowCount == 0 && grid.colCount > 0 && !grid.cells.empty())
				grid.rowCount = grid.cells.size() / grid.colCount;
			if (grid.colCount == 0 && grid.rowCount > 0 && !grid.cells.empty())
				grid.colCount = grid.cells.size() / grid.rowCount;
		}

		template<class TrackAt>
		static void DistributeStarsRuntime(TrackAt&& trackAt, INT* sizes,
			std::size_t count, INT starSpace) noexcept
		{
			if (starSpace < 0) starSpace = 0;
			double weightSum = 0.0;
			std::size_t starCount = 0;
			std::size_t lastStar = 0;
			std::size_t lastPositiveStar = 0;
			bool hasPositive = false;
			for (std::size_t i = 0; i < count; ++i)
			{
				const GridTrack track = trackAt(i);
				if (track.kind != GridTrack::Kind::Star) continue;
				++starCount;
				lastStar = i;
				const double weight = track.weight > 0.0f ? static_cast<double>(track.weight) : 0.0;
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
			for (std::size_t i = 0; i < count; ++i)
			{
				const GridTrack track = trackAt(i);
				if (track.kind != GridTrack::Kind::Star) continue;
				const double weight = equalFallback
					? 1.0
					: (track.weight > 0.0f ? static_cast<double>(track.weight) : 0.0);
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

		void ApplyDynamicGrid() noexcept
		{
			auto& model = m_model_.grid;
			const std::size_t rowCount = model.rowCount;
			const std::size_t colCount = model.colCount;
			if (rowCount == 0 || colCount == 0) return;
			if (!PrepareDynamicCache(rowCount, colCount)) return;

			auto rowTrack = [&](std::size_t i) -> GridTrack
			{
				return i < model.rows.size() ? model.rows[i] : GridTrack::Auto();
			};
			auto colTrack = [&](std::size_t i) -> GridTrack
			{
				return i < model.cols.size() ? model.cols[i] : GridTrack::Auto();
			};
			auto cellAt = [&](std::size_t row, std::size_t column) -> Wnd*
			{
				const std::size_t index = row * colCount + column;
				return index < model.cells.size() ? model.cells[index] : nullptr;
			};

			for (std::size_t r = 0; r < rowCount; ++r)
			{
				const GridTrack track = rowTrack(r);
				m_dynRowSizes_[r] = track.kind == GridTrack::Kind::Pixel
					? detail::MaxInt(0, track.pixels) : 0;
			}
			for (std::size_t c = 0; c < colCount; ++c)
			{
				const GridTrack track = colTrack(c);
				m_dynColSizes_[c] = track.kind == GridTrack::Kind::Pixel
					? detail::MaxInt(0, track.pixels) : 0;
			}

			for (std::size_t r = 0; r < rowCount; ++r)
			{
				for (std::size_t c = 0; c < colCount; ++c)
				{
					Wnd* value = cellAt(r, c);
					if (!value) continue;
					if (c > 0 && cellAt(r, c - 1) == value) continue;
					if (r > 0 && cellAt(r - 1, c) == value) continue;

					std::size_t lastColumn = c;
					while (lastColumn + 1 < colCount && cellAt(r, lastColumn + 1) == value)
						++lastColumn;
					std::size_t lastRow = r;
					while (lastRow + 1 < rowCount)
					{
						bool matches = true;
						for (std::size_t k = c; k <= lastColumn; ++k)
							if (cellAt(lastRow + 1, k) != value) { matches = false; break; }
						if (!matches) break;
						++lastRow;
					}

					std::size_t autoColumns = 0;
					INT existingWidth = 0;
					for (std::size_t k = c; k <= lastColumn; ++k)
					{
						if (colTrack(k).kind == GridTrack::Kind::Auto) ++autoColumns;
						else existingWidth += m_dynColSizes_[k];
					}
					std::size_t autoRows = 0;
					INT existingHeight = 0;
					for (std::size_t k = r; k <= lastRow; ++k)
					{
						if (rowTrack(k).kind == GridTrack::Kind::Auto) ++autoRows;
						else existingHeight += m_dynRowSizes_[k];
					}
					const SIZE intrinsic = (autoColumns > 0 || autoRows > 0)
						? QueryIntrinsicSize(value) : SIZE{ 0, 0 };
					if (autoColumns > 0)
					{
						INT existingAuto = 0;
						for (std::size_t k = c; k <= lastColumn; ++k)
							if (colTrack(k).kind == GridTrack::Kind::Auto)
								existingAuto += m_dynColSizes_[k];
						INT needed = intrinsic.cx - existingWidth - existingAuto;
						if (needed > 0)
						{
							const INT count = static_cast<INT>(autoColumns);
							const INT share = (needed + count - 1) / count;
							for (std::size_t k = c; k <= lastColumn; ++k)
								if (colTrack(k).kind == GridTrack::Kind::Auto)
									m_dynColSizes_[k] += share;
						}
					}
					if (autoRows > 0)
					{
						INT existingAuto = 0;
						for (std::size_t k = r; k <= lastRow; ++k)
							if (rowTrack(k).kind == GridTrack::Kind::Auto)
								existingAuto += m_dynRowSizes_[k];
						INT needed = intrinsic.cy - existingHeight - existingAuto;
						if (needed > 0)
						{
							const INT count = static_cast<INT>(autoRows);
							const INT share = (needed + count - 1) / count;
							for (std::size_t k = r; k <= lastRow; ++k)
								if (rowTrack(k).kind == GridTrack::Kind::Auto)
									m_dynRowSizes_[k] += share;
						}
					}
				}
			}

			const INT availableWidth = detail::MaxInt(0,
				m_width_ - model.options.padding * 2
				- model.options.colGap * static_cast<INT>(colCount - 1));
			const INT availableHeight = detail::MaxInt(0,
				m_height_ - model.options.padding * 2
				- model.options.rowGap * static_cast<INT>(rowCount - 1));
			INT nonStarWidth = 0;
			INT nonStarHeight = 0;
			for (std::size_t c = 0; c < colCount; ++c)
				if (colTrack(c).kind != GridTrack::Kind::Star) nonStarWidth += m_dynColSizes_[c];
			for (std::size_t r = 0; r < rowCount; ++r)
				if (rowTrack(r).kind != GridTrack::Kind::Star) nonStarHeight += m_dynRowSizes_[r];
			DistributeStarsRuntime(colTrack, m_dynColSizes_, colCount, availableWidth - nonStarWidth);
			DistributeStarsRuntime(rowTrack, m_dynRowSizes_, rowCount, availableHeight - nonStarHeight);

			m_dynColPos_[0] = model.options.padding;
			for (std::size_t c = 0; c < colCount; ++c)
				m_dynColPos_[c + 1] = m_dynColPos_[c] + m_dynColSizes_[c] +
					(c + 1 < colCount ? model.options.colGap : 0);
			m_dynRowPos_[0] = model.options.padding;
			for (std::size_t r = 0; r < rowCount; ++r)
				m_dynRowPos_[r + 1] = m_dynRowPos_[r] + m_dynRowSizes_[r] +
					(r + 1 < rowCount ? model.options.rowGap : 0);

			DeferBatch batch(static_cast<INT>(rowCount * colCount));
			for (std::size_t r = 0; r < rowCount; ++r)
			{
				for (std::size_t c = 0; c < colCount; ++c)
				{
					Wnd* value = cellAt(r, c);
					if (!value) continue;
					if (c > 0 && cellAt(r, c - 1) == value) continue;
					if (r > 0 && cellAt(r - 1, c) == value) continue;

					std::size_t lastColumn = c;
					while (lastColumn + 1 < colCount && cellAt(r, lastColumn + 1) == value)
						++lastColumn;
					std::size_t lastRow = r;
					while (lastRow + 1 < rowCount)
					{
						bool matches = true;
						for (std::size_t k = c; k <= lastColumn; ++k)
							if (cellAt(lastRow + 1, k) != value) { matches = false; break; }
						if (!matches) break;
						++lastRow;
					}
					const INT left = m_dynColPos_[c];
					const INT right = m_dynColPos_[lastColumn + 1] -
						(lastColumn + 1 < colCount ? model.options.colGap : 0);
					const INT top = m_dynRowPos_[r];
					const INT bottom = m_dynRowPos_[lastRow + 1] -
						(lastRow + 1 < rowCount ? model.options.rowGap : 0);
					batch.Place(value, left, top,
						detail::MaxInt(0, right - left), detail::MaxInt(0, bottom - top));
				}
			}
		}

		void ApplyDynamicStack() noexcept
		{
			auto& model = m_model_.stack;
			const std::size_t count = model.items.size();
			if (count == 0) return;
			const bool horizontal = model.orientation == Orientation::Horizontal;
			const std::size_t rowCount = horizontal ? 0 : count;
			const std::size_t colCount = horizontal ? count : 0;
			if (!PrepareDynamicCache(rowCount, colCount)) return;

			INT* positions = horizontal ? m_dynColPos_ : m_dynRowPos_;
			INT* sizes = horizontal ? m_dynColSizes_ : m_dynRowSizes_;
			const INT totalPrimary = horizontal ? m_width_ : m_height_;
			const INT totalCross = horizontal ? m_height_ : m_width_;
			const INT innerPrimary = detail::MaxInt(0, totalPrimary - model.padding * 2);
			const INT innerCross = detail::MaxInt(0, totalCross - model.padding * 2);
			const INT gap = detail::MaxInt(0, model.gap);
			const INT gaps = count > 1 ? gap * static_cast<INT>(count - 1) : 0;
			const INT available = detail::MaxInt(0, innerPrimary - gaps);

			INT usedPrimary = 0;
			for (std::size_t i = 0; i < count; ++i)
			{
				const GridTrack track = model.items[i].size;
				if (track.kind == GridTrack::Kind::Pixel)
					sizes[i] = detail::MaxInt(0, track.pixels);
				else if (track.kind == GridTrack::Kind::Auto)
				{
					const SIZE intrinsic = QueryIntrinsicSize(model.items[i].wnd);
					sizes[i] = detail::MaxInt(0, horizontal ? intrinsic.cx : intrinsic.cy);
				}
				else
					sizes[i] = 0;
				if (track.kind != GridTrack::Kind::Star) usedPrimary += sizes[i];
			}

			DistributeStarsRuntime(
				[&](std::size_t i) -> GridTrack { return model.items[i].size; },
				sizes, count, detail::MaxInt(0, available - usedPrimary));

			DeferBatch batch(static_cast<INT>(count));
			INT cursor = model.padding;
			positions[0] = model.padding;
			for (std::size_t i = 0; i < count; ++i)
			{
				positions[i] = cursor;
				const INT primarySize = sizes[i];
				if (horizontal)
					batch.Place(model.items[i].wnd, cursor, model.padding, primarySize, innerCross);
				else
					batch.Place(model.items[i].wnd, model.padding, cursor, innerCross, primarySize);
				cursor += primarySize;
				if (i + 1 < count) cursor += gap;
			}
			positions[count] = cursor;
		}

	public:
		SplitContainer() noexcept = default;
		SplitContainer(const SplitContainer&) = delete;
		SplitContainer& operator=(const SplitContainer&) = delete;

		template<class Derived>
		[[nodiscard]] static bool ConfigureClass(WNDCLASSEXW& windowClass) noexcept
		{
			windowClass.style |= 0x0008u; // CS_DBLCLKS
			return true;
		}

		[[nodiscard]] static constexpr std::size_t RowCount() noexcept { return Rows; }
		[[nodiscard]] static constexpr std::size_t ColumnCount() noexcept { return Cols; }

		[[nodiscard]] std::array<GridTrack, Rows>& RowTracks() noexcept { return m_rows_; }
		[[nodiscard]] const std::array<GridTrack, Rows>& RowTracks() const noexcept { return m_rows_; }
		[[nodiscard]] std::array<GridTrack, Cols>& ColTracks() noexcept { return m_cols_; }
		[[nodiscard]] const std::array<GridTrack, Cols>& ColTracks() const noexcept { return m_cols_; }
		[[nodiscard]] std::array<GridTrack, Cols>& ColumnTracks() noexcept { return m_cols_; }
		[[nodiscard]] const std::array<GridTrack, Cols>& ColumnTracks() const noexcept { return m_cols_; }
		[[nodiscard]] GridTrack& RowTrack(std::size_t index) noexcept { return m_rows_[index]; }
		[[nodiscard]] const GridTrack& RowTrack(std::size_t index) const noexcept { return m_rows_[index]; }
		[[nodiscard]] GridTrack& ColumnTrack(std::size_t index) noexcept { return m_cols_[index]; }
		[[nodiscard]] const GridTrack& ColumnTrack(std::size_t index) const noexcept { return m_cols_[index]; }
		[[nodiscard]] GridTrack& ColTrack(std::size_t index) noexcept { return m_cols_[index]; }
		[[nodiscard]] const GridTrack& ColTrack(std::size_t index) const noexcept { return m_cols_[index]; }
		void SetRowTrack(std::size_t index, GridTrack track) noexcept { m_rows_[index] = track; }
		void SetColumnTrack(std::size_t index, GridTrack track) noexcept { m_cols_[index] = track; }
		void SetColTrack(std::size_t index, GridTrack track) noexcept { m_cols_[index] = track; }

		[[nodiscard]] Wnd*& Cell(std::size_t row, std::size_t column) noexcept
			{ return m_cells_[row][column]; }
		[[nodiscard]] Wnd* Cell(std::size_t row, std::size_t column) const noexcept
			{ return m_cells_[row][column]; }
		void SetCell(std::size_t row, std::size_t column, Wnd* window) noexcept
			{ m_cells_[row][column] = window; }
		[[nodiscard]] auto& Cells() noexcept { return m_cells_; }
		[[nodiscard]] const auto& Cells() const noexcept { return m_cells_; }

		[[nodiscard]] LayoutOptions& Options() noexcept { return m_opts_; }
		[[nodiscard]] const LayoutOptions& Options() const noexcept { return m_opts_; }
		void SetOptions(LayoutOptions options) noexcept { m_opts_ = options; }

		[[nodiscard]] const INT* RowPositions() const noexcept
		{
			if (m_dynamic_) return m_dynRowPos_;
			return m_staticRowPos_;
		}
		[[nodiscard]] const INT* ColPositions() const noexcept
		{
			if (m_dynamic_) return m_dynColPos_;
			return m_staticColPos_;
		}
		[[nodiscard]] const INT* ColumnPositions() const noexcept { return ColPositions(); }
		[[nodiscard]] INT Width() const noexcept { return m_width_; }
		[[nodiscard]] INT Height() const noexcept { return m_height_; }
		[[nodiscard]] bool IsDragging() const noexcept { return m_dragging_; }
		[[nodiscard]] bool IsDynamic() const noexcept { return m_dynamic_; }
		[[nodiscard]] INT MinPaneSize() const noexcept { return m_minPaneSize_; }
		[[nodiscard]] INT& MinPaneSize() noexcept { return m_minPaneSize_; }
		void SetMinPaneSize(INT value) noexcept { m_minPaneSize_ = detail::MaxInt(0, value); }
		[[nodiscard]] UINT_PTR HoverCursor() const noexcept { return m_hoverCursor_; }
		[[nodiscard]] SplitLayoutModel& LayoutModel() noexcept { return m_model_; }
		[[nodiscard]] const SplitLayoutModel& LayoutModel() const noexcept { return m_model_; }

		void SetLayout(const GridSplitModel& model) noexcept
		{
			m_dynamic_ = true;
			m_model_ = SplitLayoutModel(model);
			NormalizeDynamicModel();
			ResetDynamicCache();
			if (m_width_ == 0 && m_height_ == 0)
			{
				if (auto* window = Handle())
				{
					RECT rect{};
					if (window->GetClientRect(&rect))
					{
						m_width_ = detail::MaxInt(0, rect.right - rect.left);
						m_height_ = detail::MaxInt(0, rect.bottom - rect.top);
					}
				}
			}
			ApplyLayout(m_width_, m_height_);
		}

		void SetLayout(const StackSplitModel& model) noexcept
		{
			m_dynamic_ = true;
			m_model_ = SplitLayoutModel(model);
			ResetDynamicCache();
			if (m_width_ == 0 && m_height_ == 0)
			{
				if (auto* window = Handle())
				{
					RECT rect{};
					if (window->GetClientRect(&rect))
					{
						m_width_ = detail::MaxInt(0, rect.right - rect.left);
						m_height_ = detail::MaxInt(0, rect.bottom - rect.top);
					}
				}
			}
			ApplyLayout(m_width_, m_height_);
		}

		void SetLayout(const SplitLayoutModel& model) noexcept
		{
			m_dynamic_ = true;
			m_model_ = model;
			NormalizeDynamicModel();
			ResetDynamicCache();
			if (m_width_ == 0 && m_height_ == 0)
			{
				if (auto* window = Handle())
				{
					RECT rect{};
					if (window->GetClientRect(&rect))
					{
						m_width_ = detail::MaxInt(0, rect.right - rect.left);
						m_height_ = detail::MaxInt(0, rect.bottom - rect.top);
					}
				}
			}
			ApplyLayout(m_width_, m_height_);
		}

		template<std::size_t RowCount, std::size_t ColCount>
		void SetLayout(std::span<GridTrack> rows, std::span<GridTrack> cols,
			Wnd* (&cells)[RowCount][ColCount], LayoutOptions options = {}) noexcept
		{
			GridSplitModel model{
				rows, cols,
				std::span<Wnd*>(&cells[0][0], RowCount * ColCount),
				RowCount, ColCount, options };
			SetLayout(model);
		}

		void SetLayout(Orientation orientation, std::span<StackItem> items,
			INT gap, INT padding = 0) noexcept
		{
			StackSplitModel model{ orientation, items, gap, padding };
			SetLayout(model);
		}

		void ApplyLayout(INT width, INT height) noexcept
		{
			m_width_ = detail::MaxInt(0, width);
			m_height_ = detail::MaxInt(0, height);
			if (m_dynamic_)
			{
				if (m_model_.kind == SplitLayoutModel::Kind::Grid)
					ApplyDynamicGrid();
				else if (m_model_.kind == SplitLayoutModel::Kind::Stack)
					ApplyDynamicStack();
			}
			else if constexpr (StaticGrid)
			{
				GridLayout::Apply(m_rows_, m_cols_, m_cells_, m_width_, m_height_, m_opts_,
					m_staticRowPos_, m_staticColPos_);
			}
		}

		void ApplyLayout() noexcept
			{ ApplyLayout(m_width_, m_height_); }

		bool OnSize(UINT, INT width, INT height) noexcept
		{
			ApplyLayout(width, height);
			return true;
		}

		bool OnSize(Wnd*, UINT code, INT width, INT height) noexcept
			{ return OnSize(code, width, height); }

		[[nodiscard]] UINT_PTR HitTest(INT x, INT y) const noexcept
			{ return FindGap(x, y).cursor; }
		[[nodiscard]] UINT_PTR HitTestGap(INT x, INT y) const noexcept
			{ return FindGap(x, y).cursor; }
		[[nodiscard]] UINT_PTR HitTestCursor(INT x, INT y) const noexcept
			{ return FindGap(x, y).cursor; }
		[[nodiscard]] UINT_PTR OnSetCursor(INT x, INT y) const noexcept
			{ return FindGap(x, y).cursor; }
		[[nodiscard]] UINT_PTR OnSetCursor(Wnd*, UINT, INT x, INT y) const noexcept
			{ return FindGap(x, y).cursor; }

		bool OnLButtonDown(UINT, INT x, INT y) noexcept
		{
			const GapHit hit = FindGap(x, y);
			if (!hit.cursor) return false;
			m_dragging_ = true;
			m_dragAxis_ = hit.axis;
			m_dragBoundary_ = hit.boundary;
			m_dragOrigin_ = hit.axis == DragAxis::Column ? x : y;
			m_dragLeadingStart_ = LeadingExtent(hit.axis, hit.boundary);
			m_dragTrailingStart_ = TrailingExtent(hit.axis, hit.boundary);
			if (auto* collapsed = CollapsedFlag(hit.axis, hit.boundary))
				*collapsed = false;
			if (auto* window = Handle()) (void)window->SetCapture();
			return true;
		}

		bool OnMouseMove(UINT, INT x, INT y) noexcept
		{
			m_hoverCursor_ = FindGap(x, y).cursor;
			if (!m_dragging_) return m_hoverCursor_ != 0;

			const INT delta = m_dragAxis_ == DragAxis::Column
				? x - m_dragOrigin_ : y - m_dragOrigin_;
			const INT total = m_dragLeadingStart_ + m_dragTrailingStart_;
			INT leading = m_dragLeadingStart_ + delta;
			const INT minSize = detail::MaxInt(0, m_minPaneSize_);
			if (total >= minSize * 2)
			{
				if (leading < minSize) leading = minSize;
				if (leading > total - minSize) leading = total - minSize;
			}
			else
			{
				if (leading < 0) leading = 0;
				if (leading > total) leading = total;
			}
			const INT trailing = total - leading;

			if (auto* leadingTrack = LeadingTrack(m_dragAxis_, m_dragBoundary_))
				*leadingTrack = GridTrack::Px(leading);
			if (auto* trailingTrack = TrailingTrack(m_dragAxis_, m_dragBoundary_))
				*trailingTrack = GridTrack::Px(trailing);
			ApplyLayout(m_width_, m_height_);
			return true;
		}

		bool OnLButtonUp(UINT, INT, INT) noexcept
		{
			if (!m_dragging_) return false;
			m_dragging_ = false;
			m_dragAxis_ = DragAxis::None;
			if (Handle()) (void)ReleaseCapture();
			return true;
		}

		bool OnLButtonDblClk(UINT, INT x, INT y) noexcept
		{
			const GapHit hit = FindGap(x, y);
			if (!hit.cursor) return false;
			auto* collapsed = CollapsedFlag(hit.axis, hit.boundary);
			auto* restore = RestoreSlot(hit.axis, hit.boundary);
			auto* leadingTrack = LeadingTrack(hit.axis, hit.boundary);
			if (!collapsed || !restore || !leadingTrack) return false;
			if (*collapsed)
			{
				*leadingTrack = *restore;
				*collapsed = false;
			}
			else
			{
				*restore = *leadingTrack;
				*leadingTrack = GridTrack::Px(0);
				*collapsed = true;
			}
			ApplyLayout(m_width_, m_height_);
			return true;
		}
	};
}
