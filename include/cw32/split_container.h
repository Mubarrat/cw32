#pragma once

#include "layouts.h"
#include "wnd_impl.h"

#include <array>
#include <cstddef>

namespace cw32
{
	CW32_IMPORT(BOOL, ReleaseCapture, ReleaseCapture, 0, ());

	inline constexpr UINT_PTR IDC_SIZEWE = 32644u;
	inline constexpr UINT_PTR IDC_SIZENS = 32645u;

	template<std::size_t Rows, std::size_t Cols>
	class SplitContainer : public WndImpl<>
	{
		static_assert(Rows > 0 && Cols > 0);

		std::array<GridTrack, Rows> m_rows_{};
		std::array<GridTrack, Cols> m_cols_{};
		Wnd* m_cells_[Rows][Cols]{};
		LayoutOptions m_opts_{};
		INT m_rowPos_[Rows + 1]{};
		INT m_colPos_[Cols + 1]{};
		INT m_rowRestore_[Rows]{};
		INT m_colRestore_[Cols]{};
		bool m_rowCollapsed_[Rows]{};
		bool m_colCollapsed_[Cols]{};
		INT m_width_{};
		INT m_height_{};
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

		[[nodiscard]] INT LeadingColumnExtent(std::size_t boundary) const noexcept
		{
			return detail::MaxInt(0, m_colPos_[boundary] - m_opts_.colGap - m_colPos_[boundary - 1]);
		}

		[[nodiscard]] INT TrailingColumnExtent(std::size_t boundary) const noexcept
		{
			const INT edge = m_colPos_[boundary + 1] -
				(boundary + 1 < Cols ? m_opts_.colGap : 0);
			return detail::MaxInt(0, edge - m_colPos_[boundary]);
		}

		[[nodiscard]] INT LeadingRowExtent(std::size_t boundary) const noexcept
		{
			return detail::MaxInt(0, m_rowPos_[boundary] - m_opts_.rowGap - m_rowPos_[boundary - 1]);
		}

		[[nodiscard]] INT TrailingRowExtent(std::size_t boundary) const noexcept
		{
			const INT edge = m_rowPos_[boundary + 1] -
				(boundary + 1 < Rows ? m_opts_.rowGap : 0);
			return detail::MaxInt(0, edge - m_rowPos_[boundary]);
		}

		[[nodiscard]] GapHit FindGap(INT x, INT y) const noexcept
		{
			if (m_width_ <= 0 || m_height_ <= 0) return {};
			if (m_opts_.colGap > 0 && y >= m_opts_.padding && y <= m_height_ - m_opts_.padding)
			{
				for (std::size_t c = 1; c < Cols; ++c)
				{
					const INT end = m_colPos_[c];
					const INT start = end - m_opts_.colGap;
					if (x >= start && x <= end) return { IDC_SIZEWE, DragAxis::Column, c };
				}
			}
			if (m_opts_.rowGap > 0 && x >= m_opts_.padding && x <= m_width_ - m_opts_.padding)
			{
				for (std::size_t r = 1; r < Rows; ++r)
				{
					const INT end = m_rowPos_[r];
					const INT start = end - m_opts_.rowGap;
					if (y >= start && y <= end) return { IDC_SIZENS, DragAxis::Row, r };
				}
			}
			return {};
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

		[[nodiscard]] const INT* RowPositions() const noexcept { return m_rowPos_; }
		[[nodiscard]] const INT* ColPositions() const noexcept { return m_colPos_; }
		[[nodiscard]] const INT* ColumnPositions() const noexcept { return m_colPos_; }
		[[nodiscard]] INT Width() const noexcept { return m_width_; }
		[[nodiscard]] INT Height() const noexcept { return m_height_; }
		[[nodiscard]] bool IsDragging() const noexcept { return m_dragging_; }

		void ApplyLayout(INT width, INT height) noexcept
		{
			m_width_ = detail::MaxInt(0, width);
			m_height_ = detail::MaxInt(0, height);
			GridLayout::Apply(m_rows_, m_cols_, m_cells_, m_width_, m_height_, m_opts_,
				m_rowPos_, m_colPos_);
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

		bool OnLButtonDown(UINT, INT x, INT y) noexcept
		{
			const GapHit hit = FindGap(x, y);
			if (!hit.cursor) return false;
			m_dragging_ = true;
			m_dragAxis_ = hit.axis;
			m_dragBoundary_ = hit.boundary;
			if (hit.axis == DragAxis::Column)
			{
				m_dragOrigin_ = x;
				m_dragLeadingStart_ = LeadingColumnExtent(hit.boundary);
				m_dragTrailingStart_ = TrailingColumnExtent(hit.boundary);
				m_colCollapsed_[hit.boundary] = false;
			}
			else
			{
				m_dragOrigin_ = y;
				m_dragLeadingStart_ = LeadingRowExtent(hit.boundary);
				m_dragTrailingStart_ = TrailingRowExtent(hit.boundary);
				m_rowCollapsed_[hit.boundary] = false;
			}
			if (auto* window = Handle()) (void)window->SetCapture();
			return true;
		}

		bool OnMouseMove(UINT, INT x, INT y) noexcept
		{
			if (!m_dragging_) return false;
			if (m_dragAxis_ == DragAxis::Column)
			{
				const INT total = m_dragLeadingStart_ + m_dragTrailingStart_;
				INT leading = m_dragLeadingStart_ + (x - m_dragOrigin_);
				INT trailing = m_dragTrailingStart_ - (x - m_dragOrigin_);
				if (leading < 0) { leading = 0; trailing = total; }
				if (trailing < 0) { trailing = 0; leading = total; }
				m_cols_[m_dragBoundary_ - 1] = GridTrack::Px(leading);
				m_cols_[m_dragBoundary_] = GridTrack::Px(trailing);
			}
			else if (m_dragAxis_ == DragAxis::Row)
			{
				const INT total = m_dragLeadingStart_ + m_dragTrailingStart_;
				INT leading = m_dragLeadingStart_ + (y - m_dragOrigin_);
				INT trailing = m_dragTrailingStart_ - (y - m_dragOrigin_);
				if (leading < 0) { leading = 0; trailing = total; }
				if (trailing < 0) { trailing = 0; leading = total; }
				m_rows_[m_dragBoundary_ - 1] = GridTrack::Px(leading);
				m_rows_[m_dragBoundary_] = GridTrack::Px(trailing);
			}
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
			if (hit.axis == DragAxis::Column)
			{
				const std::size_t boundary = hit.boundary;
				if (m_colCollapsed_[boundary])
				{
					const INT restore = m_colRestore_[boundary] > 0 ? m_colRestore_[boundary] : 100;
					m_cols_[boundary - 1] = GridTrack::Px(restore);
					m_colCollapsed_[boundary] = false;
				}
				else
				{
					m_colRestore_[boundary] = LeadingColumnExtent(boundary);
					m_cols_[boundary - 1] = GridTrack::Px(0);
					m_colCollapsed_[boundary] = true;
				}
			}
			else
			{
				const std::size_t boundary = hit.boundary;
				if (m_rowCollapsed_[boundary])
				{
					const INT restore = m_rowRestore_[boundary] > 0 ? m_rowRestore_[boundary] : 100;
					m_rows_[boundary - 1] = GridTrack::Px(restore);
					m_rowCollapsed_[boundary] = false;
				}
				else
				{
					m_rowRestore_[boundary] = LeadingRowExtent(boundary);
					m_rows_[boundary - 1] = GridTrack::Px(0);
					m_rowCollapsed_[boundary] = true;
				}
			}
			ApplyLayout(m_width_, m_height_);
			return true;
		}
	};
}
