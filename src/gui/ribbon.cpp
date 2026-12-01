#include "ribbon.hpp"
#include "language.hpp"
#include <QAction>
#include <QApplication>
#include <QChildEvent>
#include <QDockWidget>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>

namespace {
QString plain(QString text){return text.remove('&');}

QIcon menuGlyph(){
    QPixmap pixmap(40,40);pixmap.fill(Qt::transparent);QPainter p(&pixmap);p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#aeb6c0"),3,Qt::SolidLine,Qt::RoundCap));for(int y:{12,20,28})p.drawLine(9,y,31,y);return QIcon(pixmap);
}

QIcon arrowGlyph(bool redo){
    QPixmap pixmap(40,40);pixmap.fill(Qt::transparent);QPainter p(&pixmap);p.setRenderHint(QPainter::Antialiasing);
    if(redo){p.translate(40,0);p.scale(-1,1);}
    p.setPen(QPen(QColor("#2dd4bf"),3.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
    QPainterPath path;path.moveTo(12,15);path.lineTo(26,15);path.cubicTo(36,15,36,31,26,31);path.lineTo(16,31);p.drawPath(path);
    QPainterPath head;head.moveTo(18,8);head.lineTo(11,15);head.lineTo(18,22);p.drawPath(head);return QIcon(pixmap);
}

// Checkable commands without their own icon get a check-box glyph in the ribbon.
QIcon toggleGlyph(){
    static QIcon icon;if(!icon.isNull())return icon;
    auto draw=[](bool on){QPixmap pixmap(32,32);pixmap.fill(Qt::transparent);QPainter p(&pixmap);p.setRenderHint(QPainter::Antialiasing);
        if(on){p.setPen(Qt::NoPen);p.setBrush(QColor("#0d9488"));p.drawRoundedRect(QRectF(5,5,22,22),4,4);p.setPen(QPen(Qt::white,3,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));QPainterPath check;check.moveTo(10,16.5);check.lineTo(14.5,21);check.lineTo(22,11);p.drawPath(check);}
        else{p.setPen(QPen(QColor("#8c96a2"),2));p.setBrush(Qt::NoBrush);p.drawRoundedRect(QRectF(6,6,20,20),4,4);}
        return pixmap;};
    icon.addPixmap(draw(false),QIcon::Normal,QIcon::Off);icon.addPixmap(draw(true),QIcon::Normal,QIcon::On);return icon;
}
void prepareToggle(QAction* action){if(action->isCheckable()&&action->icon().isNull()){action->setIcon(toggleGlyph());action->setIconVisibleInMenu(false);}}

QToolBar* makeBar(QMainWindow* window,const char* name,const QString& title){
    auto* bar=new QToolBar(title,window);bar->setObjectName(name);bar->setMovable(false);bar->setFloatable(false);
    bar->toggleViewAction()->setVisible(false);bar->setContextMenuPolicy(Qt::PreventContextMenu);
    bar->layout()->setContentsMargins(0,0,0,0);bar->layout()->setSpacing(0);return bar;
}

QWidget* scrollPage(QWidget* page){
    auto* scroll=new QScrollArea;scroll->setObjectName("ribbonPageScroll");scroll->setWidget(page);scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return scroll;
}

QFrame* separator(){auto* line=new QFrame;line->setObjectName("ribbonSeparator");line->setFixedWidth(1);return line;}

void collectActions(QMenu* menu,QList<QAction*>& out){
    for(auto* action:menu->actions()){if(action->menu())collectActions(action->menu(),out);else if(!action->isSeparator())out.append(action);}
}
}

Ribbon::Ribbon(QMainWindow* window):QObject(window),window_(window){
    // Title row: application menu, quick access, document title and search.
    titleBar_=makeBar(window,"ribbonTitleBar",Language::text("Schnellzugriff"));titleBar_->setProperty("persistentChrome",true);
    auto* titleRow=new QWidget;titleRow->setObjectName("ribbonTitleRow");auto* titleLayout=new QHBoxLayout(titleRow);titleLayout->setContentsMargins(4,2,8,2);titleLayout->setSpacing(2);
    appButton_=new QToolButton;appButton_->setObjectName("ribbonAppButton");appButton_->setIcon(QIcon(":/brand/logo.png"));appButton_->setIconSize({22,22});appButton_->setPopupMode(QToolButton::InstantPopup);appButton_->setAutoRaise(true);appButton_->setToolTip("ThinkCad");
    appMenu_=new QMenu(appButton_);appMenu_->setObjectName("ribbonAppMenu");appButton_->setMenu(appMenu_);titleLayout->addWidget(appButton_);
    auto* quick=new QWidget;quick->setObjectName("ribbonQuickAccess");quick->setLayout(new QHBoxLayout);quick->layout()->setContentsMargins(6,0,0,0);quick->layout()->setSpacing(1);titleLayout->addWidget(quick);
    titleLayout->addStretch(1);
    title_=new QLabel("ThinkCad");title_->setObjectName("ribbonTitle");title_->setAlignment(Qt::AlignCenter);titleLayout->addWidget(title_);
    titleLayout->addStretch(1);
    search_=new QLineEdit;search_->setObjectName("ribbonSearch");search_->setFixedWidth(250);search_->setReadOnly(true);search_->setFocusPolicy(Qt::ClickFocus);search_->installEventFilter(this);titleLayout->addWidget(search_);
    titleBar_->addWidget(titleRow);window->addToolBar(Qt::TopToolBarArea,titleBar_);

    // Ribbon: tab row and the panel pages.
    window->addToolBarBreak(Qt::TopToolBarArea);
    ribbonBar_=makeBar(window,"ribbonBar",Language::text("Multifunktionsleiste"));
    auto* container=new QWidget;container->setObjectName("ribbonContainer");auto* containerLayout=new QVBoxLayout(container);containerLayout->setContentsMargins(0,0,0,0);containerLayout->setSpacing(0);
    auto* tabRow=new QWidget;tabRow->setObjectName("ribbonTabRow");auto* tabLayout=new QHBoxLayout(tabRow);tabLayout->setContentsMargins(4,0,4,0);tabLayout->setSpacing(0);
    tabs_=new QTabBar;tabs_->setObjectName("ribbonTabs");tabs_->setDrawBase(false);tabs_->setExpanding(false);tabs_->setFocusPolicy(Qt::NoFocus);tabs_->addTab(Language::text("Start"));tabLayout->addWidget(tabs_);tabLayout->addStretch();
    containerLayout->addWidget(tabRow);
    pages_=new QStackedWidget;pages_->setObjectName("ribbonPages");pages_->setFixedHeight(106);containerLayout->addWidget(pages_);
    startPage_=new QWidget;startPage_->setObjectName("ribbonPage");startLayout_=new QHBoxLayout(startPage_);startLayout_->setContentsMargins(4,3,4,0);startLayout_->setSpacing(0);startLayout_->addStretch();
    pages_->addWidget(scrollPage(startPage_));
    ribbonBar_->addWidget(container);window->addToolBar(Qt::TopToolBarArea,ribbonBar_);

    // Document tabs.
    window->addToolBarBreak(Qt::TopToolBarArea);
    documentBar_=makeBar(window,"documentBar",Language::text("Dokumente"));documentBar_->setProperty("persistentChrome",true);
    auto* documentRow=new QWidget;documentRow->setObjectName("documentRow");auto* documentLayout=new QHBoxLayout(documentRow);documentLayout->setContentsMargins(4,0,4,0);documentLayout->setSpacing(0);
    auto* hamburger=new QToolButton;hamburger->setObjectName("documentMenuButton");hamburger->setIcon(menuGlyph());hamburger->setIconSize({18,18});hamburger->setAutoRaise(true);hamburger->setPopupMode(QToolButton::InstantPopup);hamburger->setMenu(appMenu_);documentLayout->addWidget(hamburger);
    documents_=new QTabBar;documents_->setObjectName("documentTabs");documents_->setDrawBase(false);documents_->setExpanding(false);documents_->setFocusPolicy(Qt::NoFocus);documents_->addTab(Language::text("Start"));documents_->addTab("sketch");documents_->setCurrentIndex(1);documentLayout->addWidget(documents_);
    auto* plus=new QToolButton;plus->setObjectName("documentNewButton");plus->setText("+");plus->setAutoRaise(true);plus->setToolTip(Language::text("Neues Projekt"));documentLayout->addWidget(plus);documentLayout->addStretch();
    documentBar_->addWidget(documentRow);window->addToolBar(Qt::TopToolBarArea,documentBar_);

    connect(tabs_,&QTabBar::currentChanged,this,[this](int index){if(index>0)buildMenuPage(index);pages_->setCurrentIndex(index);});
    for(auto* dock:window->findChildren<QDockWidget*>())decorateDock(dock);
    window->installEventFilter(this);
    retranslate();
}

Ribbon::Panel& Ribbon::panel(const QString& name){
    if(panels_.contains(name))return panels_[name];
    Panel p;p.frame=new QFrame;p.frame->setObjectName("ribbonPanel");auto* outer=new QVBoxLayout(p.frame);outer->setContentsMargins(8,2,8,0);outer->setSpacing(0);
    p.content=new QHBoxLayout;p.content->setSpacing(2);p.rows=new QVBoxLayout;p.rows->setSpacing(4);p.rows->setContentsMargins(0,2,0,0);p.rows->addStretch();p.content->addLayout(p.rows);
    outer->addLayout(p.content,1);p.label=new QLabel(Language::text(name));p.label->setObjectName("ribbonPanelLabel");p.label->setFixedHeight(20);p.label->setAlignment(Qt::AlignCenter);outer->addWidget(p.label);
    const int at=startLayout_->count()-1;startLayout_->insertWidget(at,p.frame);startLayout_->insertWidget(at+1,separator());
    panelOrder_.append(name);panels_.insert(name,p);return panels_[name];
}

namespace {
int rowPosition(const QMap<int,QWidget*>& rows,int index){int position=0;for(auto it=rows.cbegin();it!=rows.cend();++it)if(it.key()<index)++position;return position;}
}

QToolBar* Ribbon::row(const QString& name,int index){
    auto& p=panel(name);if(auto* existing=qobject_cast<QToolBar*>(p.rowBars.value(index)))return existing;
    auto* bar=new QToolBar;bar->setObjectName("ribbonRow");bar->setIconSize({16,16});bar->setMovable(false);bar->setFloatable(false);
    bar->layout()->setContentsMargins(0,0,0,0);bar->layout()->setSpacing(2);bar->setFixedHeight(36);bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    p.rows->insertWidget(rowPosition(p.rowBars,index),bar);p.rowBars.insert(index,bar);return bar;
}

void Ribbon::addToggle(const QString& name,int index,QAction* action){
    prepareToggle(action);auto* layout=fieldRow(name,index);
    auto* button=new QToolButton;button->setObjectName("ribbonToggleButton");button->setDefaultAction(action);button->setFixedHeight(28);button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);button->setIconSize({16,16});
    // Keep toggles left aligned: insert before the trailing stretch of the row.
    if(layout->count()>0&&layout->itemAt(layout->count()-1)->spacerItem())layout->insertWidget(layout->count()-1,button);else{layout->addWidget(button);layout->addStretch();}
    // All toggles of a panel share one width so they form aligned columns.
    auto& toggles=toggles_[name];toggles.append(button);int width=0;
    for(auto& toggle:toggles)if(toggle)width=std::max(width,toggle->sizeHint().width());
    for(auto& toggle:toggles)if(toggle)toggle->setFixedWidth(width);
}

QHBoxLayout* Ribbon::fieldRow(const QString& name,int index){
    auto& p=panel(name);if(auto* existing=p.rowBars.value(index);existing&&!qobject_cast<QToolBar*>(existing))return static_cast<QHBoxLayout*>(existing->layout());
    auto* row=new QWidget;row->setObjectName("ribbonFieldRow");row->setFixedHeight(36);auto* layout=new QHBoxLayout(row);layout->setContentsMargins(2,0,2,0);layout->setSpacing(6);
    p.rows->insertWidget(rowPosition(p.rowBars,index),row);p.rowBars.insert(index,row);return layout;
}

QToolButton* Ribbon::addLarge(const QString& name,QAction* action,const QString& label){
    auto& p=panel(name);auto* button=new QToolButton;button->setObjectName("ribbonLargeButton");button->setDefaultAction(action);
    if(!label.isEmpty()){
        // Ribbon captions stay short; the full command name remains the tooltip.
        auto apply=[button,action,label]{button->setText(Language::text(label));button->setToolTip(action->text().remove("…"));};apply();
        connect(action,&QAction::changed,button,apply);
    }
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);button->setIconSize({30,30});button->setAutoRaise(true);button->setFixedWidth(std::max(54,button->fontMetrics().horizontalAdvance(Language::text(label))+16));
    button->setFixedHeight(64);
    p.content->insertWidget(p.content->count()-1,button);return button;
}

void Ribbon::finish(QStackedWidget* workspace,QWidget* startPage,std::function<void()> showStart,std::function<void()> showEditor,QAction* newProject){
    workspace_=workspace;welcome_=startPage;showStart_=std::move(showStart);showEditor_=std::move(showEditor);
    auto* bar=window_->menuBar();
    for(auto* top:bar->actions())if(auto* menu=top->menu()){
        menus_.append(menu);tabs_->addTab(plain(top->text()));
        auto* page=new QWidget;page->setObjectName("ribbonPage");new QHBoxLayout(page);pages_->addWidget(scrollPage(page));
        connect(top,&QAction::changed,this,&Ribbon::retranslate);
    }
    // The application menu mirrors the classic menu bar, which is no longer shown.
    connect(appMenu_,&QMenu::aboutToShow,this,[this]{appMenu_->clear();for(auto& menu:menus_)if(menu)appMenu_->addMenu(menu);});
    // Hidden menu bars do not dispatch shortcuts on every platform; the window does.
    QList<QAction*> actions;for(auto& menu:menus_)if(menu)collectActions(menu,actions);
    const auto existing=window_->actions();
    for(auto* action:actions)if(!action->shortcuts().isEmpty()&&action->shortcutContext()==Qt::WindowShortcut&&!existing.contains(action))window_->addAction(action);
    bar->hide();

    // Quick access commands.
    auto* quick=titleBar_->findChild<QWidget*>("ribbonQuickAccess");
    auto find=[this,&actions](const char* name,QKeySequence::StandardKey key)->QAction*{
        if(auto* named=window_->findChild<QAction*>(name))return named;
        const QKeySequence sequence(key);for(auto* action:window_->findChildren<QAction*>())if(action->shortcut()==sequence)return action;
        for(auto* action:actions)if(action->shortcut()==sequence)return action;return nullptr;};
    for(auto* action:{find("newProject",QKeySequence::New),find("openProject",QKeySequence::Open),find("saveProject",QKeySequence::Save),find("undoAction",QKeySequence::Undo),find("redoAction",QKeySequence::Redo)}){
        if(!action)continue;auto* button=new QToolButton;button->setObjectName("ribbonQuickButton");button->setDefaultAction(action);button->setAutoRaise(true);button->setIconSize({16,16});
        if(action->icon().isNull()&&action->shortcut()==QKeySequence(QKeySequence::Undo))button->setIcon(arrowGlyph(false));
        if(action->icon().isNull()&&action->shortcut()==QKeySequence(QKeySequence::Redo))button->setIcon(arrowGlyph(true));
        button->setToolButtonStyle(button->icon().isNull()?Qt::ToolButtonTextOnly:Qt::ToolButtonIconOnly);
        connect(action,&QAction::changed,button,[button,action]{if(!action->icon().isNull())return;if(action->shortcut()==QKeySequence(QKeySequence::Undo))button->setIcon(arrowGlyph(false));else if(action->shortcut()==QKeySequence(QKeySequence::Redo))button->setIcon(arrowGlyph(true));});
        quick->layout()->addWidget(button);
    }

    if(auto* plus=documentBar_->findChild<QToolButton*>("documentNewButton");plus&&newProject)connect(plus,&QToolButton::clicked,newProject,&QAction::trigger);
    connect(documents_,&QTabBar::currentChanged,this,[this](int index){if(index==0&&showStart_)showStart_();else if(index==1&&showEditor_)showEditor_();QTimer::singleShot(0,this,&Ribbon::syncDocumentTab);});
    if(workspace_)connect(workspace_,&QStackedWidget::currentChanged,this,&Ribbon::syncDocumentTab);
    for(auto* dock:window_->findChildren<QDockWidget*>())decorateDock(dock);
    connect(window_,&QWidget::windowTitleChanged,this,&Ribbon::syncDocumentTab);
    syncDocumentTab();
}

void Ribbon::syncDocumentTab(){
    const auto full=window_->windowTitle();title_->setText(full.isEmpty()?QString("ThinkCad"):full);
    QString name=full.section(QString::fromUtf8(" — "),0,0).trimmed();if(name.isEmpty())name="sketch";
    QSignalBlocker block(documents_);documents_->setTabText(1,name);documents_->setTabText(0,Language::text("Start"));
    documents_->setCurrentIndex(workspace_&&welcome_&&workspace_->currentWidget()==welcome_?0:1);
}

void Ribbon::buildMenuPage(int tab){
    if(tab<1||tab>menus_.size())return;auto* menu=menus_.at(tab-1).data();if(!menu)return;
    auto* scroll=qobject_cast<QScrollArea*>(pages_->widget(tab));if(!scroll)return;auto* page=scroll->widget();auto* layout=static_cast<QHBoxLayout*>(page->layout());
    while(auto* item=layout->takeAt(0)){if(item->widget())item->widget()->deleteLater();delete item;}
    layout->setContentsMargins(4,3,4,0);layout->setSpacing(0);
    QList<QList<QAction*>> groups{{}};
    for(auto* action:menu->actions()){if(action->isSeparator()){if(!groups.last().isEmpty())groups.append(QList<QAction*>());continue;}if(action->isVisible())groups.last().append(action);}
    if(groups.last().isEmpty())groups.removeLast();
    const auto title=plain(menu->menuAction()->text());
    for(int g=0;g<groups.size();++g){
        auto* frame=new QFrame;frame->setObjectName("ribbonPanel");auto* outer=new QVBoxLayout(frame);outer->setContentsMargins(6,2,6,0);outer->setSpacing(0);
        auto* columns=new QHBoxLayout;columns->setSpacing(2);outer->addLayout(columns,1);
        QVBoxLayout* column=nullptr;int inColumn=0;
        for(auto* action:groups[g]){
            if(!column||inColumn==3){column=new QVBoxLayout;column->setSpacing(1);columns->addLayout(column);inColumn=0;}
            prepareToggle(action);
            auto* button=new QToolButton;button->setObjectName("ribbonSmallButton");button->setFixedHeight(22);button->setDefaultAction(action);button->setAutoRaise(true);button->setIconSize({16,16});
            button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            if(action->menu())button->setPopupMode(QToolButton::InstantPopup);
            column->addWidget(button,0,Qt::AlignLeft);++inColumn;
        }
        if(column)column->addStretch();
        auto* label=new QLabel(groups.size()==1||g==0?title:QString());label->setObjectName("ribbonPanelLabel");label->setFixedHeight(20);label->setAlignment(Qt::AlignCenter);outer->addWidget(label);
        layout->addWidget(frame);layout->addWidget(separator());
    }
    layout->addStretch();
}

void Ribbon::decorateDock(QWidget* widget){
    auto* dock=qobject_cast<QDockWidget*>(widget);if(!dock||dock->property("ribbonDecorated").toBool())return;dock->setProperty("ribbonDecorated",true);
    auto* bar=new QWidget;bar->setObjectName("dockTitleBar");auto* layout=new QHBoxLayout(bar);layout->setContentsMargins(10,0,4,0);layout->setSpacing(2);
    auto* label=new QLabel(dock->windowTitle().toUpper());label->setObjectName("dockTitleLabel");layout->addWidget(label,1);
    auto* floating=new QToolButton;floating->setObjectName("dockFloatButton");floating->setAutoRaise(true);floating->setIconSize({12,12});floating->setToolTip(Language::text("Lösen"));layout->addWidget(floating);
    auto* close=new QToolButton;close->setObjectName("dockCloseButton");close->setAutoRaise(true);close->setIconSize({12,12});close->setToolTip(Language::text("Schließen"));layout->addWidget(close);
    bar->setFixedHeight(26);
    auto features=[dock,floating,close]{floating->setVisible(dock->features()&QDockWidget::DockWidgetFloatable);close->setVisible(dock->features()&QDockWidget::DockWidgetClosable);};features();
    connect(dock,&QDockWidget::featuresChanged,bar,features);
    connect(dock,&QWidget::windowTitleChanged,label,[label](const QString& text){label->setText(text.toUpper());});
    connect(floating,&QToolButton::clicked,dock,[dock]{dock->setFloating(!dock->isFloating());});
    connect(close,&QToolButton::clicked,dock,&QDockWidget::close);
    dock->setTitleBarWidget(bar);
}

void Ribbon::retranslate(){
    tabs_->setTabText(0,Language::text("Start"));
    for(int i=0;i<menus_.size();++i)if(menus_[i])tabs_->setTabText(i+1,plain(menus_[i]->menuAction()->text()));
    search_->setPlaceholderText(Language::text("Bauteil suchen")+"  (Ctrl+P)");
}

bool Ribbon::eventFilter(QObject* watched,QEvent* event){
    if(watched==window_&&event->type()==QEvent::ChildAdded){
        // The child is not fully constructed yet; inspect it once the event loop runs.
        QTimer::singleShot(0,this,[this,child=QPointer<QObject>(static_cast<QChildEvent*>(event)->child())]{if(auto* dock=qobject_cast<QDockWidget*>(child.data()))decorateDock(dock);});
    }
    if(watched==search_&&event->type()==QEvent::MouseButtonPress){
        // The search field opens the existing component finder (Ctrl+P).
        const QKeySequence key(Qt::CTRL|Qt::Key_P);
        for(auto* action:window_->actions())if(action->shortcut()==key){search_->clearFocus();QTimer::singleShot(0,action,&QAction::trigger);return true;}
        QList<QAction*> all;for(auto& menu:menus_)if(menu)collectActions(menu,all);
        for(auto* action:all)if(action->shortcut()==key){search_->clearFocus();QTimer::singleShot(0,action,&QAction::trigger);return true;}
    }
    if(watched==window_&&event->type()==QEvent::LanguageChange)retranslate();
    return QObject::eventFilter(watched,event);
}
