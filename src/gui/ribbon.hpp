#pragma once
#include <QObject>
#include <QMap>
#include <QPointer>
#include <QToolButton>
#include <QString>
#include <functional>
class QAction;
class QBoxLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMainWindow;
class QMenu;
class QStackedWidget;
class QTabBar;
class QToolBar;
class QToolButton;
class QVBoxLayout;
class QWidget;

// AutoCAD-style application chrome: a title row with quick access commands,
// a tabbed ribbon with labelled panels, and a document tab row. The ribbon only
// presents existing QActions, so menus, shortcuts and tests keep working.
class Ribbon final:public QObject {
public:
    explicit Ribbon(QMainWindow* window);
    // A single row of small commands inside a panel of the "Start" ribbon page.
    QToolBar* row(const QString& panel,int index);
    // A checkable command (e.g. a palette toggle) in a row of a "Start" panel.
    void addToggle(const QString& panel,int index,QAction* action);
    // A plain row for fields (labels, sliders, spin boxes) inside a "Start" panel.
    QHBoxLayout* fieldRow(const QString& panel,int index);
    // A large command (icon above text) at the left of a "Start" panel.
    QToolButton* addLarge(const QString& panel,QAction* action,const QString& label={});
    // Called once the menu bar is complete.
    void finish(QStackedWidget* workspace,QWidget* startPage,std::function<void()> showStart,std::function<void()> showEditor,QAction* newProject);
    bool eventFilter(QObject* watched,QEvent* event)override;
private:
    struct Panel {QWidget* frame=nullptr;QHBoxLayout* content=nullptr;QVBoxLayout* rows=nullptr;QLabel* label=nullptr;QMap<int,QWidget*> rowBars;};
    Panel& panel(const QString& name);
    void buildMenuPage(int tab);
    void syncDocumentTab();
    void decorateDock(QWidget* dock);
    void retranslate();
    QMainWindow* window_;
    QToolBar* titleBar_=nullptr;QToolBar* ribbonBar_=nullptr;QToolBar* documentBar_=nullptr;
    QTabBar* tabs_=nullptr;QStackedWidget* pages_=nullptr;QWidget* startPage_=nullptr;QHBoxLayout* startLayout_=nullptr;
    QTabBar* documents_=nullptr;QLabel* title_=nullptr;QLineEdit* search_=nullptr;QToolButton* appButton_=nullptr;QMenu* appMenu_=nullptr;
    QMap<QString,Panel> panels_;QMap<QString,QList<QPointer<QToolButton>>> toggles_;QStringList panelOrder_;
    QList<QPointer<QMenu>> menus_;
    QPointer<QStackedWidget> workspace_;QPointer<QWidget> welcome_;
    std::function<void()> showStart_,showEditor_;
};
