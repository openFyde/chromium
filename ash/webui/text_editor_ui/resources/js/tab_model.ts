// Copyright 2026 The FydeOS Authors
import {FileController} from './file_controller.js';

export interface TabState {
  id: number;
  file: FileController;
}

export class TabModel {
  private tabs_: TabState[] = [];
  private activeId_ = -1;
  private nextId_ = 1;
  private factory_: () => FileController;

  constructor(factory: () => FileController = () => new FileController()) {
    this.factory_ = factory;
  }

  get tabs(): TabState[] { return this.tabs_; }
  get activeId(): number { return this.activeId_; }
  get active(): TabState {
    return this.tabs_.find(t => t.id === this.activeId_) ?? this.add();
  }

  add(): TabState {
    const tab: TabState = {id: this.nextId_++, file: this.factory_()};
    this.tabs_.push(tab);
    this.activeId_ = tab.id;
    return tab;
  }

  activate(id: number): void {
    if (this.tabs_.some(t => t.id === id)) {
      this.activeId_ = id;
    }
  }

  close(id: number): void {
    const idx = this.tabs_.findIndex(t => t.id === id);
    if (idx < 0) {
      return;
    }
    this.tabs_.splice(idx, 1);
    if (this.tabs_.length === 0) {
      this.add();
      return;
    }
    if (this.activeId_ === id) {
      const ni = Math.min(idx, this.tabs_.length - 1);
      this.activeId_ = this.tabs_[ni]!.id;
    }
  }

  // Reorders the tab at `fromIndex` to `toIndex`. The active tab is tracked by
  // id, so it stays active across the move.
  move(fromIndex: number, toIndex: number): void {
    const n = this.tabs_.length;
    if (fromIndex < 0 || fromIndex >= n || toIndex < 0 || toIndex >= n ||
        fromIndex === toIndex) {
      return;
    }
    const [moved] = this.tabs_.splice(fromIndex, 1);
    this.tabs_.splice(toIndex, 0, moved!);
  }

  next(): void { this.step_(1); }
  prev(): void { this.step_(-1); }

  private step_(delta: number): void {
    const idx = this.tabs_.findIndex(t => t.id === this.activeId_);
    if (idx < 0 || this.tabs_.length === 0) {
      return;
    }
    const ni = (idx + delta + this.tabs_.length) % this.tabs_.length;
    this.activeId_ = this.tabs_[ni]!.id;
  }

  anyDirty(): boolean {
    return this.tabs_.some(t => t.file.isDirty);
  }
}
