// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/display_switch_view.h"

#include <algorithm>
#include <string>
#include <utility>

#include "ash/style/icon_button.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/grit/generated_resources.h"
#include "components/vector_icons/vector_icons.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/chromeos/styles/cros_tokens_color_mappings.h"
#include "ui/compositor/layer.h"
#include "ui/display/screen.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/views/background.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/widget/widget.h"

namespace fydeos::vnc {

namespace {

constexpr int kCornerRadius = 20;
constexpr int kBetweenChildSpacing = 4;
constexpr auto kInteriorMargin = gfx::Insets::TLBR(4, 4, 4, 12);

}  // namespace

DisplaySwitchView::DisplaySwitchView(
    base::RepeatingCallback<void(int64_t)> switch_callback)
    : switch_callback_(std::move(switch_callback)) {
  auto layout = std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, kInteriorMargin,
      kBetweenChildSpacing);
  layout->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);
  SetLayoutManager(std::move(layout));

  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
  layer()->SetRoundedCornerRadius(gfx::RoundedCornersF(kCornerRadius));
  SetBackground(views::CreateRoundedRectBackground(
      cros_tokens::kCrosSysSystemBaseElevated, kCornerRadius));

  button_ = AddChildView(
      ash::IconButton::Builder()
          .SetType(ash::IconButton::Type::kMediumFloating)
          .SetVectorIcon(&vector_icons::kDesktopWindowsIcon)
          .SetAccessibleNameId(IDS_FYDEOS_VNC_SWITCH_DISPLAY_BUTTON)
          .SetCallback(base::BindRepeating(&DisplaySwitchView::OnButtonPressed,
                                           base::Unretained(this)))
          .Build());
  button_->SetTooltipText(
      l10n_util::GetStringUTF16(IDS_FYDEOS_VNC_SWITCH_DISPLAY_BUTTON));

  label_ = AddChildView(std::make_unique<views::Label>());
  label_->SetEnabledColor(cros_tokens::kCrosSysOnSurface);
  label_->SetAutoColorReadabilityEnabled(false);
}

DisplaySwitchView::~DisplaySwitchView() = default;

void DisplaySwitchView::SetState(std::vector<display::Display> displays,
                                 int64_t current_id) {
  displays_ = std::move(displays);
  current_id_ = current_id;
  size_t index = 0;
  for (size_t i = 0; i < displays_.size(); ++i) {
    if (displays_[i].id() == current_id_) {
      index = i;
      break;
    }
  }
  label_->SetText(base::UTF8ToUTF16(
      base::StringPrintf("%zu/%zu", index + 1, displays_.size())));
}

void DisplaySwitchView::CloseMenu() {
  if (menu_runner_ && menu_runner_->IsRunning()) {
    menu_runner_->Cancel();
  }
}

void DisplaySwitchView::OnButtonPressed() {
  if (displays_.size() < 2) {
    return;
  }
  if (displays_.size() == 2) {
    // Two displays: the button is a straight toggle.
    const int64_t other = displays_[0].id() == current_id_
                              ? displays_[1].id()
                              : displays_[0].id();
    switch_callback_.Run(other);
    return;
  }
  // Three or more: pick from a check-marked list.
  menu_model_ = std::make_unique<ui::SimpleMenuModel>(this);
  for (size_t i = 0; i < displays_.size(); ++i) {
    menu_model_->AddCheckItem(static_cast<int>(i),
                              base::UTF8ToUTF16(displays_[i].label()));
  }
  menu_runner_ = std::make_unique<views::MenuRunner>(
      menu_model_.get(), views::MenuRunner::FIXED_ANCHOR);
  menu_runner_->RunMenuAt(GetWidget(), /*button_controller=*/nullptr,
                          button_->GetBoundsInScreen(),
                          views::MenuAnchorPosition::kBubbleTopRight,
                          ui::mojom::MenuSourceType::kMouse);
}

bool DisplaySwitchView::IsCommandIdChecked(int command_id) const {
  const size_t i = static_cast<size_t>(command_id);
  return i < displays_.size() && displays_[i].id() == current_id_;
}

void DisplaySwitchView::ExecuteCommand(int command_id, int event_flags) {
  const size_t i = static_cast<size_t>(command_id);
  if (i >= displays_.size() || displays_[i].id() == current_id_) {
    return;
  }
  switch_callback_.Run(displays_[i].id());
}

bool DisplaySwitchView::OnMousePressed(const ui::MouseEvent& event) {
  if (!event.IsOnlyLeftMouseButton()) {
    return false;
  }
  // The IconButton consumes presses over itself; this fires for the rest
  // of the pill, which is both a click target (same action as the
  // button) and, once the drag threshold is exceeded, the drag handle.
  views::Widget* widget = GetWidget();
  if (!widget) {
    return false;
  }
  pressed_ = true;
  dragging_ = false;
  press_screen_point_ = event.location();
  views::View::ConvertPointToScreen(this, &press_screen_point_);
  widget_origin_at_press_ = widget->GetWindowBoundsInScreen().origin();
  return true;
}

bool DisplaySwitchView::OnMouseDragged(const ui::MouseEvent& event) {
  views::Widget* widget = GetWidget();
  if (!pressed_ || !widget) {
    return false;
  }
  gfx::Point screen_point = event.location();
  views::View::ConvertPointToScreen(this, &screen_point);
  const gfx::Vector2d delta = screen_point - press_screen_point_;
  if (!dragging_ && !views::View::ExceededDragThreshold(delta)) {
    return true;  // still a potential click
  }
  dragging_ = true;
  gfx::Rect bounds = widget->GetWindowBoundsInScreen();
  bounds.set_origin(widget_origin_at_press_ + delta);
  // Clamp to the display the widget currently lives on; cross-display
  // drag is unsupported (position is recomputed on capture switch).
  const gfx::Rect area = display::Screen::Get()
                             ->GetDisplayNearestWindow(
                                 widget->GetNativeWindow())
                             .work_area();
  bounds.set_x(std::clamp(bounds.x(), area.x(),
                          std::max(area.x(), area.right() - bounds.width())));
  bounds.set_y(std::clamp(bounds.y(), area.y(),
                          std::max(area.y(),
                                   area.bottom() - bounds.height())));
  widget->SetBounds(bounds);
  return true;
}

void DisplaySwitchView::OnMouseReleased(const ui::MouseEvent& event) {
  const bool was_click = pressed_ && !dragging_;
  pressed_ = false;
  dragging_ = false;
  if (was_click) {
    OnButtonPressed();  // whole pill acts like the button
  }
}

void DisplaySwitchView::OnMouseCaptureLost() {
  pressed_ = false;
  dragging_ = false;
}

}  // namespace fydeos::vnc
