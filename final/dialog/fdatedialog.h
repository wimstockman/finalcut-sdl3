/***********************************************************************
* fdatedialog.h - Widget FDateDialog (a calendar date chooser)         *
*                                                                      *
* This file is part of the FINAL CUT widget toolkit                    *
*                                                                      *
* Copyright 2026 Wim Stockman <wim@thinkerwim.org>                     *
*                                                                      *
* FINAL CUT is free software; you can redistribute it and/or modify    *
* it under the terms of the GNU Lesser General Public License as       *
* published by the Free Software Foundation; either version 3 of       *
* the License, or (at your option) any later version.                  *
*                                                                      *
* FINAL CUT is distributed in the hope that it will be useful, but     *
* WITHOUT ANY WARRANTY; without even the implied warranty of           *
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the        *
* GNU Lesser General Public License for more details.                  *
*                                                                      *
* You should have received a copy of the GNU Lesser General Public     *
* License along with this program.  If not, see                        *
* <http://www.gnu.org/licenses/>.                                      *
***********************************************************************/

/*  Inheritance diagram
 *  ═══════════════════
 *
 * ▕▔▔▔▔▔▔▔▔▔▏ ▕▔▔▔▔▔▔▔▔▔▏
 * ▕ FVTerm  ▏ ▕ FObject ▏
 * ▕▁▁▁▁▁▁▁▁▁▏ ▕▁▁▁▁▁▁▁▁▁▏
 *      ▲           ▲
 *      │           │
 *      └─────┬─────┘
 *            │
 *       ▕▔▔▔▔▔▔▔▔▔▏
 *       ▕ FWidget ▏
 *       ▕▁▁▁▁▁▁▁▁▁▏
 *            ▲
 *            │
 *       ▕▔▔▔▔▔▔▔▔▔▏
 *       ▕ FWindow ▏
 *       ▕▁▁▁▁▁▁▁▁▁▏
 *            ▲
 *            │
 *       ▕▔▔▔▔▔▔▔▔▔▏
 *       ▕ FDialog ▏
 *       ▕▁▁▁▁▁▁▁▁▁▏
 *            ▲
 *            │
 *     ▕▔▔▔▔▔▔▔▔▔▔▔▔▔▏
 *     ▕ FDateDialog ▏
 *     ▕▁▁▁▁▁▁▁▁▁▁▁▁▁▏
 */

#ifndef FDATEDIALOG_H
#define FDATEDIALOG_H

#if !defined (USE_FINAL_H) && !defined (COMPILE_FINAL_CUT)
  #error "Only <final/final.h> can be included directly."
#endif

#include <memory>

#include "final/dialog/fdialog.h"
#include "final/core/fwidgetcolors.h"
#include "final/widget/fbutton.h"
#include "final/widget/fspinbox.h"

namespace finalcut
{

//----------------------------------------------------------------------
// class FDateDialog
//----------------------------------------------------------------------

class FDateDialog : public FDialog
{
  public:
    // Enumeration
    enum class Layout : uInt8
    {
      Calendar = 0,  // month grid with month and year chooser
      Wheels   = 1   // day, month and year wheels
    };

    // Constructors
    explicit FDateDialog (FWidget* = nullptr);
    explicit FDateDialog (FString&&, FWidget* = nullptr);

    // Destructor
    ~FDateDialog() noexcept override;

    // Accessors
    auto getClassName() const -> FString override;
    auto getYear() const noexcept -> int;
    auto getMonth() const noexcept -> int;
    auto getDay() const noexcept -> int;
    auto getDate() const -> FString;  // "YYYY-MM-DD"
    auto getLayout() const noexcept -> Layout;

    // Mutators
    auto setDate (int, int, int) -> bool;
    void setLayout (Layout);
    void show() override;  // the calendar starts with the year focused

  protected:
    void onTimer (FTimerEvent*) override;

    // Methods
    static auto isLeapYear (int) noexcept -> bool;
    static auto daysInMonth (int, int) noexcept -> int;

  protected:
    // Methods
    void adjustSize() override;
    void onKeyPress (FKeyEvent*) override;
    void onMouseDown (FMouseEvent*) override;
    void onMouseDoubleClick (FMouseEvent*) override;
    void onWheel (FWheelEvent*) override;

  private:
    // Constants
    static constexpr int MIN_YEAR = 1;
    static constexpr int MAX_YEAR = 9999;
    // The grid is 26 columns wide: centred in the 30 columns inside the border
    static constexpr int GRID_X = 4;
    static constexpr int CELL_WIDTH = 4;
    static constexpr int DAYS_PER_WEEK = 7;
    static constexpr int WEEK_ROWS = 6;
    static constexpr int DIALOG_WIDTH = 33;
    static constexpr int DIALOG_HEIGHT = 16;
    static constexpr int ROW_OFFSET = 2;  // title bar and border rows
    static constexpr int YEAR_ROW = 1;    // the year is above the month
    static constexpr int HEADER_ROW = 2;  // the month with the < and > buttons
    static constexpr int WEEKDAY_ROW = 4;
    static constexpr int FIRST_WEEK_ROW = 5;
    static constexpr int BUTTON_ROW = 12;
    static constexpr int WHEEL_LABEL_ROW = 1;
    static constexpr int WHEEL_TOP_ROW = 2;
    // Wheel rows: 3 values, box top, selected value, box bottom, 3 values
    static constexpr int WHEEL_ROWS = 9;
    static constexpr int WHEEL_BOX_TOP = 3;
    static constexpr int WHEEL_VALUE_ROW = 4;
    static constexpr int WHEEL_BOX_BOTTOM = 5;
    static constexpr int WHEEL_WIDTH = 8;
    static constexpr int WHEEL_X = 3;
    static constexpr int WHEEL_SPACING = 10;
    static constexpr int WHEEL_COUNT = 3;

    // Methods
    void init();
    void applyLayout();
    void createCalendarWidgets();
    void destroyCalendarWidgets();
    void createWheelWidgets();
    void destroyWheelWidgets();
    void focusWheel (int);
    void draw() override;
    void drawWeekdays();
    void drawDays();
    void drawWheels();
    void drawWheel (int);
    void syncYearField();
    void moveYears (int);
    void selectionChanged();
    auto firstWeekdayOffset() const noexcept -> int;
    auto dayAt (int, int) const noexcept -> int;
    auto wheelValue (int) const noexcept -> int;
    auto wheelMax (int) const noexcept -> int;
    auto wheelAt (int) const noexcept -> int;
    void adjustWheel (int);
    void moveWheel (int);
    void moveDays (int);
    void moveMonths (int);

    // Callback methods
    void cb_processOk();
    void cb_processCancel();

    // Data members
    // The calendar parts are focusable widgets, so Tab goes from one to the
    // next: year, month, day grid, OK, Cancel. Each part has its own keys.
    // Tab and Back_tab are not accepted here, so the focus moves on.

    // The year: Up and Down change the year, Page Up and Page Down ten years
    class YearField final : public FWidget
    {
      public:
        YearField (FDateDialog* owner, FWidget* parent)
          : FWidget{parent}, owner_dialog{owner}
        {
          setFocusable();
        }

      protected:
        void draw() override;

        void onFocusIn (FFocusEvent* in_ev) override
        {
          has_focus = true;
          redraw();
          FWidget::onFocusIn(in_ev);
        }

        void onFocusOut (FFocusEvent* out_ev) override
        {
          has_focus = false;
          redraw();
          FWidget::onFocusOut(out_ev);
        }

        void onKeyPress (FKeyEvent* ev) override
        {
          const auto key = ev->key();

          if ( key == FKey::Up )
            owner_dialog->moveYears(1);
          else if ( key == FKey::Down )
            owner_dialog->moveYears(-1);
          else if ( key == FKey::Page_up )
            owner_dialog->moveYears(10);
          else if ( key == FKey::Page_down )
            owner_dialog->moveYears(-10);
          else if ( key != FKey::Left && key != FKey::Right )
            return;  // Tab and the rest move the focus

          ev->accept();  // Left and Right do nothing here
        }

        // The arrows at the right end: the down arrow goes back a year,
        // the up arrow forward
        void onMouseDown (FMouseEvent* ev) override
        {
          const int column = ev->getX() - getTermX();

          if ( column == int(getWidth()) - 2 )
            owner_dialog->moveYears(-1);
          else if ( column == int(getWidth()) - 1 )
            owner_dialog->moveYears(1);
        }

      private:
        FDateDialog* owner_dialog;
        bool         has_focus{false};
    };

    // The month: Up and Down (and Left and Right) change the month, shown as
    // a spin box with the name of the month
    class MonthChooser final : public FWidget
    {
      public:
        MonthChooser (FDateDialog* owner, FWidget* parent)
          : FWidget{parent}, owner_dialog{owner}
        {
          setFocusable();
        }

      protected:
        void draw() override;

        void onFocusIn (FFocusEvent* in_ev) override
        {
          has_focus = true;
          redraw();
          FWidget::onFocusIn(in_ev);
        }

        void onFocusOut (FFocusEvent* out_ev) override
        {
          has_focus = false;
          redraw();
          FWidget::onFocusOut(out_ev);
        }

        void onKeyPress (FKeyEvent* ev) override
        {
          const auto key = ev->key();

          if ( key == FKey::Up || key == FKey::Right )
            owner_dialog->moveMonths(1);
          else if ( key == FKey::Down || key == FKey::Left )
            owner_dialog->moveMonths(-1);
          else
            return;

          ev->accept();
        }

        // The arrows at the right end: the down arrow goes back a month,
        // the up arrow forward
        void onMouseDown (FMouseEvent* ev) override
        {
          const int column = ev->getX() - getTermX();

          if ( column == int(getWidth()) - 2 )
            owner_dialog->moveMonths(-1);
          else if ( column == int(getWidth()) - 1 )
            owner_dialog->moveMonths(1);
        }

      private:
        FDateDialog* owner_dialog;
        bool         has_focus{false};
    };

    // A wheel (day, month or year): Up and Down change its value, Left and
    // Right go to the neighbour wheel. Tab goes OK, Cancel, day, month, year.
    class WheelPad final : public FWidget
    {
      public:
        WheelPad (FDateDialog* owner, FWidget* parent, int wheel)
          : FWidget{parent}, owner_dialog{owner}, index{wheel}
        {
          setFocusable();
        }

      protected:
        void onFocusIn (FFocusEvent* in_ev) override
        {
          owner_dialog->active_wheel = index;
          owner_dialog->redraw();
          FWidget::onFocusIn(in_ev);
        }

        void onFocusOut (FFocusEvent* out_ev) override
        {
          owner_dialog->redraw();
          FWidget::onFocusOut(out_ev);
        }

        void onKeyPress (FKeyEvent* ev) override
        {
          const auto key = ev->key();

          if ( key == FKey::Up )
            owner_dialog->adjustWheel(1);
          else if ( key == FKey::Down )
            owner_dialog->adjustWheel(-1);
          else if ( key == FKey::Left )
            owner_dialog->focusWheel(index - 1);
          else if ( key == FKey::Right )
            owner_dialog->focusWheel(index + 1);
          else
            return;  // Tab and the rest move the focus

          ev->accept();
        }

      private:
        FDateDialog* owner_dialog;
        int          index;
    };

    // The day grid: the arrow keys move the selected day
    class DayPad final : public FWidget
    {
      public:
        DayPad (FDateDialog* owner, FWidget* parent)
          : FWidget{parent}, owner_dialog{owner}
        {
          setFocusable();
        }

      protected:
        void onFocusIn (FFocusEvent* in_ev) override
        {
          owner_dialog->grid_focused = true;
          owner_dialog->redraw();
          FWidget::onFocusIn(in_ev);
        }

        void onFocusOut (FFocusEvent* out_ev) override
        {
          owner_dialog->grid_focused = false;
          owner_dialog->redraw();
          FWidget::onFocusOut(out_ev);
        }

        void onKeyPress (FKeyEvent* ev) override
        {
          const auto key = ev->key();

          if ( key == FKey::Left )
            owner_dialog->moveDays(-1);
          else if ( key == FKey::Right )
            owner_dialog->moveDays(1);
          else if ( key == FKey::Up )
            owner_dialog->moveDays(-DAYS_PER_WEEK);
          else if ( key == FKey::Down )
            owner_dialog->moveDays(DAYS_PER_WEEK);
          else
            return;

          ev->accept();
        }

      private:
        FDateDialog* owner_dialog;
    };

    std::unique_ptr<YearField>    year_field{};   // calendar layout only
    std::unique_ptr<MonthChooser> month_field{};   // calendar layout only
    std::unique_ptr<DayPad>       day_pad{};       // calendar layout only
    bool                          grid_focused{false};  // the day grid has the focus
    std::unique_ptr<WheelPad>     wheel_pads[3]{};  // wheel layout only: day, month, year
    FButton   ok_button{"&OK", this};
    FButton   cancel_button{"&Cancel", this};
    FColor    accent_color{getColorTheme()->dialog.emphasis_fg};
    int       sel_year{2000};
    int       sel_month{1};
    int       sel_day{1};
    int       active_wheel{0};      // 0 = day, 1 = month, 2 = year
    int       focus_timer{0};       // gives the year the focus after show()
    Layout    layout{Layout::Calendar};
};


// FDateDialog inline functions
//----------------------------------------------------------------------
inline auto FDateDialog::getClassName() const -> FString
{ return "FDateDialog"; }

//----------------------------------------------------------------------
inline auto FDateDialog::getYear() const noexcept -> int
{ return sel_year; }

//----------------------------------------------------------------------
inline auto FDateDialog::getMonth() const noexcept -> int
{ return sel_month; }

//----------------------------------------------------------------------
inline auto FDateDialog::getDay() const noexcept -> int
{ return sel_day; }

//----------------------------------------------------------------------
inline auto FDateDialog::getLayout() const noexcept -> Layout
{ return layout; }

//----------------------------------------------------------------------
inline auto FDateDialog::isLeapYear (int year) noexcept -> bool
{ return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

}  // namespace finalcut

#endif  // FDATEDIALOG_H
