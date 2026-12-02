#include "motion.hpp"
#include "theme.hpp"
#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QRegularExpression>
#include <QMap>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QSyntaxHighlighter>
#include <algorithm>
#include <utility>
#include <vector>

namespace {
// Design tokens. Every colour in the application style sheet comes from this
// table so that light, dark and seasonal themes stay visually consistent.
using Tokens=std::vector<std::pair<QString,QString>>;

Tokens lightTokens(){return {
    {"titlebar","#dde2e8"},{"titleText","#2b3542"},{"tabrow","#e5e9ee"},{"ribbon","#f6f7f9"},{"ribbonText","#1f2933"},{"ribbonTabText","#44505e"},
    {"ribbonLabel","#5f6b7a"},{"ribbonSep","#d3d9e0"},{"ribbonHover","#e2e8ef"},{"paletteTitle","#e3e7ec"},{"searchBg","#ffffff"},{"tabSep","#d3d9e0"},
    {"chrome","#e5e9ee"},{"window","#eef1f4"},{"surface","#f7f9fb"},{"base","#ffffff"},{"alt","#f5f7fa"},
    {"raised","#ffffff"},{"canvas","#f9fafb"},{"gridMinor","#cbd3dc"},{"gridMajor","#e3e8ee"},
    {"border","#d3d9e0"},{"borderStrong","#bfc7d1"},{"borderHover","#9aa5b3"},
    {"text","#1f2933"},{"muted","#5f6b7a"},{"disabled","#a3adb8"},
    {"hover","#dfe5ec"},{"pressed","#d2dae3"},
    {"accentFill","#0d9488"},{"accentFillHover","#0f766e"},{"accentFillPressed","#115e59"},{"accentText","#ffffff"},
    {"accentLine","#0d9488"},{"accentSoft","#d5f1ed"},{"selection","#b9e6df"},
    {"menu","#ffffff"},{"tooltip","#1f2933"},{"tooltipText","#f4f6f8"},
    {"scroll","#c3cbd5"},{"scrollHover","#9aa5b3"},{"handle","#ffffff"},{"mode","light"}};}

// Dark colours follow the AutoCAD 2024 dark theme: deep blue-grey chrome,
// a lighter ribbon and a dark drawing area.
Tokens darkTokens(){return {
    {"titlebar","#1b232c"},{"titleText","#c9d1d9"},{"tabrow","#212932"},{"ribbon","#3c4454"},{"ribbonText","#f0f3f5"},{"ribbonTabText","#c3cbd3"},
    {"ribbonLabel","#c3ccd4"},{"ribbonSep","#535d6e"},{"ribbonHover","#4b5568"},{"paletteTitle","#2a313c"},{"searchBg","#2a323d"},{"tabSep","#333c48"},
    {"chrome","#212932"},{"window","#333b48"},{"surface","#3a4250"},{"base","#2a313c"},{"alt","#303845"},
    {"raised","#434c5c"},{"canvas","#212932"},{"gridMinor","#34404d"},{"gridMajor","#29323c"},
    {"border","#444e5e"},{"borderStrong","#525d6e"},{"borderHover","#6b7789"},
    {"text","#eef1f4"},{"muted","#aab4c0"},{"disabled","#6b7480"},
    {"hover","#4a5466"},{"pressed","#566173"},
    {"accentFill","#0d9488"},{"accentFillHover","#0f9f92"},{"accentFillPressed","#0b7a70"},{"accentText","#ffffff"},
    {"accentLine","#2dd4bf"},{"accentSoft","#1d4f52"},{"selection","#275f63"},
    {"menu","#2b323d"},{"tooltip","#3c4454"},{"tooltipText","#f0f3f5"},
    {"scroll","#556070"},{"scrollHover","#6b7789"},{"handle","#eef1f4"},{"mode","dark"}};}

Tokens halloweenTokens(){return {
    {"titlebar","#150d1a"},{"titleText","#e9d9e6"},{"tabrow","#1a1120"},{"ribbon","#392842"},{"ribbonText","#fff1df"},{"ribbonTabText","#d9c6d6"},
    {"ribbonLabel","#d9c6d6"},{"ribbonSep","#5a4565"},{"ribbonHover","#4b3454"},{"paletteTitle","#1a1120"},{"searchBg","#2b2034"},{"tabSep","#35263f"},
    {"chrome","#1a1120"},{"window","#211629"},{"surface","#2a1d33"},{"base","#2b2034"},{"alt","#35263f"},
    {"raised","#392842"},{"canvas","#1a1120"},{"gridMinor","#46344f"},{"gridMajor","#241a2c"},
    {"border","#4a3954"},{"borderStrong","#655170"},{"borderHover","#80618c"},
    {"text","#fff1df"},{"muted","#c8b6d0"},{"disabled","#a99bad"},
    {"hover","#4b3454"},{"pressed","#5a4064"},
    {"accentFill","#ffad42"},{"accentFillHover","#ffc36e"},{"accentFillPressed","#e9952e"},{"accentText","#211629"},
    {"accentLine","#ffad42"},{"accentSoft","#614023"},{"selection","#614023"},
    {"menu","#211629"},{"tooltip","#392842"},{"tooltipText","#fff1df"},
    {"scroll","#5a4565"},{"scrollHover","#80618c"},{"handle","#fff1df"},{"mode","dark"}};}

QString token(const Tokens& t,const QString& name){for(const auto& [key,value]:t)if(key==name)return value;return {};}

// Replace longest names first so that @accentFillHover is not consumed by @accentFill.
QString resolve(QString sheet,Tokens tokens){
    std::sort(tokens.begin(),tokens.end(),[](const auto& a,const auto& b){return a.first.size()>b.first.size();});
    for(const auto& [key,value]:tokens)sheet.replace("@"+key,value);
    return sheet;
}

// MSVC limits a single string literal to about 16 KB, so the sheet is split.
const char* const styleSheetParts[]={
R"QSS(
* { outline: 0; }
QMainWindow, QDialog { background: @window; }
QMainWindow::separator { background: @chrome; width: 4px; height: 4px; }
QMainWindow::separator:hover { background: @accentLine; }
QSplitter::handle { background: @border; }
QSplitter::handle:hover { background: @accentLine; }
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical { height: 1px; }

/* Menus */
QMenuBar { background: @chrome; color: @text; border-bottom: 1px solid @border; padding: 2px 6px; }
QMenuBar::item { background: transparent; padding: 4px 10px; border-radius: 4px; }
QMenuBar::item:selected { background: @hover; color: @text; }
QMenuBar::item:pressed { background: @pressed; color: @text; }
QMenu { background: @menu; color: @text; border: 1px solid @borderStrong; padding: 5px; }
QMenu::item { padding: 6px 30px 6px 24px; border-radius: 4px; color: @text; }
QMenu::item:selected { background: @accentSoft; color: @text; }
QMenu::item:disabled { color: @disabled; }
QMenu::separator { height: 1px; background: @border; margin: 5px 8px; }
QMenu::indicator { width: 14px; height: 14px; left: 6px; }
QMenu::indicator:checked { image: url(:/ui/check.png); background: @accentFill; border-radius: 3px; }
QMenu::right-arrow { image: url(:/ui/chevron-right-@mode.png); width: 10px; height: 10px; right: 8px; }

/* Command bar (ribbon style) */
QToolBar { background: @chrome; border: none; border-bottom: 1px solid @border; spacing: 4px; padding: 5px 10px; }
QToolBar::separator { background: @border; width: 1px; margin: 6px 10px; }
QToolBar QLabel { color: @muted; }
QToolButton { background: transparent; color: @text; border: 1px solid transparent; border-radius: 5px; padding: 5px 8px; }
QToolButton:hover { background: @hover; border-color: @border; }
QToolButton:pressed, QToolButton:checked { background: @pressed; border-color: @borderStrong; }
QToolButton:disabled { color: @disabled; }
QToolButton[simulationControl="true"] { background: transparent; color: @ribbonText; border: 1px solid transparent; border-radius: 3px; padding: 2px 8px; }
QToolButton[simulationControl="true"]:hover { background: @ribbonHover; border-color: @ribbonSep; }
QToolButton[simulationControl="true"]:pressed, QToolButton[simulationControl="true"]:checked { background: @accentSoft; border-color: @accentLine; }
QToolButton[simulationControl="true"]:focus { border-color: @accentLine; }
QToolButton[simulationControl="true"]:disabled { color: @disabled; }
QToolButton#runButton { background: @accentFill; border-color: @accentFill; color: @accentText; font-weight: 600; }
QToolButton#runButton:hover { background: @accentFillHover; border-color: @accentFillHover; }
QToolButton#runButton:pressed, QToolButton#runButton:checked { background: @accentFillPressed; border-color: @accentFillPressed; }
QToolButton::menu-indicator { image: url(:/ui/chevron-down-@mode.png); width: 9px; height: 9px; subcontrol-position: right center; right: 4px; }

/* Dockable palettes */
QDockWidget { color: @muted; titlebar-close-icon: url(:/ui/close-@mode.png); titlebar-normal-icon: url(:/ui/float-@mode.png); }
QDockWidget::title { background: @chrome; text-align: left; padding: 6px 10px; border-bottom: 1px solid @border; border-top: 1px solid @border; }
QDockWidget::close-button, QDockWidget::float-button { border: none; background: transparent; padding: 1px; icon-size: 12px; }
QDockWidget::close-button:hover, QDockWidget::float-button:hover { background: @hover; border-radius: 3px; }

/* Tabs */
QTabWidget::pane { border: 1px solid @border; background: @base; top: -1px; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; color: @muted; padding: 6px 14px; border: none; border-bottom: 2px solid transparent; margin-right: 1px; }
QTabBar::tab:selected { color: @text; background: @base; border-bottom: 2px solid @accentLine; }
QTabBar::tab:hover:!selected { color: @text; background: @hover; }
QTabBar::tab:bottom { border-bottom: none; border-top: 2px solid transparent; }
QTabBar::tab:bottom:selected { border-top: 2px solid @accentLine; }
QTabBar::close-button { image: url(:/ui/close-@mode.png); subcontrol-position: right; margin: 2px; }
QTabBar::close-button:hover { background: @hover; border-radius: 3px; }
QTabBar QToolButton { background: @window; border: 1px solid @border; border-radius: 3px; }
QTabBar::scroller { width: 24px; }

/* Inputs */
QLineEdit, QComboBox, QAbstractSpinBox { background: @base; color: @text; border: 1px solid @borderStrong; border-radius: 4px; padding: 4px 8px; min-height: 18px; selection-background-color: @accentFill; selection-color: @accentText; }
QLineEdit:hover, QComboBox:hover, QAbstractSpinBox:hover { border-color: @borderHover; }
QLineEdit:focus, QComboBox:focus, QAbstractSpinBox:focus { border-color: @accentLine; }
QLineEdit:disabled, QComboBox:disabled, QAbstractSpinBox:disabled { color: @disabled; background: @window; border-color: @border; }
QComboBox { padding-right: 24px; }
QComboBox::drop-down { border: none; width: 22px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(:/ui/chevron-down-@mode.png); width: 10px; height: 10px; }
QComboBox QAbstractItemView { background: @menu; color: @text; border: 1px solid @borderStrong; padding: 4px; selection-background-color: @accentSoft; selection-color: @text; outline: 0; }
QAbstractSpinBox { padding-right: 20px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 18px; border: none; background: transparent; }
QAbstractSpinBox::up-button { subcontrol-position: top right; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: @hover; }
QAbstractSpinBox::up-arrow { image: url(:/ui/chevron-up-@mode.png); width: 9px; height: 9px; }
QAbstractSpinBox::down-arrow { image: url(:/ui/chevron-down-@mode.png); width: 9px; height: 9px; }

/* Buttons */
QPushButton { background: @raised; color: @text; border: 1px solid @borderStrong; border-radius: 5px; padding: 6px 14px; }
QPushButton:hover { background: @hover; border-color: @borderHover; }
QPushButton:pressed { background: @pressed; }
QPushButton:checked { background: @accentSoft; border-color: @accentLine; color: @text; }
QPushButton:focus { border-color: @accentLine; }
QPushButton:disabled { color: @disabled; background: @window; border-color: @border; }
QPushButton:default, QPushButton[primary="true"], QPushButton#startNewProject, QPushButton#updateInstall, QPushButton#startLesson { background: @accentFill; border-color: @accentFill; color: @accentText; font-weight: 600; }
QPushButton:default:hover, QPushButton[primary="true"]:hover, QPushButton#startNewProject:hover, QPushButton#updateInstall:hover, QPushButton#startLesson:hover { background: @accentFillHover; border-color: @accentFillHover; }
QPushButton:default:pressed, QPushButton[primary="true"]:pressed, QPushButton#startNewProject:pressed, QPushButton#updateInstall:pressed, QPushButton#startLesson:pressed { background: @accentFillPressed; }
QPushButton#componentCard { text-align: left; background: transparent; border: 1px solid transparent; border-radius: 4px; padding: 5px 10px; }
QPushButton#componentCard:hover { background: @hover; border-color: @border; }
QPushButton#componentCard:pressed { background: @accentSoft; border-color: @accentLine; }

/* Group boxes and collapsible palette categories */
QGroupBox { background: @surface; border: 1px solid @border; border-radius: 6px; margin-top: 16px; padding: 10px 8px 8px 8px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; padding: 0 4px; color: @text; }
QGroupBox[componentGroup="true"] { background: transparent; border: none; border-top: 1px solid @border; border-radius: 0; margin-top: 18px; padding: 6px 0 0 0; }
QGroupBox[componentGroup="true"]::title { left: 0; padding: 0 2px; color: @muted; }
QGroupBox[componentGroup="true"]::indicator { width: 12px; height: 12px; border: none; background: transparent; }
QGroupBox[componentGroup="true"]::indicator:checked { border: none; background: transparent; image: url(:/ui/chevron-down-@mode.png); }
QGroupBox[componentGroup="true"]::indicator:unchecked { border: none; background: transparent; image: url(:/ui/chevron-right-@mode.png); }

/* Check boxes and radio buttons */
QCheckBox, QRadioButton { spacing: 8px; color: @text; background: transparent; }
QCheckBox:disabled, QRadioButton:disabled { color: @disabled; }
QCheckBox::indicator, QGroupBox::indicator { width: 14px; height: 14px; border: 1px solid @borderHover; border-radius: 3px; background: @base; }
QCheckBox::indicator:hover { border-color: @accentLine; }
QCheckBox::indicator:checked, QGroupBox::indicator:checked { background: @accentFill; border-color: @accentFill; image: url(:/ui/check.png); }
QCheckBox::indicator:indeterminate { background: @accentSoft; border-color: @accentLine; }
QRadioButton::indicator { width: 14px; height: 14px; border: 1px solid @borderHover; border-radius: 8px; background: @base; }
QRadioButton::indicator:hover { border-color: @accentLine; }
QRadioButton::indicator:checked { border: 4px solid @accentFill; width: 8px; height: 8px; background: @handle; }

/* Sliders */
QSlider::groove:horizontal { height: 4px; background: @borderStrong; border-radius: 2px; }
QSlider::sub-page:horizontal { background: @accentLine; border-radius: 2px; }
QSlider::handle:horizontal { background: @handle; border: 2px solid @accentLine; width: 10px; height: 10px; margin: -5px 0; border-radius: 7px; }
QSlider::groove:vertical { width: 4px; background: @borderStrong; border-radius: 2px; }
QSlider::add-page:vertical { background: @accentLine; border-radius: 2px; }
QSlider::handle:vertical { background: @handle; border: 2px solid @accentLine; width: 10px; height: 10px; margin: 0 -5px; border-radius: 7px; }

/* Scroll bars */
)QSS",
R"QSS(QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: @scroll; min-height: 28px; border-radius: 3px; margin: 2px; }
QScrollBar::handle:horizontal { background: @scroll; min-width: 28px; border-radius: 3px; margin: 2px; }
QScrollBar::handle:hover { background: @scrollHover; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QAbstractScrollArea::corner { background: transparent; border: none; }

/* Lists, trees and tables */
QAbstractItemView { background: @base; alternate-background-color: @alt; color: @text; border: 1px solid @border; selection-background-color: @accentSoft; selection-color: @text; outline: 0; }
QAbstractItemView::item:hover { background: @hover; }
QAbstractItemView::item:selected { background: @accentSoft; color: @text; }
QHeaderView { background: @window; border: none; }
QHeaderView::section { background: @window; color: @muted; border: none; border-right: 1px solid @border; border-bottom: 1px solid @border; padding: 5px 8px; font-weight: 600; }
QTableView { gridline-color: @border; }
QTableCornerButton::section { background: @window; border: none; border-bottom: 1px solid @border; }

/* Text areas */
QPlainTextEdit, QTextEdit, QTextBrowser { background: @base; color: @text; border: 1px solid @border; selection-background-color: @selection; selection-color: @text; }
QGraphicsView { border: none; background: @canvas; }
QScrollArea { border: none; background: transparent; }

/* Status bar */
QStatusBar { background: @chrome; color: @muted; border-top: 1px solid @border; }
QStatusBar::item { border: none; }
QStatusBar QLabel { color: @muted; padding: 0 6px; }
QStatusBar QToolButton { color: @muted; padding: 2px 8px; }
QStatusBar QToolButton:hover { color: @text; }
QStatusBar QComboBox { padding: 1px 24px 1px 8px; min-height: 16px; }

/* Feedback */
QProgressBar { background: @base; border: 1px solid @border; border-radius: 4px; text-align: center; color: @text; min-height: 14px; }
QProgressBar::chunk { background: @accentFill; border-radius: 3px; }
QToolTip { background: @tooltip; color: @tooltipText; border: 1px solid @borderStrong; padding: 5px 8px; }

/* Typography */
QLabel#brandName { font-weight: 700; font-size: 16px; color: @text; }
QLabel#sectionTitle, QLabel#recentTitle { font-weight: 600; color: @text; }
QLabel#muted, QLabel#recentLocation, QLabel#startVersion, QLabel#componentResultCount, QLabel#welcomeSubtitle, QLabel#heroSubtitle { color: @muted; }

/* Start page */
QWidget#startPage { background: @window; }
QScrollArea#startNavigationScroll, QFrame#startSidebar { background: @chrome; }
QFrame#startDivider { border: 0; background: @border; max-width: 1px; }
QLabel#startBrand { font-weight: 700; font-size: 20px; color: @text; }
QLabel#navigationSection { color: @muted; font-weight: 600; padding: 12px 6px 4px 6px; }
QLabel#welcomeTitle { font-size: 24px; font-weight: 700; color: @text; }
QFrame#startSidebar QPushButton { text-align: left; background: transparent; border: 1px solid transparent; border-radius: 5px; padding: 7px 12px; color: @text; font-weight: 400; }
QFrame#startSidebar QPushButton:hover { background: @hover; }
QFrame#startSidebar QPushButton:checked { background: @accentSoft; border-color: transparent; color: @text; font-weight: 600; }
QFrame#startSidebar QPushButton#resumeEditor { border-color: @borderStrong; background: @raised; text-align: center; }
QFrame#startSidebar QPushButton#resumeEditor:hover { border-color: @accentLine; }
QGroupBox#welcomeHero { background: @surface; border: 1px solid @border; border-radius: 8px; margin-top: 18px; padding: 14px 10px 10px 10px; }
QGroupBox#welcomeHero::title { left: 12px; font-size: 13px; }
QFrame#recentProjectCard { background: transparent; border: none; border-bottom: 1px solid @border; }
QFrame#recentProjectCard:hover { background: @hover; }

/* AutoCAD-style application chrome */
QToolBar#ribbonTitleBar { background: @titlebar; border: none; padding: 0; spacing: 0; }
QToolBar#ribbonBar { background: @ribbon; border: none; padding: 0; spacing: 0; }
QToolBar#documentBar { background: @tabrow; border: none; border-bottom: 1px solid @tabSep; padding: 0; spacing: 0; }
QWidget#ribbonTitleRow { background: @titlebar; }
QLabel#ribbonTitle { color: @titleText; }
QToolButton#ribbonAppButton { padding: 2px 4px; border-radius: 3px; }
QToolButton#ribbonAppButton::menu-indicator { image: none; width: 0; }
QToolButton#ribbonQuickButton { color: @titleText; padding: 3px; border-radius: 3px; }
QToolButton#ribbonQuickButton:hover { background: @ribbonHover; border-color: transparent; }
QLineEdit#ribbonSearch { background: @searchBg; color: @text; border: 1px solid @tabSep; border-radius: 3px; padding: 2px 8px; min-height: 16px; }
QLineEdit#ribbonSearch:hover { border-color: @accentLine; }
QWidget#ribbonContainer { background: @ribbon; }
QWidget#ribbonTabRow { background: @tabrow; }
QTabBar#ribbonTabs::tab { background: transparent; color: @ribbonTabText; padding: 5px 12px; border: none; margin: 0; }
QTabBar#ribbonTabs::tab:selected { background: @ribbon; color: @ribbonText; border: none; }
QTabBar#ribbonTabs::tab:hover:!selected { background: @ribbonHover; color: @ribbonText; }
QStackedWidget#ribbonPages, QScrollArea#ribbonPageScroll, QWidget#ribbonPage { background: @ribbon; border: none; }
QScrollArea#ribbonPageScroll > QWidget > QWidget { background: @ribbon; }
QFrame#ribbonPanel { background: transparent; border: none; }
QFrame#ribbonSeparator { background: @ribbonSep; border: none; margin: 6px 0 4px 0; }
QLabel#ribbonPanelLabel { color: @ribbonLabel; padding: 2px 4px 4px 4px; font-size: 11px; }
QLabel#ribbonFieldLabel { color: @ribbonText; padding: 4px 2px 0 2px; }
QToolBar#ribbonRow, QToolBar#speedBar { background: transparent; border: none; padding: 0; spacing: 2px; }
QWidget#ribbonFieldRow QToolButton, QToolBar#ribbonRow QToolButton, QToolBar#speedBar QToolButton, QToolButton#ribbonLargeButton, QToolButton#ribbonSmallButton, QToolButton#ribbonToggleButton { color: @ribbonText; border: 1px solid transparent; border-radius: 3px; }
QWidget#ribbonFieldRow QToolButton:hover, QToolBar#ribbonRow QToolButton:hover, QToolButton#ribbonLargeButton:hover, QToolButton#ribbonSmallButton:hover, QToolButton#ribbonToggleButton:hover { background: @ribbonHover; border-color: @ribbonSep; }
QToolBar#ribbonRow QToolButton:checked, QToolButton#ribbonLargeButton:checked, QToolButton#ribbonSmallButton:checked, QToolButton#ribbonToggleButton:checked { background: transparent; border-color: transparent; }
QToolBar#ribbonRow QToolButton:checked:hover, QToolButton#ribbonLargeButton:checked:hover, QToolButton#ribbonSmallButton:checked:hover { background: @ribbonHover; border-color: @ribbonSep; }
QToolButton#wireButton:checked { background: @accentSoft; border-color: @accentLine; }
QWidget#ribbonFieldRow QToolButton:disabled, QToolBar#ribbonRow QToolButton:disabled, QToolButton#ribbonLargeButton:disabled, QToolButton#ribbonSmallButton:disabled { color: @disabled; }
QToolButton#ribbonLargeButton { padding: 2px 4px; }
QToolButton#ribbonSmallButton { padding: 2px 6px; text-align: left; }
QWidget#ribbonFieldRow QToolButton#runButton { background: @accentFill; border-color: @accentFill; color: @accentText; font-weight: 600; }
QWidget#ribbonFieldRow QToolButton#runButton:hover { background: @accentFillHover; border-color: @accentFillHover; }
QWidget#ribbonFieldRow { background: transparent; }
QToolButton#normalSpeedButton { color: @ribbonText; padding: 3px 8px; border-radius: 3px; }
QToolButton#normalSpeedButton:hover { background: @ribbonHover; }
QWidget#documentRow { background: @tabrow; }
QToolButton#documentMenuButton, QToolButton#documentNewButton { color: @ribbonTabText; padding: 3px 8px; border-radius: 3px; font-size: 15px; }
QToolButton#documentMenuButton::menu-indicator { image: none; width: 0; }
QTabBar#documentTabs::tab { background: transparent; color: @ribbonTabText; padding: 5px 18px; border: none; border-right: 1px solid @tabSep; margin: 0; }
QTabBar#documentTabs::tab:selected { background: @ribbon; color: @ribbonText; font-weight: 600; border-bottom: none; }
QTabBar#documentTabs::tab:hover:!selected { background: @ribbonHover; color: @ribbonText; }

/* AutoCAD-style palettes */
QWidget#dockTitleBar { background: @paletteTitle; border-bottom: 1px solid @border; }
QLabel#dockTitleLabel { color: @text; font-weight: 600; font-size: 11px; }
QToolButton#dockFloatButton { qproperty-icon: url(:/ui/float-@mode.png); padding: 2px; border-radius: 3px; }
QToolButton#dockCloseButton { qproperty-icon: url(:/ui/close-@mode.png); padding: 2px; border-radius: 3px; }
QStatusBar { background: @chrome; }
)QSS"};
}

void Theme::apply(bool dark){
    const bool halloween=QSettings().value("halloweenTheme",false).toBool();
    dark=dark||halloween;
    qApp->setProperty("halloweenTheme",halloween);
    Motion::install();
    qApp->setProperty("darkMode",dark);
    const Tokens t=halloween?halloweenTokens():dark?darkTokens():lightTokens();
    auto c=[&t](const char* name){return QColor(token(t,QString::fromLatin1(name)));};

    QPalette p;
    p.setColor(QPalette::Window,c("window"));
    p.setColor(QPalette::WindowText,c("text"));
    p.setColor(QPalette::Base,c("base"));
    p.setColor(QPalette::AlternateBase,c("alt"));
    p.setColor(QPalette::Text,c("text"));
    p.setColor(QPalette::Button,halloween?c("raised"):c("base"));
    p.setColor(QPalette::ButtonText,c("text"));
    p.setColor(QPalette::BrightText,c("text"));
    p.setColor(QPalette::Highlight,halloween?c("accentFill"):QColor("#0d9488"));
    p.setColor(QPalette::HighlightedText,c("accentText"));
    p.setColor(QPalette::Mid,c("borderStrong"));
    p.setColor(QPalette::Midlight,c("border"));
    p.setColor(QPalette::Dark,c("chrome"));
    p.setColor(QPalette::Light,c("raised"));
    p.setColor(QPalette::Shadow,dark?QColor("#000000"):QColor("#9aa5b3"));
    p.setColor(QPalette::PlaceholderText,c("muted"));
    p.setColor(QPalette::ToolTipBase,c("tooltip"));
    p.setColor(QPalette::ToolTipText,c("tooltipText"));
    p.setColor(QPalette::Link,c("accentLine"));
    for(auto role:{QPalette::WindowText,QPalette::Text,QPalette::ButtonText})
        p.setColor(QPalette::Disabled,role,c("disabled"));
    qApp->setPalette(p);

    // The circuit canvas reads these so the drawing area matches the chrome.
    qApp->setProperty("canvasBackground",c("canvas"));
    qApp->setProperty("canvasGridMinor",c("gridMinor"));
    qApp->setProperty("canvasGridMajor",c("gridMajor"));

    QString sheet;for(const char* part:styleSheetParts)sheet+=QString::fromUtf8(part);
    qApp->setStyleSheet(resolve(sheet,t));
    for(auto* widget:qApp->allWidgets())if(auto* editor=qobject_cast<QPlainTextEdit*>(widget))for(auto* highlighter:editor->document()->findChildren<QSyntaxHighlighter*>())highlighter->rehighlight();
}
