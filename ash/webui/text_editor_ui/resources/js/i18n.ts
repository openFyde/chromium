// Copyright 2026 The FydeOS Authors
// Minimal in-bundle i18n: strings live in the bundle and the language is
// picked once from the browser/system UI locale (zh -> Chinese, else English).
// No build-time grit plumbing; auto-follows the FydeOS UI language.

type Lang = 'en'|'zh';

const EN = {
  appName: 'Writer',
  untitled: 'Untitled',
  fileTypeText: 'Text',

  menuNew: 'New',
  menuNewWindow: 'New Window',
  menuOpen: 'Open',
  menuSave: 'Save',
  menuSaveAs: 'Save As',
  menuFind: 'Find',
  menuFont: 'Font',
  menuPrint: 'Print',
  menuMore: 'More options',
  menuAbout: 'About',
  aboutTagline: 'Text editor for FydeOS',

  tabClose: 'Close',
  tabNewTab: 'New tab',

  fieldWrap: 'Wrap',
  fieldTheme: 'Theme',
  fieldIndent: 'Indent',
  ariaWordWrap: 'Word wrap',
  ariaTheme: 'Theme',
  ariaIndent: 'Indent',

  wrapOn: 'On',
  wrapOff: 'Off',
  themeSystem: 'System',
  themeLight: 'Light',
  themeDark: 'Dark',
  indentTabs: 'Tabs',
  indent2: '2 spaces',
  indent4: '4 spaces',
  indent8: '8 spaces',

  findPlaceholder: 'Find',
  replacePlaceholder: 'Replace with',
  findNext: 'Next',
  findPrev: 'Prev',
  replaceOne: 'Replace',
  replaceAll: 'All',
  findMatchCase: 'Match case',
  findWholeWord: 'Whole word',
  findRegex: 'Regular expression',
  findToggleReplace: 'Toggle Replace',

  gotoTitle: 'Go to line',
  gotoPlaceholder: 'Line number',
  gotoGo: 'Go',

  confirmTitle: 'Unsaved changes',
  confirmDontSave: 'Don\'t Save',
  unsavedTabMsg: 'You have unsaved changes in this tab.',

  fontTitle: 'Font',
  fontFamily: 'Family',
  fontSize: 'Size',
  fontPreview: 'The quick brown fox 0123',

  btnCancel: 'Cancel',
  btnSave: 'Save',
  btnOk: 'OK',

  saveError: 'Could not save the file.',
  openError: 'Could not open the file.',
  binaryFileError: 'This looks like a binary file and can\'t be edited as text.',
  fileTooLarge: 'File is too large to open',
  statusLn: 'Ln',
  statusCol: 'Col',
  statusEncoding: 'Encoding',
  statusEol: 'Line ending',
  indentSpaces: 'Spaces',
  indentTabSize: 'Tab Size',
} as const;

export type StringKey = keyof typeof EN;

const ZH: Record<StringKey, string> = {
  appName: 'Writer',
  untitled: '未命名',
  fileTypeText: '文本文件',

  menuNew: '新建',
  menuNewWindow: '新建窗口',
  menuOpen: '打开',
  menuSave: '保存',
  menuSaveAs: '另存为',
  menuFind: '查找',
  menuFont: '字体',
  menuPrint: '打印',
  menuMore: '更多选项',
  menuAbout: '关于',
  aboutTagline: 'FydeOS 文本编辑器',

  tabClose: '关闭',
  tabNewTab: '新建标签页',

  fieldWrap: '换行',
  fieldTheme: '主题',
  fieldIndent: '缩进',
  ariaWordWrap: '自动换行',
  ariaTheme: '主题',
  ariaIndent: '缩进',

  wrapOn: '开',
  wrapOff: '关',
  themeSystem: '跟随系统',
  themeLight: '浅色',
  themeDark: '深色',
  indentTabs: '制表符',
  indent2: '2 个空格',
  indent4: '4 个空格',
  indent8: '8 个空格',

  findPlaceholder: '查找',
  replacePlaceholder: '替换为',
  findNext: '下一个',
  findPrev: '上一个',
  replaceOne: '替换',
  replaceAll: '全部',
  findMatchCase: '区分大小写',
  findWholeWord: '全字匹配',
  findRegex: '正则表达式',
  findToggleReplace: '切换替换',

  gotoTitle: '转到行',
  gotoPlaceholder: '行号',
  gotoGo: '转到',

  confirmTitle: '未保存的更改',
  confirmDontSave: '不保存',
  unsavedTabMsg: '此标签页有未保存的更改。',

  fontTitle: '字体',
  fontFamily: '字型',
  fontSize: '字号',
  fontPreview: '敏捷的棕色狐狸 0123',

  btnCancel: '取消',
  btnSave: '保存',
  btnOk: '确定',

  saveError: '无法保存文件。',
  openError: '无法打开此文件。',
  binaryFileError: '这看起来是二进制文件，无法作为文本编辑。',
  fileTooLarge: '文件太大，无法打开',
  statusLn: '行',
  statusCol: '列',
  statusEncoding: '编码',
  statusEol: '行尾序列',
  indentSpaces: '空格',
  indentTabSize: '制表符宽度',
};

function detectLang(): Lang {
  const loc = (navigator.language || 'en').toLowerCase();
  return loc.startsWith('zh') ? 'zh' : 'en';
}

const STRINGS: Record<Lang, Record<StringKey, string>> = {en: EN, zh: ZH};
const LANG: Lang = detectLang();

export function t(key: StringKey): string {
  return STRINGS[LANG][key];
}
