// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_VIEW_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_VIEW_H_

#include <memory>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/display/display.h"
#include "ui/gfx/geometry/point.h"
#include "ui/views/view.h"

namespace ash {
class IconButton;
}
namespace views {
class Label;
class MenuRunner;
}  // namespace views

namespace fydeos::vnc {

// Content view of the floating VNC display switcher. Shows a monitor icon
// button plus an "n/m" indicator. With exactly two displays a click
// switches straight to the other one; with three or more it opens a
// check-marked menu of display names. The non-button area is draggable —
// remote VNC pointer events travel the normal ozone→aura path, so this
// behaves identically for local and remote users.
class DisplaySwitchView : public views::View,
                          public ui::SimpleMenuModel::Delegate {
 public:
  explicit DisplaySwitchView(
      base::RepeatingCallback<void(int64_t)> switch_callback);
  DisplaySwitchView(const DisplaySwitchView&) = delete;
  DisplaySwitchView& operator=(const DisplaySwitchView&) = delete;
  ~DisplaySwitchView() override;

  // |displays| must be sorted by id; |current_id| is the captured display.
  void SetState(std::vector<display::Display> displays, int64_t current_id);
  void CloseMenu();

  // views::View:
  bool OnMousePressed(const ui::MouseEvent& event) override;
  bool OnMouseDragged(const ui::MouseEvent& event) override;
  void OnMouseReleased(const ui::MouseEvent& event) override;
  void OnMouseCaptureLost() override;

  // ui::SimpleMenuModel::Delegate:
  bool IsCommandIdChecked(int command_id) const override;
  void ExecuteCommand(int command_id, int event_flags) override;

 private:
  void OnButtonPressed();

  base::RepeatingCallback<void(int64_t)> switch_callback_;
  std::vector<display::Display> displays_;
  int64_t current_id_ = 0;

  raw_ptr<ash::IconButton> button_ = nullptr;
  raw_ptr<views::Label> label_ = nullptr;
  std::unique_ptr<ui::SimpleMenuModel> menu_model_;
  std::unique_ptr<views::MenuRunner> menu_runner_;

  // Click-vs-drag state for presses on the non-button area: a press
  // followed by movement beyond the drag threshold moves the widget; a
  // press released in place counts as a click (same action as the
  // button). |pressed_| spans press→release; |dragging_| only once the
  // threshold is exceeded.
  bool pressed_ = false;
  bool dragging_ = false;
  gfx::Point press_screen_point_;
  gfx::Point widget_origin_at_press_;
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_VIEW_H_
